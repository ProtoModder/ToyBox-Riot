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
    return changed && ui.screen==PRINT_STATUS && !net.setup;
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
static void clock_icon(int x,int y,Color c,Color bg){
    ring(x,y,9,c,bg);stroke(x,y,x,y-4,1,c);stroke(x,y,x+3,y+2,1,c);
}
static void status_strip(int y){
    box(10,y,300,26,6,blend(ink,mint,2));
    clock_icon(29,y+13,mint,blend(ink,mint,2));
    label(48,y+18,"Print status",0,mint);
    right(279,y+18,"Open",0,white);chev(291,y+13,1,mint);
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
static bool confirming,arming;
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
bool ui_job(JobView v){
    if(v.phase!=JOB_IDLE && v.source!=SOURCE_JOG)plate_page=0;
    if(job.seq!=v.seq)plate_arm=0;
    if(v.bridge && job.seq!=v.seq && !net.setup){
        ui.screen=PRINT_STATUS;mac_mode=MAC_NONE;present_prompt=false;
        confirming=arming=false;tools_prompt=0;step_on_press=false;
    }
    bool diff=job.z_applied!=v.z_applied || (!!job.filament)!=(!!v.filament) || job.revision!=v.revision || job.layer!=v.layer || job.tuning!=v.tuning ||
      job.motor_state!=v.motor_state || job.motor_left!=v.motor_left ||
      job.can_present!=v.can_present || job.phase!=v.phase || job.seq!=v.seq || job.percent!=v.percent ||
      job.left!=v.left || job.elapsed!=v.elapsed || job.reason!=v.reason ||
      job.total!=v.total || job.estimate!=v.estimate || job.tool!=v.tool;
    if(job.phase!=v.phase || job.seq!=v.seq){confirming=arming=false;tools_prompt=0;scan_press=scan_released=false;}
    if(job.seq!=v.seq || !v.can_present)present_prompt=present_press=false;
    if(job.tool!=v.tool || job.seq!=v.seq)step_on_press=false;
    if(mac_mode==MAC_ACTIVE && (v.seq!=mac_seq || v.phase==JOB_ERROR || v.phase==JOB_CANCELLED))mac_mode=MAC_NONE;
    if(v.phase!=JOB_IDLE && mac_mode!=MAC_ACTIVE)mac_mode=MAC_NONE;
    job=v;
    if(tuning_open && live_z_open && can_tune() && tuning_seq==v.seq && tuning_rev!=v.revision){
        tuning_rev=v.revision;tuning_press=false;
    }
    if(tuning_open && (!can_tune() || tuning_seq!=v.seq || tuning_rev!=v.revision)){
        tuning_open=false;diff=true;
    }
    return diff && !net.setup && (ui.screen==PRINT_STATUS || ui.screen==DETAIL);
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
    int x=8+103*index;
    bool on=job_allowed(job.phase,action) && job.reason==WHY_OK;
    if(action==JOB_RESUME && reading.state!=MON_LIVE && reading.state!=MON_TEMP)on=false;
    Color fg=on?accent:blend(tile,white,7);
    box(x,188,98,45,11,on?blend(ink,accent,3):tile);
    if(!index){
        box(x+14,204,4,13,1,fg);box(x+21,204,4,13,1,fg);
    }else if(index==1){
        for(int j=0;j<10;j++)box(x+11+j,204+(j*2)/3,1,13-2*((j*2)/3),0,fg);
    }else{
        stroke(x+13,205,x+23,215,1,fg);stroke(x+13,215,x+23,205,1,fg);
    }
    mid(x+59,216,name,0,on?white:fg);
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
    if(tools_prompt){tool_prompt_screen();return;}
    if(is_tool(job.source) && job.phase!=JOB_ERROR){tool_screen();return;}
    bool idle=job.phase==JOB_IDLE,scan=job.source==SOURCE_SCAN,ended=job_ended(job.phase);
    bool error=job.phase==JOB_ERROR;
    PlanInfo selected={0};
    bool ready=scan_ready() && card_plan_details(job.file_id,&selected);
    Color accent=error||job.phase==JOB_PAUSED?amber:mint;
    box(8,4,41,35,9,tile);
    for(int j=0;j<3;j++)box(19,14+j*6,19,3,1,white);
    if(idle){
        box(57,4,119,35,9,blend(ink,mint,3));mid(109,27,"Macros",1,mint);chev(158,21,1,mint);
    }else label(58,28,ready?"Print":scan?"Preflight":ended?"Print":"Print status",1,white);
    const char *phase=print_phase();
    int w=width(phase,0)+14;
    if(idle)plate_key(180,4,61,35,"Jog",ice,true);
    else{box(237-w,9,w,26,10,blend(ink,accent,2));
        mid(237-w/2,27,phase,0,accent);}
    box(245,4,67,35,9,blend(ink,ice,3));
    mid(279,27,"Files",0,ice);
    if(job.source==SOURCE_LOCAL && !ended){
        box(0,0,52,44,0,ink);
        if(themeId==THEME_RIOT)riot_avatar(5,1);
        else{layer(25,26,14,ice);layer(25,22,14,ink);layer(25,19,14,mint);}
        box(242,0,78,44,0,ink);
        if(can_tune()&&!confirming)tune_key(245,3,67,"Tune",ice,true);
        else mid(278,27,"SD",0,ice);
    }
    if(idle){idle_tools();return;}
    box(8,45,304,87,11,tile);
    const char *name=idle?"No active print":job.name[0]?job.name:scan?"Reading SD card":"Controller job";
    if(error){
        name=job.reason==WHY_LIMITS?(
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
    trim_label(18,68,231,name,width(name,1)>231?0:1,white);
    if(idle||error||!job.total)right(300,68,"--%",1,dim);
    else{right(280,69,num(job.percent),job.percent==100?1:2,accent);right(300,68,"%",1,accent);}
    box(19,78,282,6,3,blend(tile,dim,4));
    if(!idle&&!error&&job.percent)box(19,78,max(4,(int)(282*job.percent/100)),6,3,accent);
    box(158,94,1,30,0,blend(tile,dim,4));
    time_cell(19,scan?"Check time":"Print time",idle?(reading.state==MON_LIVE?reading.seconds:UINT32_MAX):
       error?UINT32_MAX:job.elapsed,mint);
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
      (idle||error||job.phase==JOB_CANCELLED?UINT32_MAX:job.left),ice);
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
        box(8,45,304,28,9,tile);mid(160,66,"60s pause limit. Resume or cancel.",0,amber);
    }
    if(ready){
        box(8,188,109,45,11,tile);mid(62,217,"Back",1,white);
        box(124,188,188,45,11,blend(ink,amber,4));mid(218,217,"Heat + print",1,amber);
    }else if(ended){
        box(8,188,304,45,11,blend(ink,ice,3));mid(160,217,"Dismiss",1,ice);
    }else{
        job_button(0,"Pause",JOB_PAUSE,mint);job_button(1,"Resume",JOB_RESUME,ice);
        job_button(2,"Cancel",JOB_CANCEL,amber);
    }
    if(confirming){
        box(0,44,320,196,0,ink);
        box(8,49,304,123,12,tile);
        mid(160,82,scan?"Cancel file check?":"Cancel this print?",2,white);
        trim_label(22,112,276,name,0,ice);
        mid(160,148,scan?"Your file stays on the card.":"You cannot resume after cancel.",0,dim);
        box(8,185,146,48,10,blend(ink,ice,3));mid(81,215,"Go back",1,ice);
        box(165,185,147,48,10,blend(ink,amber,3));mid(238,215,"Yes, cancel",1,amber);
    }
}
static void status_tap(int x,int y,uint32_t now){
    if(plate_page){plate_tap(x,y,now);return;}
    if(job.source==SOURCE_JOG)return;
    if(tuning_open){tune_tap(x,y);return;}
    if(job.phase==JOB_IDLE && !tools_prompt){
        if(mac_mode!=MAC_NONE){macro_tap(x,y,now);return;}
        if(x>=180 && x<241 && y<42){plate_page=1;plate_arm=0;return;}
        if(x>=57 && x<176 && y<42){macro_open();return;}
    }
    if(tools_prompt || (is_tool(job.source) && job.phase!=JOB_ERROR) ||
       (job.phase==JOB_IDLE && y>=44)){tool_tap(x,y,now);return;}
    if(confirming){
        if(y>=185 && y<234 && x>=165 && x<312 && (int32_t)(confirm_until-now)>0)
            job_command(JOB_CANCEL,job.seq,0);
        confirming=false;return;
    }
    if(y<44){
        if(x>=245 && x<312 && y>=3 && y<41 && can_tune()){
            tuning_open=true;tuning_press=false;live_z_open=false;tuning_draft=job.desired;
            tuning_seq=job.seq;tuning_rev=job.revision;
            return;
        }
        if(job.source==SOURCE_LOCAL && !job_ended(job.phase))return;
        if(x<55||x>=240){ui.index=0;go(x<55?HOME:FILES,now);}
        return;
    }
    if(y<186||y>235||x<7||x>312)return;
    if(scan_ready()){
        // A touch begun while the progress/cancel screen was up cannot start heat.
        if(!scan_press || press_session!=job.seq)return;
        scan_press=false;
        if(x>=124 && x<312 && y>=188 && y<233){
            if(job_command(JOB_START,job.seq,job.file_id))scan_released=false;
        }else if(x<117 && job_command(JOB_CLEAR,job.seq,0))go(FILES,now);
        return;
    }
    if(job_ended(job.phase)){job_command(JOB_CLEAR,job.seq,0);return;}
    if(job.reason!=WHY_OK)return;
    if(x<106 && job_allowed(job.phase,JOB_PAUSE))job_command(JOB_PAUSE,job.seq,0);
    else if(x>=111 && x<209 && job_allowed(job.phase,JOB_RESUME))job_command(JOB_RESUME,job.seq,0);
    else if(x>=214 && job_allowed(job.phase,JOB_CANCEL)){confirming=true;confirm_until=now+10000;}
}
