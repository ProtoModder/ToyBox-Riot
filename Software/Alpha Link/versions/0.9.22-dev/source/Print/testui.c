#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define PREVIEW
#undef min
#undef max
#include "../src/ui.c"
#include "../src/slice.h"
#include "../src/plan.h"
static MacroBank fixture;
static PlateBank panelPlate;
static unsigned jogCalls,jogOp,jogArg;
static bool profileBusy;
static int offCalls;
bool job_heater_off(uint32_t seq,uint32_t rev,bool remote,uint32_t *out){
    assert(seq==job.seq && rev==job.revision && !remote && !out && off_ready());
    offCalls++;return false;
}
PlateBank plate_view(void){return panelPlate;}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned n,uint32_t *out){
    assert(job.phase==JOB_IDLE && seq==job.seq);jogCalls++;jogOp=op;jogArg=n;return !profileBusy;
}
static unsigned panel_calls;
void macro_snapshot(MacroBank *out){*out=fixture;}
bool macro_matches(uint32_t rev,uint32_t crc){return rev==fixture.revision && crc==fixture.crc;}
bool job_macro(uint32_t seq,const MacroBank *snap,unsigned slot,unsigned step){
    assert(seq==job.seq && job.phase==JOB_IDLE && macro_valid(snap));
    assert(slot<snap->count && step<snap->items[slot].count && macro_matches(snap->revision,snap->crc));
    panel_calls++;return true;
}
static int action=-1;
static Tune saved_tune;
static unsigned tune_count;
bool job_tune(uint32_t seq,uint32_t revision,Tune t){
    assert(job.seq==seq && job.revision==revision && can_tune() && tune_valid_for(t,job.layer,job.layers));
    saved_tune=t;tune_count++;return true;
}
static int z_request;
bool job_z(uint32_t seq,uint32_t revision,int d){
    assert(job.seq==seq && job.revision==revision && can_tune() && z_button(d));
    z_request=d;return true;
}
static bool checked_fixture;
bool card_plan_details(const char *id,PlanInfo *info){
  if(!checked_fixture || !id || strcmp(id,"0000000000000456"))return false;
  if(info)*info=(PlanInfo){.stats={.layers=62,.fan_requested=1}};
  return true;
}
bool job_prepared(const char *id){return id && !strcmp(id,"0000000000000123");}
bool job_command(unsigned a,uint32_t seq,const char *id){
    assert(job.seq==seq && (job_allowed(job.phase,a) || (job.phase==JOB_DONE && job.source==SOURCE_SCAN && a==JOB_START)));
    if(a==JOB_OPEN)assert(id && id[0]);
    if(a==JOB_START && job.source==SOURCE_SCAN){
        assert(!strcmp(id,"0000000000000456") && card_plan_details(id,NULL));
    }
    action=a;return true;
}
static uint32_t ms=600;
static void click(int x,int y){
 int ry=map.x0+(x*map.dx+318)/319,rx=map.y0+(y*map.dy+238)/239;
 tick_ui(ms,1,rx,ry);tick_ui(ms+12,1,rx,ry);tick_ui(ms+30,0,0,0);assert(tick_ui(ms+50,0,0,0));
 ms+=100;
}
static void dump(const char *name){
 FILE *fp=fopen(name,"wb");assert(fp);
 assert(fwrite((const void*)screen(),2,W*H,fp)==W*H);fclose(fp);
}
int main(int argc,char **argv){
 preview();sdConnected=1;sdFree=118;macro_defaults(&fixture);
 if(argc==5){
    choose_theme(atoi(argv[1]));
    for(int i=1;i<=60;i++){
       int t;
       if(scanf("%d",&t)!=1)break;
       ui_readings((PrintView){MON_LIVE,t,atoi(argv[2]),0,atoi(argv[3]),i,0});
    }
    dump(argv[4]);return 0;
 }
 assert(page()==PRINT_STATUS);
 for(int k=0;k<ALPHA_THEME_COUNT;k++){
  choose_theme(k);ui.screen=PRINT_STATUS;online(1);
  ui_readings((PrintView){.state=MON_LOST});assert(!trend_count);screen();
  if(k==49)dump("offline.raw");
  for(int i=1;i<=61;i++)ui_readings((PrintView){MON_LIVE,1848+i%3*16,0,0,0,i,0});
  assert(trend_count==60);screen();
  if(k==49)dump("status.raw");if(k==0)dump("classic.raw");
  char sample[30];snprintf(sample,sizeof sample,"home-%02d.raw",k);dump(sample);
  for(int i=62;i<125;i++)ui_readings((PrintView){MON_LIVE,i<102?1800+(i-62)*463:20100+i%4*7,20500,90,3910,i,0});
  screen();if(k==49)dump("test.raw");
  ui_readings((PrintView){.state=MON_FAULT});assert(trend_count==0);screen();
  ui_readings((PrintView){MON_TEMP,20523,20500,72,0,125,0});screen();
  ui_readings((PrintView){MON_LIVE,-9999,99999,0,3599999,126,0});screen();
  if(k==49)dump("max.raw");
  click(160,204);click(152,157);click(259,48);assert(action==-1 && !confirming);
  for(int i=127;i<187;i++)ui_readings((PrintView){MON_LIVE,20954+(i%9-6)*11,21000,78,1587,i,0});
  JobView running={.layers=PLAN_LAYERS,.phase=JOB_RUNNING,.seq=11,.source=SOURCE_LOCAL,.tuning=true,.dynamic=true,.filament=1,.layer=7,
      .z_low=-180,.z_high=100,.desired={100,210,0,0},.percent=37,.left=2721,.elapsed=1587,
      .done=37000,.total=100000,.name="Sample_Cube_PLA.gcode"};
  running.mesh_profile=2;running.z_saved=-10;
  ui_job(running);screen();if(k==49)dump("running.raw");
  click(159,210);assert(action==-1);
  click(53,211);assert(action==JOB_PAUSE);action=-1;
  running.phase=JOB_PAUSED;ui_job(running);if(k==49)dump("paused.raw");
  click(159,204);assert(action==-1);click(53,212);assert(action==JOB_RESUME);action=-1;
  click(261,204);assert(confirming);if(k==49)dump("cancel.raw");
  click(89,202);assert(!confirming && action==-1);
  click(261,204);click(231,204);assert(action==JOB_CANCEL);action=-1;
  click(262,203);running.seq++;ui_job(running);assert(!confirming);
  ui_job((JobView){.phase=JOB_IDLE});
  ui_readings((PrintView){MON_LIVE,1850,0,0,0,190,0});
  click(243,198);assert(panel_menu==MENU_SETUP);screen();
  if(k==49)dump("settings.raw");
  click(80,94);assert(page()==NETWORK);screen();click(30,25);assert(panel_menu==MENU_SETUP);
  click(232,99);assert(page()==INFO);screen();if(k==49)dump("info.raw");click(30,25);assert(panel_menu==MENU_SETUP);
  click(80,185);assert(page()==TOUCH);screen();if(k==49)dump("touch.raw");
  for(int j=0;j<4;j++)click(tx[j],ty[j]);
  assert(ui.hits==15);click(30,25);assert(panel_menu==MENU_SETUP);
  click(237,181);assert(plate_page==P_PROFILES);screen();
  click(30,25);assert(!plate_page && panel_menu==MENU_SETUP);
  click(30,25);assert(panel_menu==MENU_ROOT);
  click(249,122);assert(panel_menu==MENU_MOTION);screen();
  if(k==49)dump("motion.raw");
  click(80,94);assert(plate_page==P_JOG);if(k==49)dump("jog-locked.raw");click(26,24);assert(!plate_page && panel_menu==MENU_MOTION);
  click(235,92);assert(plate_page==P_GRID);if(k==49)dump("grid-locked.raw");click(26,24);assert(!plate_page && panel_menu==MENU_MOTION);
  click(81,187);assert(mac_mode==MAC_LIST);screen();if(k==49)dump("macros.raw");
  click(160,100);assert(mac_mode==MAC_LIST);
  click(260,22);assert(mac_page==4);click(83,103);assert(mac_mode==MAC_REVIEW && mac_index==4);
  click(57,204);assert(mac_page==4 && mac_mode==MAC_LIST);
  click(255,27);assert(mac_page==8);screen();click(35,24);assert(!mac_mode && !panel_calls);
  click(230,185);assert(action==JOB_RELEASE);action=-1;
  click(30,25);assert(panel_menu==MENU_ROOT);
  click(78,194);assert(panel_menu==MENU_FILAMENT && action==-1);screen();if(k==49)dump("filament.raw");
  click(71,210);assert(action==JOB_PREHEAT);action=-1;
  click(32,24);assert(panel_menu==MENU_ROOT && !jogCalls);
  click(80,124);assert(page()==FILES);screen();click(26,20);assert(page()==HOME);
  if(k==49)dump("menu.raw");
  ui.screen=DETAIL;strcpy(ui.file,"0000000000000123");catalog.detail=1;
  strcpy(catalog.row[0].name,"Sample_Cube_PLA.gcode");strcpy(catalog.row[0].duration,"3176 KiB");
  if(k==49)dump("detail.raw");
  assert(action==-1);
  click(221,209);assert(page()==PRINT_STATUS && action==JOB_START);
  action=-1;
  ui.screen=DETAIL;strcpy(ui.file,"0000000000000456");
  strcpy(catalog.row[0].name,"Sample_Part_PLA.gcode");
  ui_job((JobView){.phase=JOB_IDLE,.seq=81});
  if(k==49)dump("print-cta.raw");
  click(160,212);assert(page()==PRINT_STATUS && action==JOB_OPEN);
  action=-1;
  JobView scan={.phase=JOB_RUNNING,.source=SOURCE_SCAN,.seq=82,.file_id="0000000000000456",
      .name="Sample_Part_PLA.gcode",.total=3784909,.layers=62,.estimate=4726};
  ui_job(scan);checked_fixture=true;
  if(k==49)dump("scan.raw");
  click(54,209);assert(action==-1);
  click(234,209);assert(action==JOB_CANCEL && !confirming);action=-1;
  scan.phase=JOB_DONE;scan.percent=100;ui_job(scan);
  if(k==49)dump("print-ready.raw");
  status_tap(222,213,ms);assert(action==-1); // No fresh touch.
  tick_ui(ms+1,0,0,0);ms+=60;
  click(222,213);assert(action==JOB_START);action=-1;
  scan.seq++;scan.phase=JOB_ERROR;scan.check_error=6;ui_job(scan);
  click(222,213);assert(action==JOB_CLEAR);action=-1;
  scan.seq++;scan.phase=JOB_DONE;scan.check_error=0;ui_job(scan);
  checked_fixture=false;click(222,213);assert(action==JOB_CLEAR);
  action=-1;ui_job((JobView){0});catalog.detail=0;
 }
 char s[18];duration_label(s,0);assert(!strcmp(s,"00:00:00"));duration_label(s,3723);assert(!strcmp(s,"01:02:03"));
 duration_label(s,3599999);assert(!strcmp(s,"999:59:59"));duration_label(s,3600000);assert(!strcmp(s,"999h+"));
 temperature_label(s,1875);assert(!strcmp(s,"18.8"));
 // Exercise both warnings even when using the current cube fixture.
 SliceLine lint={0};JobView flagged={0};
 static const unsigned char warnings[]="G1 Z0\nM203 X201\n";
 slice_feed(&lint,&flagged,warnings,sizeof warnings-1);
 assert(flagged.flags==(WARN_ZERO|WARN_LIMITS));
 if(argc==2){
    FILE *fp=fopen(argv[1],"rb");assert(fp);
    JobView v={.phase=JOB_DONE,.source=SOURCE_SCAN,.percent=100,.name="Sample_Cube_PLA.gcode"};
    SliceLine st={0};unsigned char b[4096];size_t n;
    while((n=fread(b,1,sizeof(b),fp))){slice_feed(&st,&v,b,(unsigned)n);v.total+=(unsigned)n;}
    fclose(fp);slice_feed(&st,&v,(const unsigned char*)"\n",1);
    fprintf(stderr,"Bytes %u, seconds %u, M73 markers %u, flags %u\n",v.total,v.estimate,v.markers,v.flags);
    assert(v.estimate==4308 && v.markers==172);
    // Keep the earlier review file and the currently pinned cube distinct.
    if(v.total==2991243)assert(v.flags==(WARN_ZERO|WARN_LIMITS));
    else assert(v.total==PLAN_BYTES && v.flags==0);
    v.done=v.total;strcpy(v.name,"Sample_Cube_2_PLA.gcode");
    choose_theme(39);ui.screen=PRINT_STATUS;ui_job(v);dump("checked.raw");
 }
 choose_theme(49);ui.screen=PRINT_STATUS;net.setup=0;sdConnected=1;
 ui_readings((PrintView){MON_LIVE,21000,21000,0,0,198,0});
 JobView live={.seq=51,.phase=JOB_RUNNING,.source=SOURCE_LOCAL,.tuning=true,.dynamic=true,.filament=12,
     .layers=50,.layer=1,.z_low=-169,.z_high=100,.desired={100,210,0,0}};
 ui_job(live);click(168,22);assert(tuning_open && live_z_open);
 click(154,100);assert(z_request==-5);
 live.revision++;live.z_want=-5;ui_job(live);z_request=0;
 click(53,91);assert(!z_request && tuning_open);
 live.z_applied=-5;ui_job(live);dump("plate-live.raw");dump("z-active.raw");
 click(53,181);assert(z_request==1);
 click(33,18);assert(!tuning_open);
 click(272,21);assert(tuning_open);dump("tune.raw");
 click(223,138);assert(live_z_open);click(30,22);assert(!live_z_open && tuning_open);
 click(69,84);assert(tune_page==1);click(42,137);assert(tuning_draft.speed==95);dump("speed.raw");
 click(143,200);click(223,79);click(42,137);assert(tuning_draft.nozzle==209);
 click(143,200);click(77,137);click(143,84);click(278,137);assert(tuning_draft.after==2);
 click(143,200);assert(!tune_count);click(248,198);assert(tune_count==1 && !tuning_open && saved_tune.speed==95);
 {
  JobView prior=live;
  // A Z revision preserves the panel edit. A competing Bridge tune must
  // not be undone by the panel applying that edit from the nested Z page.
  click(272,21);click(69,84);click(42,137);click(143,200);
  click(223,138);assert(live_z_open && tuning_draft.speed==95);
  live.z_want++;live.z_applied++;live.revision++;ui_job(live);
  assert(tuning_open && tuning_draft.speed==95);
  live.desired=(Tune){100,205,22,RULE_PAUSE};live.revision++;ui_job(live);
  assert(tuning_open && live_z_open && tuning_draft.speed==95);
  click(30,22);click(248,198);
  assert(tune_count==2 && saved_tune.speed==95 && saved_tune.nozzle==205 &&
         saved_tune.rule==RULE_PAUSE && saved_tune.after==22);
  // When the same field changed, use the newest applied value.
  click(272,21);click(69,84);click(42,137);click(143,200);click(223,138);
  live.desired.speed=80;live.revision++;ui_job(live);
  assert(tuning_draft.speed==80);
  click(30,22);click(30,22);
  // A mid-print rule expires without discarding the other draft fields.
  live.desired=(Tune){100,210,22,RULE_FULL_SPEED};live.layer=22;live.revision++;ui_job(live);
  click(272,21);click(223,79);click(42,137);click(143,200);
  live.layer=23;live.desired=(Tune){100,210,0,RULE_OFF};live.revision++;ui_job(live);
  assert(tuning_open && tuning_draft.nozzle==209 && !tuning_draft.rule && !tuning_draft.after);
  click(248,198);assert(tune_count==3 && saved_tune.nozzle==209 && !saved_tune.rule);
  // A new valid rule for a later layer survives the prior rule firing.
  live.desired=(Tune){90,210,23,RULE_FULL_SPEED};live.revision++;ui_job(live);
  click(272,21);click(77,137);click(278,137);
  assert(tuning_draft.after==24);
  live.layer=24;live.desired=(Tune){100,210,0,RULE_OFF};live.revision++;ui_job(live);
  assert(tuning_draft.speed==100 && tuning_draft.rule==RULE_FULL_SPEED && tuning_draft.after==24);
  click(143,200);click(30,22);
  // An unsent rule expires as we enter the final layer, with no new revision.
  live.layer=190;live.layers=191;ui_job(live);click(272,21);
  click(69,84);click(42,137);click(143,200);click(77,137);click(143,84);
  assert(tuning_draft.rule==RULE_PAUSE && tuning_draft.after==190);
  live.layer=191;ui_job(live);click(143,84);click(143,200);
  assert(!tuning_draft.rule && !tuning_draft.after && tuning_draft.speed==95);
  click(77,137);assert(!tune_page && !live_z_open);dump("tune-final.raw");
  click(248,198);assert(tune_count==4 && !saved_tune.rule && !saved_tune.after && saved_tune.speed==95);
  live=prior;ui_job(live);
  puts("PASS concurrent Bridge edits, Z-only revision, consumed/future rules and final-layer panel Apply");
 }
 // Releasing a Pause touch over the replacement Resume key must be inert.
 int ry=map.x0+(53*map.dx+318)/319,rx=map.y0+(210*map.dy+238)/239;
 tick_ui(ms,1,rx,ry);tick_ui(ms+12,1,rx,ry);live.phase=JOB_PAUSED;ui_job(live);
 tick_ui(ms+30,0,0,0);tick_ui(ms+50,0,0,0);ms+=100;assert(action==-1);
 puts("PASS Live Z shortcut, pending lockout, applied value, Tune drafts and stale Pause");
 ui_readings((PrintView){MON_LIVE,2500,0,0,0,198,0});
 ui_job((JobView){.seq=55,.phase=JOB_IDLE});
 click(249,122);click(80,94);assert(plate_page==P_JOG);
 dump("lower.raw");
 click(98,210);click(256,105);click(269,26);assert(!jogCalls && plate_page==P_JOG);
 plate_press=true;plate_had_reference=false;plate_seq=job.seq;plate_lower_press=false;
 plate_tap(267,198,ms);assert(!jogCalls);
 click(267,198);assert(jogCalls==1 && jogOp==J_LOWER && jogArg==100);
 click(104,150);assert(jogCalls==2 && jogOp==J_HOME);
 ui_job((JobView){.seq=57,.referenced=true,.can_present=true,.present_left=58,.jog={3750,4000,500,J_HOME,0}});
 dump("plate-jog.raw");click(103,210);assert(jogOp==J_FRONT && jogArg==100);
 click(267,22);assert(plate_page==P_STEP);dump("steps.raw");
 click(154,140);click(277,190);assert(jogOp==J_DOWN && jogArg==500);
 click(31,22);assert(panel_menu==MENU_MOTION);dump("present-menu.raw");click(240,90);assert(plate_page==P_GRID);
 JobView priorGuide=job;
 click(151,215);assert(jogOp==J_GUIDE && !jogArg);
 JobView progress=job;progress.guide=1;progress.seq++;progress.jog=(Jog){3750,4000,500,J_POINT,4};
 ui_job(progress);assert(plate_page==P_POINT && plate_selected==4);
 unsigned beforeGuide=jogCalls;click(236,131);assert(jogCalls==beforeGuide);
 progress.jog=(Jog){3750,4000,17,J_UP,1};progress.seq++;ui_job(progress);
 dump("guide-center.raw");click(236,131);assert(jogOp==J_ADVANCE && jogArg==4);
 progress.guide=2;progress.seq++;progress.jog=(Jog){1000,7000,500,J_POINT,0};ui_job(progress);
 assert(plate_page==P_POINT && plate_selected==0);
 beforeGuide=jogCalls;click(236,131);assert(jogCalls==beforeGuide);
 click(32,22);assert(jogOp==J_LEAVE && plate_page==P_GRID);
 ui_job(priorGuide);assert(plate_page==P_GRID);
 progress.guide=9;progress.seq++;progress.jog=(Jog){1000,4000,28,J_UP,1};ui_job(progress);
 panelPlate.draft=(PlateMap){.mask=511,.z={14,22,19,21,20,18,16,24,17}};
 dump("guide-last.raw");click(236,131);assert(jogOp==J_ADVANCE && jogArg==3);
 progress.guide=GUIDE_DONE;progress.seq++;progress.jog=(Jog){1000,4000,500,J_POINT,3};ui_job(progress);
 assert(plate_page==P_GRID);dump("guide-done.raw");click(150,211);assert(plate_page==P_PROFILES);
 click(32,24);assert(plate_page==P_GRID);
 panelPlate.draft=(PlateMap){0};ui_job(priorGuide);
 int nBefore=jogCalls;plate_press=true;plate_had_reference=false;plate_seq=job.seq;
 plate_tap(145,215,ms);assert(jogCalls==nBefore);

 puts("PASS LCD guided start, wait for Z, advance on Set, no duplicate travel mark, exit to individual points");
 job.jog.x=1000;click(158,122);assert(jogOp==J_POINT && jogArg==4 && plate_page==P_POINT);
 unsigned sent=jogCalls;click(65,136);assert(sent==jogCalls); // Stale XY feedback
 job.jog.x=3750;click(65,136);assert(sent==jogCalls); // No local measurement yet
 job.jog=(Jog){3750,4000,500,J_POINT,4};click(235,136);assert(jogCalls==sent);
 job.jog=(Jog){3750,4000,400,J_UP,100};click(235,136);assert(jogCalls==sent);
 job.jog=(Jog){3750,4000,220,J_UP,10};click(235,136);assert(jogOp==J_MARK && jogArg==4);
 puts("PASS touchscreen rejects travel and coarse Z4 before manual Update");
 panelPlate.draft=(PlateMap){.mask=511,.z={14,22,19,21,20,18,16,24,17}};
 panelPlate.last=(PlateMap){.mask=16,.z={[4]=19}};
 job.jog=(Jog){3750,4000,30,J_POINT,4};sent=jogCalls;
 dump("mesh-arrival.raw");click(235,136);assert(jogCalls==sent);
 job.jog=(Jog){3750,4000,20,J_UP,10};dump("mesh-adjusted.raw");
 job.jog=(Jog){3750,4000,500,J_POINT,4};dump("plate-return.raw");click(65,136);assert(jogOp==J_APPROACH && jogArg==1);
 job.jog.z=19;click(33,22);dump("plate-grid.raw");
 sent=jogCalls;click(160,122);assert(plate_page==P_POINT && sent==jogCalls);
 click(270,23);dump("fine.raw");click(240,179);click(236,201);assert(jogOp==J_DOWN && jogArg==100);
 click(270,23);click(50,101);click(70,202);assert(jogOp==J_UP && jogArg==1);
 click(32,24);click(257,25);assert(plate_page==P_PROFILES);click(83,127);assert(plate_page==P_SLOT);
 click(77,124);assert(jogOp==J_SAVE && jogArg==0);
 panelPlate.draft.z[4]=220;assert(plate_complete(&panelPlate.draft));
 unsigned previous_calls=jogCalls;
 click(77,124);assert(jogCalls==previous_calls+1 && jogOp==J_SAVE && jogArg==0);
 puts("PASS LCD Set Z at 2.20 and Save with 2.06 mm spread");
 panelPlate.saved[0]=panelPlate.draft;
 sent=jogCalls;click(77,124);assert(jogOp==J_SAVE && jogCalls==sent+1);
 profileBusy=true;click(235,122);assert(jogOp==J_LOAD && !jogArg && slot_declined);
 dump("profile-busy.raw");
 profileBusy=false;click(235,122);assert(jogOp==J_LOAD && !jogArg && !slot_declined);
 job.jog.op=J_LOAD;job.jog.arg=0;job.seq++;dump("profile-loaded.raw");
 click(67,192);assert(jogOp==J_ENABLE && !jogArg);
 job.jog.op=J_ENABLE;job.seq++;
 dump("plate-save.raw");
 panelPlate.active=1;click(240,190);assert(plate_page==P_OFFSET);
 click(257,102);assert(jogOp==J_CLOSER && jogArg==10);
 panelPlate.trim[0]=-10;dump("plate-trim.raw");
 click(43,190);assert(jogOp==J_FARTHER && jogArg==1);
 click(267,22);assert(jogOp==J_ZERO && jogArg==0);
 click(33,22);assert(plate_page==P_SLOT);dump("active-slot.raw");
 click(81,121);assert(plate_page==P_RECHECK);
 sent=jogCalls;click(222,139);assert(sent==jogCalls);
 job.jog=(Jog){3750,4000,225,J_DOWN,5};panelPlate.last.z[4]=225;
 dump("recheck.raw");click(222,139);assert(sent+1==jogCalls && jogOp==J_RECENTER && jogArg==0);
 click(33,22);assert(plate_page==P_SLOT);
 click(33,22);assert(plate_page==P_PROFILES);dump("profiles.raw");
 click(33,22);assert(plate_page==P_GRID);click(33,22);assert(panel_menu==MENU_MOTION);
 click(252,24);assert(action==JOB_PRESENT);action=-1;
 assert(!mac_mode && panel_menu==MENU_MOTION);click(33,22);assert(!panel_menu);
 dump("home-active.raw");
 PrintView beforeHeat=reading;
 ui_readings((PrintView){.state=MON_LIVE,.temp=15500,.target=20000,.drive=1,.samples=800});
 dump("idle-heat.raw");click(162,203);assert(offCalls==1);
 ui_readings(beforeHeat);
 puts("PASS LCD idle heat recovery and measured center recheck only");
 click(243,188);click(243,188);assert(plate_page==P_PROFILES);
 click(242,120);assert(profile==1 && plate_page==P_SLOT);
 sent=jogCalls;click(240,190);assert(plate_page==P_SLOT && sent==jogCalls);
 click(33,22);click(160,200);assert(jogOp==J_CLEAR && sent+1==jogCalls);
 click(33,22);assert(panel_menu==MENU_SETUP && !plate_page);
 click(33,22);click(81,113);assert(page()==FILES);
 catalog.total=4;catalog.index=0;catalog.detail=0;
 strcpy(catalog.row[0].name,"Sample_A_PLA.gcode");
 strcpy(catalog.row[1].name,"Sample_B_PLA.gcode");
 strcpy(catalog.row[2].name,"Sample_C_PLA.gcode");
 dump("files.raw");
 click(243,211);assert(ui.index==1);catalog.index=1;click(58,209);assert(ui.index==0);
 catalog.index=0;click(136,122);assert(page()==DETAIL);click(32,22);click(32,22);
 assert(page()==HOME);click(82,118);assert(page()==FILES);
 puts("PASS inactive B offset isolation, macro pages, Present, SD selection, paging and back navigation");
 go(PRINT_STATUS,ms);click(248,121);click(80,185);click(82,100);
 assert(mac_mode==MAC_REVIEW && panel_calls==0);dump("macro-step.raw");
 click(220,207);assert(panel_calls==1);
 puts("PASS one tap Home, preheat, motors off, present, clear, overwrite, stop scan, prepared start, macro step. Only print cancel confirms.");
 puts("PASS LCD profile offset -0.10, +0.01 and reset");
 puts("PASS panel jog XY and Z, reference, home, grid, fine step, mark, SD and enable");
 puts("PASS 50 themes, tap navigation, idle, active fixture, bounds, missing clock, stale history, disconnected, fault, numeric formatting, state-gated buttons, Cancel confirmation and stale identity.");
 return 0;
}
