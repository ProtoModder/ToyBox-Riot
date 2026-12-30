#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define PREVIEW
#undef min
#undef max
#include "../src/ui.c"
#include "../src/slice.h"
static MacroBank fixture;
static PlateBank panelPlate;
static unsigned jogCalls,jogOp,jogArg;
PlateBank plate_view(void){return panelPlate;}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned n,uint32_t *out){
    assert(job.phase==JOB_IDLE && seq==job.seq);jogCalls++;jogOp=op;jogArg=n;return true;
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
 preview();sdConnected=1;sdFree=118;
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
  if(k==39)dump("offline.raw");
  for(int i=1;i<=61;i++)ui_readings((PrintView){MON_LIVE,1848+i%3*16,0,0,0,i,0});
  assert(trend_count==60);screen();
  if(k==39)dump("status.raw");if(k==0)dump("classic.raw");
  for(int i=62;i<125;i++)ui_readings((PrintView){MON_LIVE,i<102?1800+(i-62)*463:20100+i%4*7,20500,90,3910,i,0});
  screen();if(k==39)dump("test.raw");
  ui_readings((PrintView){.state=MON_FAULT});assert(trend_count==0);screen();
  ui_readings((PrintView){MON_TEMP,20523,20500,72,0,125,0});screen();
  ui_readings((PrintView){MON_LIVE,-9999,99999,0,3599999,126,0});screen();
  if(k==39)dump("max.raw");
  click(60,204);click(168,206);click(259,208);assert(action==-1 && !confirming && !tools_prompt);
  for(int i=127;i<187;i++)ui_readings((PrintView){MON_LIVE,20954+(i%9-6)*11,21000,78,1587,i,0});
  JobView running={.layers=PLAN_LAYERS,.phase=JOB_RUNNING,.seq=11,.source=SOURCE_LOCAL,.percent=37,.left=2721,.elapsed=1587,
      .done=37000,.total=100000,.name="Sample_Cube_PLA.gcode"};
  ui_job(running);screen();if(k==39)dump("running.raw");
  click(159,210);assert(action==-1);
  click(53,211);assert(action==JOB_PAUSE);action=-1;
  running.phase=JOB_PAUSED;ui_job(running);if(k==39)dump("paused.raw");
  click(48,204);assert(action==-1);click(157,212);assert(action==JOB_RESUME);action=-1;
  click(261,204);assert(confirming);if(k==39)dump("cancel.raw");
  click(89,202);assert(!confirming && action==-1);
  click(261,204);click(231,204);assert(action==JOB_CANCEL);action=-1;
  click(262,203);running.seq++;ui_job(running);assert(!confirming);
  ui_job((JobView){.phase=JOB_IDLE});click(25,21);assert(page()==HOME);screen();
  if(k==39)dump("menu.raw");
  click(126,69);assert(page()==PRINT_STATUS);click(274,22);assert(page()==FILES);screen();
  click(26,20);assert(page()==HOME);
  click(249,122);assert(page()==NETWORK);click(30,23);assert(page()==HOME);
  click(81,179);assert(page()==INFO);click(26,20);assert(page()==HOME);
  click(217,175);assert(page()==TOUCH);click(26,20);assert(page()==HOME);
  click(80,124);assert(page()==FILES);click(26,20);assert(page()==HOME);
  ui.screen=DETAIL;strcpy(ui.file,"0000000000000123");catalog.detail=1;
  strcpy(catalog.row[0].name,"Sample_Cube_PLA.gcode");strcpy(catalog.row[0].duration,"3176 KiB");
  if(k==39)dump("detail.raw");
  click(220,213);assert(arming && action==-1);if(k==39)dump("confirm.raw");
  click(220,213);assert(action==-1);
  ms+=1100;
  click(60,203);assert(!arming && action==-1);
  click(220,213);assert(arming);
  ms+=1100;
  click(221,209);assert(page()==PRINT_STATUS && action==JOB_START);
  action=-1;
  ui.screen=DETAIL;strcpy(ui.file,"0000000000000456");
  strcpy(catalog.row[0].name,"Sample_Part_PLA.gcode");
  ui_job((JobView){.phase=JOB_IDLE,.seq=81});
  if(k==39)dump("print-cta.raw");
  click(160,212);assert(page()==PRINT_STATUS && action==JOB_OPEN);
  action=-1;
  JobView scan={.phase=JOB_RUNNING,.source=SOURCE_SCAN,.seq=82,.file_id="0000000000000456",
      .name="Sample_Part_PLA.gcode",.total=3784909,.layers=62,.estimate=4726};
  ui_job(scan);checked_fixture=true;
  scan.phase=JOB_DONE;scan.percent=100;ui_job(scan);
  if(k==39)dump("print-ready.raw");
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
 if(argc==2){
    FILE *fp=fopen(argv[1],"rb");assert(fp);
    JobView v={.phase=JOB_DONE,.source=SOURCE_SCAN,.percent=100,.name="Sample_Cube_PLA.gcode"};
    SliceLine st={0};unsigned char b[4096];size_t n;
    while((n=fread(b,1,sizeof(b),fp))){slice_feed(&st,&v,b,(unsigned)n);v.total+=(unsigned)n;}
    fclose(fp);slice_feed(&st,&v,(const unsigned char*)"\n",1);
    fprintf(stderr,"Bytes %u, seconds %u, M73 markers %u, flags %u\n",v.total,v.estimate,v.markers,v.flags);
    assert(v.total==2991243 && v.estimate==4308 && v.markers==172 && v.flags==3);
    v.done=v.total;strcpy(v.name,"Sample_Cube_2_PLA.gcode");
    choose_theme(39);ui.screen=PRINT_STATUS;ui_job(v);dump("checked.raw");
 }
 choose_theme(49);ui.screen=PRINT_STATUS;net.setup=0;sdConnected=1;
 ui_readings((PrintView){MON_LIVE,21000,21000,0,0,198,0});
 JobView live={.seq=51,.phase=JOB_RUNNING,.source=SOURCE_LOCAL,.tuning=true,.dynamic=true,.filament=12,
     .layers=50,.layer=1,.z_low=-169,.z_high=100,.desired={100,210,0,0}};
 ui_job(live);click(272,21);assert(tuning_open);click(134,21);assert(live_z_open);
 click(154,91);assert(z_request==-5);
 live.revision++;live.z_want=-5;ui_job(live);z_request=0;
 click(53,91);assert(!z_request && tuning_open);
 live.z_applied=-5;ui_job(live);dump("plate-live.raw");
 click(53,161);assert(z_request==1);
 click(33,18);click(33,18);assert(!tuning_open);
 puts("PASS live Z adjustment, pending lockout, applied value and return");
 ui_readings((PrintView){MON_LIVE,2500,0,0,0,198,0});
 ui_job((JobView){.seq=55,.phase=JOB_IDLE});
 click(211,18);assert(plate_page==1);
 click(98,170);assert(!jogCalls);
 click(104,126);assert(!jogCalls);
 click(104,126);assert(jogCalls==1 && jogOp==J_HOME);
 ui_job((JobView){.seq=57,.referenced=true,.can_present=true,.present_left=58,.jog={3750,4000,500,J_HOME,0}});
 dump("plate-jog.raw");click(103,168);assert(jogOp==J_FRONT && jogArg==100);
 click(154,210);click(277,145);assert(jogOp==J_DOWN && jogArg==500);
 click(176,22);assert(plate_page==2);
 click(82,122);assert(jogOp==J_POINT && jogArg==4);
 click(211,79);assert(jogOp==J_APPROACH && jogArg==1);
 job.jog.z=220;click(285,78);assert(jogOp==J_MARK && jogArg==4);
 panelPlate.draft=(PlateMap){.mask=511,.z={14,22,19,21,20,18,16,24,17}};
 panelPlate.last=(PlateMap){.mask=16,.z={[4]=19}};
 job.jog.z=500;dump("plate-return.raw");click(211,79);assert(jogOp==J_APPROACH && jogArg==1);
 job.jog.z=19;dump("plate-grid.raw");
 click(270,211);click(236,161);assert(jogOp==J_DOWN && jogArg==100);
 click(50,211);click(236,116);assert(jogOp==J_UP && jogArg==1);
 click(257,25);assert(plate_page==3);click(27,144);assert(jogOp==J_SAVE && jogArg==0);
 panelPlate.draft.z[4]=220;assert(plate_complete(&panelPlate.draft));
 unsigned previous_calls=jogCalls;
 click(27,144);assert(jogCalls==previous_calls+1 && jogOp==J_SAVE && jogArg==0);
 puts("PASS LCD Set Z at 2.20 and Save with 2.06 mm spread");
 panelPlate.saved[0]=panelPlate.draft;click(67,177);assert(jogOp==J_ENABLE);
 dump("plate-save.raw");
 panelPlate.active=1;click(160,181);assert(plate_page==4);
 click(257,102);assert(jogOp==J_CLOSER && jogArg==10);
 panelPlate.trim[0]=-10;dump("plate-trim.raw");
 click(43,175);assert(jogOp==J_FARTHER && jogArg==1);
 click(52,213);assert(jogOp==J_ZERO && jogArg==0);
 click(247,215);assert(plate_page==3);
 puts("PASS LCD profile offset -0.10, +0.01 and reset");
 puts("PASS panel jog XY and Z, reference, home, grid, fine step, mark, SD and enable");
 puts("PASS 50 themes, tap navigation, idle, active fixture, bounds, missing clock, stale history, disconnected, fault, numeric formatting, state-gated buttons, Cancel confirmation and stale identity.");
 return 0;
}
