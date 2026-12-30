// 320 x 240 status page. History only contains received samples.
static PrintView reading;
static int trend[60];
static unsigned trend_count;

bool ui_readings(PrintView v) {
    bool valid=v.state==MON_LIVE||v.state==MON_TEMP;
    bool changed=reading.state!=v.state || reading.samples!=v.samples;
    if(!valid)trend_count=0;
    if(valid && (reading.samples!=v.samples||!trend_count)){
        if(trend_count&&v.samples!=reading.samples+1)trend_count=0;
        if(trend_count==60){
            for(int i=1;i<60;i++)trend[i-1]=trend[i];
            trend_count--;
        }
        trend[trend_count++]=v.temp;
    }
    reading=v;
    return changed && (ui.screen==PRINT_STATUS || ui.screen==HOME) && !net.setup;
}
static char *pair_digit(char *p,unsigned n){
    *p++=(char)('0'+(n/10)%10);*p++=(char)('0'+n%10);return p;
}
static void duration_label(char *s,unsigned seconds){
    unsigned h=seconds/3600;
    if(h>999){
        const char *a="999h+";
        while(*a)*s++=*a++;
    }else{
        if(h>=100)*s++=(char)('0'+h/100);
        s=pair_digit(s,h);*s++=':';
        s=pair_digit(s,(seconds/60)%60);*s++=':';
        s=pair_digit(s,seconds%60);
    }
    *s=0;
}
static void temperature_label(char *s,int centi){
    int v=(mag(centi)+5)/10;
    if(centi<0&&v)*s++='-';
    const char *a=num(v/10);
    while(*a)*s++=*a++;
    *s++='.';*s++=(char)('0'+v%10);*s=0;
}
static void nozzle(int x,int y,Color c,Color bg){
    box(x-5,y-9,11,3,1,c);box(x-3,y-6,7,3,0,c);
    box(x-8,y-3,17,7,1,c);box(x-4,y-1,4,2,0,bg);
    for(int i=0;i<5;i++)box(x-5+i,y+4+i,11-2*i,1,0,c);
}
static void temperature_trend(void){
    int x0=216,y0=147,w=84,h=25;

    Color grid=blend(tile,dim,4);
    for(int i=0;i<3;i++)for(int j=0;j<w;j+=5)box(x0+j,y0+i*12,2,1,0,grid);
    if(!trend_count)return;
    int low=trend[0],high=low;
    for(unsigned i=1;i<trend_count;i++){low=min(low,trend[i]);high=max(high,trend[i]);}
    int span=max(1000,high-low+300);
    low=(low+high-span)/2;
    int x=0,y=0;
    for(unsigned i=0;i<trend_count;i++){
        int px=x0+(60-(int)trend_count+(int)i)*(w-1)/59;
        int py=y0+h-1-(trend[i]-low)*(h-1)/span;
        if(i){
            for(int j=x;j<px;j++){
                int yy=y+(py-y)*(j-x)/(px-x);
                box(j,yy,1,y0+h-yy,0,blend(tile,mint,2));
            }
            stroke(x,y,px,py,1,mint);
        }
        x=px;y=py;
    }
    disc(x,y,4,mint);disc(x,y,1,tile);
}

static void trim_label(int,int,int,const char*,int,Color);
static void go(int screen,uint32_t now);
static JobView job;
static bool confirming;
static bool scan_press,scan_released;
static bool scan_ready(void){
    return job.source==SOURCE_SCAN && job.phase==JOB_DONE && !job.reason &&
           !job.first_fault && job.layers && using_card() && card_plan_details(job.file_id,NULL);
}
static uint32_t confirm_until;
#include "macro_screen.h"
#include "tools_screen.h"
#include "tune_screen.h"
#include "plate_screen.h"
static void home(void);
enum { MENU_ROOT,MENU_MOTION,MENU_SETUP,MENU_FILAMENT };
static unsigned panel_menu;

static bool idle_heat(void){
    return (ui.screen==HOME || ui.screen==PRINT_STATUS) && job.phase==JOB_IDLE &&
        job.source==SOURCE_NONE && reading.state==MON_LIVE && !reading.seconds &&
        (reading.target>0 || reading.drive>0);
}
static bool off_ready(void){
    return idle_heat() && !job.reason && !job.first_fault &&
        reading.temp>=500 && reading.temp<HOTEND_TRIP_CENTI_C;
}
static void heat_alert(void){
    bool ready=off_ready();
    mid(160,34,"Idle heater active",2,amber);
    tools_temperature();
    mid(160,146,ready?"Verify heater shutdown":"Temperature fault",1,amber);
    plate_key(8,166,304,66,ready?"Turn heater off":"Check power",amber,ready);
}
static void mesh_badge(char s[32],unsigned active,int trim){
    char n[12];trim_text(n,trim);
    if(active)snprintf(s,32,"Mesh %c  %s mm",'A'+active-1,n);
    else if(trim)snprintf(s,32,"Off  %s mm",n);
    else snprintf(s,32,"Mesh off");
}
// Display-only strip. Each real choice on the launcher uses a full tile.
static void status_strip(int y){
    char temp[16],note[28];
    Color bg=blend(ink,mint,2);
    box(9,y,302,26,7,bg);
    nozzle(25,y+13,mint,bg);
    bool valid=reading.state==MON_TEMP || reading.state==MON_LIVE;
    if(!valid){
        label(43,y+18,reading.state==MON_WAIT?"Connecting to controller":
            reading.state==MON_FAULT?"Controller fault":"Controller offline",0,amber);
        return;
    }
    temperature_label(temp,reading.temp);
    label(43,y+18,temp,0,white);
    int x=width(temp,0)+48;
    ring(x,y+9,2,mint,bg);label(x+4,y+18,"C",0,mint);
    const char *motor=motor_note(note);
    if(reading.target){
        char target[16];temperature_label(target,reading.target);
        right(300,y+18,target,0,amber);right(290-width(target,0),y+18,"Target",0,dim);
    }else{
        PlateBank bank=plate_view();
        char badge[32];unsigned active=sdConnected?bank.active:0;
        mesh_badge(badge,active,active?bank.trim[active-1]:0);
        if(!sdConnected)right(300,y+18,"SD offline",0,amber);
        else if(motor && job.motor_state!=MOTOR_OFF){
            int edge=300-width(motor,0)-9;
            right(300,y+18,motor,0,amber);
            if(edge>x+20)right(edge,y+18,active==1?"A":active==2?"B":"-",0,ice);
        }else right(300,y+18,badge,0,ice);
    }
}
static void menu_icon(int id,int x,int y,Color c){
    switch(id){
        case 0:icon(1,x,y,c,tile);break;
        case 1:for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)disc(x+8*i,y+8*j,2,c);break;
        case 2:for(int k=-1;k<=1;k++){disc(x-9,y+7*k,1,c);box(x-4,y-1+7*k,15,3,1,c);}break;
        case 3:ring(x,y,10,c,tile);box(x-5,y-12,11,7,0,tile);box(x-1,y-12,3,12,1,c);break;
        case 4:signal_icon(x-12,y+10,c);break;
        case 5:ring(x,y,10,c,tile);disc(x,y-4,1,c);box(x-1,y,3,6,1,c);break;
        case 6:target(x,y,9,tile,c);break;
        case 7:layer(x,y+6,11,c);layer(x,y+3,11,tile);layer(x,y,11,c);layer(x,y-3,11,tile);layer(x,y-6,11,c);break;
    }
}
static void menu_screen(void){
    if(panel_menu==MENU_ROOT){home();return;}
    if(panel_menu==MENU_FILAMENT){
        heading("Filament");tools_temperature();
        bool ok=tools_available() && reading.temp<=TOOL_START_MAX;
        mid(160,143,ok?"Load or unload filament":tools_available()?"Cooling before preheat":"Waiting for idle printer",1,ok?white:amber);
        box(8,171,304,60,10,ok?blend(ink,mint,3):tile);
        mid(160,207,"Preheat " TOOL_TARGET_TEXT " C",1,ok?mint:dim);return;
    }
    bool motion=panel_menu==MENU_MOTION;
    heading(motion?"Motion":"Settings");
    if(motion && present_available()){
        box(201,3,113,48,10,blend(ink,mint,3));mid(257,32,"Present",1,present_ready()?mint:dim);
    }
    const char *const names[]={"Jog XYZ","Bed mesh","Macros","Motors off","Network","Device info","Touch test","Mesh profiles"};
    for(int i=0;i<4;i++){
        int n=i+(motion?0:4),x=7+156*(i%2),y=58+90*(i/2);
        bool on=n!=3 || tools_available();
        Color c=!on?dim:n==3?amber:i==1 || i==2?ice:mint;
        box(x,y,149,84,12,tile);
        menu_icon(n,x+24,y+22,c);
        if(n!=3)chev(x+127,y+23,1,c);
        label(x+12,y+66,names[n],1,on?white:dim);
    }
}
static void menu_tap(int x,int y,uint32_t now){
    if(job.phase!=JOB_IDLE)return;
    if(panel_menu==MENU_ROOT){
        if(sdConnected && y>=51 && y<81 && x>=136 && x<312){
            go(PRINT_STATUS,now);panel_menu=MENU_SETUP;plate_parent=0;plate_page=P_PROFILES;return;
        }
        if(x<7 || x>=313 || y<85 || y>=232 || (x>=157 && x<163) || (y>=155 && y<160))return;
        int id=(y>=160?2:0)+(x>=163);
        if(id==0){ui.index=0;go(FILES,now);return;}
        go(PRINT_STATUS,now);
        if(id==1)panel_menu=MENU_MOTION;
        else if(id==2)panel_menu=MENU_FILAMENT;
        else panel_menu=MENU_SETUP;
        return;
    }
    if(y<51){
        if(x<67)panel_menu=MENU_ROOT;
        else if(panel_menu==MENU_MOTION && x>=201 && x<314 && present_ready()){
            if(present_press)job_command(JOB_PRESENT,job.seq,0);
        }
        return;
    }
    if(panel_menu==MENU_FILAMENT){
        if(x>=8 && x<312 && y>=171 && y<231 && tools_available() && reading.temp<=TOOL_START_MAX){
            if(preheat_press)job_command(JOB_PREHEAT,job.seq,0);
        }
        return;
    }
    int id=tile_index(x,y);
    if(id<0)return;
    if(panel_menu==MENU_MOTION){
        if(id==0 || id==1){plate_page=id?P_GRID:P_JOG;plate_parent=0;}
        else if(id==2)macro_open();
        else if(tool_press && tools_available())job_command(JOB_RELEASE,job.seq,0);
    }else if(panel_menu==MENU_SETUP){
        if(id==3){plate_page=P_PROFILES;plate_parent=0;}
        else go(id==0?NETWORK:id==1?INFO:TOUCH,now);
    }
}
bool ui_job(JobView v){
    if(v.phase!=JOB_IDLE && v.source!=SOURCE_JOG)plate_page=0;
    if(v.bridge && job.seq!=v.seq && !net.setup){
        panel_menu=MENU_ROOT;
        ui.screen=PRINT_STATUS;mac_mode=MAC_NONE;present_press=false;
        confirming=false;step_on_press=false;
    }
    // Follow only completed, verified motion. An open step picker stays
    // put during a normal Z adjustment. The grid remains the manual editor.
    if(v.phase==JOB_IDLE && (plate_page==P_GRID || plate_page==P_POINT ||
            (plate_page==P_FINE && plate_fine_parent==P_POINT))){
        if(guiding(v.guide) && v.referenced && v.present_left>1 &&
           plate_here(v.jog,guide_point(v.guide))){
            bool next=plate_selected!=guide_point(v.guide);
            plate_selected=guide_point(v.guide);
            if(plate_page!=P_FINE || next)plate_page=P_POINT;
        }else if((v.guide==GUIDE_DONE && job.guide!=GUIDE_DONE) || guiding(job.guide) ||
                 (v.jog.error && job.source==SOURCE_JOG)){
            plate_page=P_GRID;
        }
    }
    bool diff=job.guide!=v.guide || job.z_applied!=v.z_applied || (!!job.filament)!=(!!v.filament) || job.revision!=v.revision || job.layer!=v.layer || job.tuning!=v.tuning ||
      job.pause_left!=v.pause_left || job.motor_state!=v.motor_state || job.motor_left!=v.motor_left ||
      job.can_present!=v.can_present || job.phase!=v.phase || job.seq!=v.seq || job.percent!=v.percent ||
      job.left!=v.left || job.elapsed!=v.elapsed || job.reason!=v.reason ||
      job.total!=v.total || job.estimate!=v.estimate || job.tool!=v.tool;
    if(job.phase!=v.phase || job.seq!=v.seq){confirming=false;scan_press=scan_released=false;}
    if(job.seq!=v.seq || !v.can_present)present_press=false;
    if(job.tool!=v.tool || job.seq!=v.seq)step_on_press=false;
    if(mac_mode==MAC_ACTIVE && (v.seq!=mac_seq || v.phase==JOB_ERROR || v.phase==JOB_CANCELLED))mac_mode=MAC_NONE;
    if(v.phase!=JOB_IDLE && mac_mode!=MAC_ACTIVE)mac_mode=MAC_NONE;
    Tune previous=job.desired;
    job=v;
    if(tuning_open){
        if(!can_tune() || tuning_seq!=v.seq){tuning_open=false;diff=true;}
        else tune_refresh(previous);
    }
    return diff && !net.setup && (ui.screen==PRINT_STATUS || ui.screen==HOME || ui.screen==DETAIL);
}
static char *print_phase(void){
    switch(job.phase){
        case JOB_STARTING:return "Starting";
        case JOB_HOMING:return "Homing";
        case JOB_HEATING:return "Heating";
        case JOB_RUNNING:return job.source==SOURCE_SCAN?"Checking":"Printing";
        case JOB_PAUSING:return "Pausing";
        case JOB_PAUSED:return "Paused";
        case JOB_RESUMING:return "Resuming";
        case JOB_STOPPING:return "Stopping";
        case JOB_CANCELLED:return "Canceled";
        case JOB_DONE:return job.source==SOURCE_SCAN?"Checked":"Complete";
        case JOB_ERROR:return "Stopped";
        default:return "Idle";
    }
}
static void thermal_bar(void){
    bool live=reading.state==MON_LIVE||reading.state==MON_TEMP;
    Color c=live?mint:amber;
    box(8,138,304,43,10,tile);
    nozzle(26,159,c,tile);
    if(!live){
        label(47,165,reading.state==MON_FAULT?"Controller fault":reading.state==MON_LOST?"Controller offline":"Connecting...",1,c);
        return;
    }
    char measured[16],goal[16]="Off";
    temperature_label(measured,reading.temp);
    if(reading.target)temperature_label(goal,reading.target);
    label(44,154,"Hotend",0,dim);label(130,154,"Target",0,dim);
    label(44,174,measured,1,mint);
    int d=44+width(measured,1)+3;
    ring(d,163,2,mint,tile);label(d+3,174,"C",0,mint);
    label(130,174,goal,1,white);
    if(reading.target){d=130+width(goal,1)+3;ring(d,163,2,white,tile);label(d+3,174,"C",0,white);}
    temperature_trend();
}
static void job_button(int index,const char *name,unsigned action,Color accent){
    int x=index==2?164:8;
    bool on=job_allowed(job.phase,action) && job.reason==WHY_OK;
    if(action==JOB_RESUME && reading.state!=MON_LIVE && reading.state!=MON_TEMP)on=false;
    Color fg=on?accent:blend(tile,white,7);
    box(x,184,148,52,11,on?blend(ink,accent,3):tile);
    if(!index){
        box(x+14,204,4,13,1,fg);box(x+21,204,4,13,1,fg);
    }else if(index==1){
        for(int j=0;j<10;j++)box(x+11+j,204+(j*2)/3,1,13-2*((j*2)/3),0,fg);
    }else{
        stroke(x+13,205,x+23,215,1,fg);stroke(x+13,215,x+23,205,1,fg);
    }
    mid(x+85,216,name,1,on?white:fg);
}
static void time_cell(int x,const char *title,uint32_t sec,Color color){
    char value[16]="--:--:--";
    if(sec!=UINT32_MAX)duration_label(value,sec);
    label(x,104,title,0,dim);
    label(x,126,value,2,sec==UINT32_MAX?dim:color);
}
static void print_status(void){
    if(plate_page){plate_screen();return;}
    if(job.source==SOURCE_JOG){mid(160,128,"Jog & mesh in progress",1,mint);return;}
    if(tuning_open){tune_screen();return;}
    if(job.phase==JOB_IDLE && (mac_mode==MAC_LIST || mac_mode==MAC_REVIEW)){macro_screen();return;}
    if(job.phase==JOB_IDLE){menu_screen();return;}
    if(is_tool(job.source) && job.phase!=JOB_ERROR){tool_screen();return;}
    bool scan=job.source==SOURCE_SCAN,ended=job_ended(job.phase);
    bool error=job.phase==JOB_ERROR;
    PlanInfo selected={0};
    bool ready=scan_ready() && card_plan_details(job.file_id,&selected);
    Color accent=error||job.phase==JOB_PAUSED?amber:mint;
    const char *phase=print_phase();
    bool inprint=job.source==SOURCE_LOCAL && !ended;
    if(inprint){
        label(10,23,phase,1,accent);
        char badge[32];mesh_badge(badge,job.mesh_profile,job.z_saved+job.z_applied);
        if(width(badge,0)>105 && job.mesh_profile)badge[strlen(badge)-3]=0;
        label(10,44,width(badge,0)>105 && job.mesh_profile?badge+5:badge,0,ice);
        if(can_tune()&&!confirming){
            if(job.dynamic){
                char amt[12],caption[26];trim_text(amt,job.z_applied);
                snprintf(caption,sizeof caption,"Z %s",amt);
                plate_key(118,2,101,48,job.z_applied?caption:"Live Z",mint,true);
            }
            plate_key(225,2,90,48,"Tune",ice,true);
        }else right(304,30,"SD print",1,dim);
    }else{
        label(13,32,ready?"Print":scan?"File check":"Print status",1,white);
        right(303,31,phase,1,accent);
    }
    box(8,53,304,79,11,tile);
    const char *name=job.name[0]?job.name:scan?"Reading SD card":"Controller job";
    if(error){
        name=job.off_only && job.reason!=WHY_CUT?"Heater off unverified":job.reason==WHY_LIMITS?(
          job.limit_issue==LIMIT_DISABLED?"Soft endstops off":
          job.limit_issue==LIMIT_CHANGED?"Travel limits changed":
          job.limit_issue==LIMIT_GEOMETRY?"Travel limits differ":"M211 reply unverified"):
          job.reason==WHY_POSITION?"Check position":
          job.reason==WHY_XY?"Check XY homing":
          job.reason==WHY_CUT?"CUT POWER NOW":job.reason==WHY_HOT?"Temperature fault":
          job.reason==WHY_COLD?"Check idle / heat off":job.reason==WHY_HOME?"Check homing":
          job.reason==WHY_BUSY?"SD card busy":job.reason==WHY_LOST?"Lost connection":
          job.reason==WHY_RESPONSE?"Check controller":job.reason==WHY_TIMEOUT?"No confirmation":"File check failed";
    }
    trim_label(18,72,231,name,width(name,1)>231?0:1,white);
    if(error||!job.total)right(300,72,"--%",1,dim);
    else{right(280,73,num(job.percent),job.percent==100?1:2,accent);right(300,72,"%",1,accent);}
    box(19,78,282,6,3,blend(tile,dim,4));
    if(!error&&job.percent)box(19,78,max(4,(int)(282*job.percent/100)),6,3,accent);
    box(158,94,1,30,0,blend(tile,dim,4));
    time_cell(19,scan?"Check time":"Print time",error?UINT32_MAX:job.elapsed,mint);
    bool estimate=scan&&job.phase==JOB_DONE;
    if(ended && !error && !scan && job.motor_state!=MOTOR_NONE){
        if(job.motor_state==MOTOR_COUNTING && job.motor_left)
            time_cell(174,"Motors off in",job.motor_left,amber);
        else{
            label(174,105,"Motors",0,dim);
            label(174,126,job.motor_state==MOTOR_OFF?"Released":
                job.motor_state==MOTOR_UNCERTAIN?"Unconfirmed":"Checking...",1,
                job.motor_state==MOTOR_OFF?mint:amber);
        }
    }else time_cell(174,estimate?"Est. print time":"Est. time left",estimate?(job.estimate?job.estimate:UINT32_MAX):
      (error||job.phase==JOB_CANCELLED?UINT32_MAX:job.left),ice);
    if(job.reason==WHY_CUT){
        box(8,138,304,43,10,amber);mid(160,165,"Check heater power!",1,ink);
    }else if(error && job.reason==WHY_LIMITS){
        box(8,138,304,43,10,blend(ink,amber,2));
        mid(160,155,job.source==SOURCE_LOCAL?"Print travel blocked":"Z90 move blocked",0,amber);
        mid(160,173,job.limit_issue==LIMIT_DISABLED?"Check software endstops":
            job.limit_issue==LIMIT_CHANGED?"M211 changed during test":
            job.limit_issue==LIMIT_GEOMETRY?"Check XYZ travel settings":"Check controller response",0,white);
    }else if(scan && error && job.check_error){
        box(8,138,304,43,10,blend(ink,amber,2));
        mid(160,155,pla_reason(job.check_error),0,amber);
        right(151,173,"Line",0,dim);label(159,173,num(job.plan_line),0,white);
    }else if(estimate && job.layers){
        box(8,138,304,43,10,blend(ink,mint,3));
        if(ready){
            mid(160,154,reading.temp>=4500?"Hot nozzle / Clear plate / PLA loaded":
                "Clear plate / PLA loaded / Stay here",0,reading.temp>=4500?amber:white);
            label(16,173,num(job.layers),0,mint);label(49,173,"layers",0,dim);
            if(selected.active){
                char offset[12],tag[32];trim_text(offset,selected.trim);
                snprintf(tag,sizeof tag,"Mesh %c  Z%s",selected.active==1?'A':'B',offset);
                mid(162,173,tag,0,mint);
                right(302,173,selected.edges?"Edge":"Mapped",0,selected.edges?amber:ice);
            }else right(302,173,selected.stats.fan_requested?"210 C / Part fan":"PLA 210 C",0,amber);
        }else mid(160,164,"Recheck file on SD",0,amber);
    }else if(estimate && job.flags){
        box(8,138,304,43,10,blend(ink,amber,2));
        mid(160,155,job.flags&WARN_ZERO?"Review Z0 travel":"Review motion limits",0,amber);
        mid(160,173,(job.flags&(WARN_ZERO|WARN_LIMITS))==(WARN_ZERO|WARN_LIMITS)?
           "File also raises speed limits":"Check slicer settings",0,white);
    }else thermal_bar();
    if((job.phase==JOB_PAUSED || job.phase==JOB_RESUMING) && job.source==SOURCE_LOCAL){
        char countdown[44];
        snprintf(countdown,sizeof countdown,"Resume in %u s or cancel",(unsigned)job.pause_left);
        box(8,45,304,28,9,tile);mid(160,66,countdown,0,amber);
    }
    if(ready){
        box(8,185,109,50,11,tile);mid(62,217,"Back",1,white);
        box(124,185,188,50,11,blend(ink,amber,4));mid(218,217,"Heat + print",1,amber);
    }else if(ended){
        box(8,185,304,50,11,blend(ink,ice,3));mid(160,217,"Dismiss",1,ice);
    }else{
        if(scan)mid(82,215,"File stays on SD",0,dim);
        else if(job.phase==JOB_PAUSED)job_button(1,"Resume",JOB_RESUME,ice);
        else job_button(0,"Pause",JOB_PAUSE,mint);
        job_button(2,scan?"Stop check":"Cancel",JOB_CANCEL,amber);
    }
    if(confirming){
        box(0,44,320,196,0,ink);
        box(8,49,304,123,12,tile);
        mid(160,82,"Cancel this print?",2,white);
        trim_label(22,112,276,name,0,ice);
        mid(160,148,"You cannot resume after cancel.",0,dim);
        box(8,185,146,48,10,blend(ink,ice,3));mid(81,215,"Go back",1,ice);
        box(165,185,147,48,10,blend(ink,amber,3));mid(238,215,"Yes, cancel",1,amber);
    }
}
static void status_tap(int x,int y,uint32_t now){
    if(plate_page){plate_tap(x,y,now);return;}
    if(job.source==SOURCE_JOG)return;
    if(tuning_open){tune_tap(x,y);return;}
    if(job.phase==JOB_IDLE){
        if(mac_mode!=MAC_NONE){macro_tap(x,y);return;}
        menu_tap(x,y,now);return;
    }
    if(is_tool(job.source) && job.phase!=JOB_ERROR){tool_tap(x,y);return;}
    if(confirming){
        if(job.source==SOURCE_LOCAL && y>=185 && y<234 && x>=165 && x<312 && (int32_t)(confirm_until-now)>0)
            job_command(JOB_CANCEL,job.seq,0);
        confirming=false;return;
    }
    if(y<51){
        bool direct=x>=118 && x<219 && job.dynamic;
        if((direct || (x>=225 && x<315)) && y>=2 && y<50 && can_tune()){
            tune_page=0;z_shortcut=direct;
            tuning_open=true;tuning_press=false;live_z_open=direct;tuning_draft=job.desired;
            tuning_seq=job.seq;tuning_rev=job.revision;
        }
        return;
    }
    if(y<184||y>=236||x<8||x>=312)return;
    if(scan_ready()){
        // A touch begun while the progress/cancel screen was up cannot start heat.
        if(!scan_press || press_session!=job.seq)return;
        scan_press=false;
        if(x>=124 && x<312 && y>=185 && y<235){
            if(job_command(JOB_START,job.seq,job.file_id))scan_released=false;
        }else if(x<117 && job_command(JOB_CLEAR,job.seq,0))go(FILES,now);
        return;
    }
    if(job_ended(job.phase)){job_command(JOB_CLEAR,job.seq,0);return;}
    if(job.reason!=WHY_OK || (job.source==SOURCE_SCAN && x<164))return;
    if(x<156 && job_allowed(job.phase,JOB_PAUSE))job_command(JOB_PAUSE,job.seq,0);
    else if(x<156 && job_allowed(job.phase,JOB_RESUME) && (reading.state==MON_TEMP || reading.state==MON_LIVE))job_command(JOB_RESUME,job.seq,0);
    else if(x>=164 && job_allowed(job.phase,JOB_CANCEL)){
        if(job.source==SOURCE_LOCAL){confirming=true;confirm_until=now+10000;}
        else job_command(JOB_CANCEL,job.seq,0);
    }
}
