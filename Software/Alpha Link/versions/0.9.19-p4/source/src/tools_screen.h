// Local panel only. Preheat never schedules a move. The release of a
// tap must still be in the same ready state in which the tap began.
static unsigned tools_prompt;
static bool step_on_press;
static uint32_t press_session;
static bool tools_available(void){
    return job.motor_state!=MOTOR_RELEASING && reading.state==MON_LIVE && !reading.seconds &&
           tools_idle(reading.temp,reading.target,reading.drive);
}
static bool can_step(void){
    return job.source==SOURCE_FILAMENT && job.phase==JOB_RUNNING &&
           job.tool==TOOL_READY && job.left && reading.state==MON_TEMP &&
           tools_hot(reading.temp,reading.target);
}
static void tool_key(int index,const char *text,Color color,bool enabled,bool stop){
    int x=8+103*index,cx=x+49;
    Color bg=enabled?blend(ink,color,3):tile;
    Color fg=enabled?color:blend(tile,white,7);
    box(x,173,98,60,11,bg);
    if(index){
        int d=index==1?1:-1;
        stroke(cx,189-8*d,cx,189+7*d,1,fg);
        stroke(cx-6,189+d,cx,189+7*d,1,fg);
        stroke(cx+6,189+d,cx,189+7*d,1,fg);
        box(cx-9,189+11*d,19,2,1,fg);
    }else if(stop)box(cx-8,182,17,17,3,fg);
    else{
        ring(cx,191,9,fg,bg);box(cx-4,180,9,6,1,bg);
        box(cx-1,178,3,12,1,fg);
    }
    mid(cx,222,text,0,enabled?white:fg);
}
static void tools_buttons(bool active){
    bool ok=active && can_step();
    tool_key(0,active?"Stop":"Motors off",amber,
             active?job_allowed(job.phase,JOB_CANCEL):tools_available(),active);
    tool_key(1,"Feed",mint,ok && macro_direction(job.step.op,true),false);
    tool_key(2,"Retract",ice,ok && macro_direction(job.step.op,false),false);
}
static void tools_temperature(void){
    bool valid=reading.state==MON_TEMP || reading.state==MON_LIVE;
    box(8,46,304,60,11,tile);
    if(!valid){
        mid(160,83,reading.state==MON_WAIT?"Connecting...":
            reading.state==MON_FAULT?"Controller fault":"Controller offline",1,amber);
        return;
    }
    nozzle(28,76,mint,tile);
    label(48,66,"Nozzle",0,dim);label(184,66,"Target",0,dim);
    box(160,57,1,38,0,blend(tile,dim,4));
    char value[16];
    temperature_label(value,reading.temp);
    label(48,94,value,2,mint);
    int x=48+width(value,2)+6;
    ring(x,79,2,mint,tile);label(x+4,94,"C",0,mint);
    if(!reading.target){
        label(184,94,"Off",2,white);
        if(themeId==THEME_RIOT && job.phase==JOB_IDLE){
            cut_key(250,50,54,52,6,palette[THEME_RIOT].d);
            riot_avatar(256,55);
        }
    }
    else{
        temperature_label(value,reading.target);
        label(184,94,value,2,white);
        x=184+width(value,2)+6;
        ring(x,79,2,white,tile);label(x+4,94,"C",0,white);
    }
}
static void tool_prompt_screen(void){
    bool heat=tools_prompt==JOB_PREHEAT;
    box(0,0,320,240,0,ink);
    label(14,29,heat?"Load / unload":"Motor control",2,white);
    box(8,46,304,122,12,tile);
    mid(160,82,heat?"Preheat to " TOOL_TARGET_TEXT " C?":"Release all motors?",2,white);
    mid(160,114,heat?"When ready, tap Feed or Retract.":"All axes will lose holding torque.",0,dim);
    mid(160,137,heat?"Each tap moves 5 mm.":"Keep clear of the axes.",0,dim);
    box(8,181,146,52,10,blend(ink,ice,3));mid(81,213,"Back",1,ice);
    box(165,181,147,52,10,blend(ink,amber,3));
    mid(238,213,heat?"Preheat":"Motors off",1,amber);
}
static const char *motor_note(char *s){
    if(job.motor_state==MOTOR_RELEASING)return "Releasing motors...";
    if(job.motor_state==MOTOR_UNCERTAIN)return "Motor release unconfirmed";
    if(job.motor_state==MOTOR_WAIT)return "Waiting for verified idle";
    if(job.motor_state==MOTOR_OFF)return "Motors released";
    if(job.motor_state!=MOTOR_COUNTING)return NULL;
    if(!job.motor_left)return "Checking idle status";
    char *p=s;
    const char *prefix="Motors off in ";
    while(*prefix)*p++=*prefix++;
    *p++=(char)('0'+job.motor_left/60);*p++=':';
    *pair_digit(p,job.motor_left%60)=0;
    return s;
}
static void idle_tools(void){
    tools_temperature();
    bool ok=tools_available(),heat=ok && reading.temp<=TOOL_START_MAX;
    Color bg=heat?blend(ink,mint,3):tile;
    char buf[24];const char *note=motor_note(buf);
    box(8,113,304,note?35:53,10,bg);
    int dy=note?-9:0;
    if(heat){
        label(21,146+dy,"Load / unload",1,white);
        right(264,145+dy,"Preheat " TOOL_TARGET_TEXT,0,mint);
        ring(268,135+dy,2,mint,bg);label(272,145+dy,"C",0,mint);
        chev(292,139+dy,1,mint);
    }else mid(160,145+dy,ok?"Cooling before preheat":
        reading.state==MON_LIVE?"Waiting for idle printer":"Waiting for live status",0,dim);
    if(note)mid(160,166,note,0,job.motor_state==MOTOR_OFF?mint:amber);
    tools_buttons(false);
}
static void tool_screen(void){
    bool presenting=job.source==SOURCE_PRESENT;
    bool service=job.source==SOURCE_MACRO || presenting;
    bool motors=job.source==SOURCE_MOTORS || job.step.op==MC_RELEASE;
    bool heat_only=job.step.op==MC_PREHEAT;
    bool ending=job.phase==JOB_STOPPING;
    bool ended=job_ended(job.phase);
    bool moving=job.tool==TOOL_MOVING || job.tool==TOOL_FEED || job.tool==TOOL_RETRACT;
    bool ready=can_step();
    if(presenting)label(12,29,"Present print",1,white);
    else if(job.step.op)label(12,29,macro_title(job.step.op),1,white);
    else label(12,30,motors?"Motors off":"Load / unload",2,white);
    const char *state=ended?"Done":ending?"Stopping":motors||service?"Working":
        job.phase==JOB_STARTING?"Starting":moving?"Moving":ready?"Ready":
        job.phase==JOB_RUNNING?(heat_only?"Holding":"Waiting"):"Heating";
    Color c=ended||ready?mint:amber;
    int w=width(state,0)+24;
    box(312-w,7,w,29,12,blend(ink,c,2));mid(312-w/2,27,state,0,c);
    tools_temperature();
    if(ended){
        mid(160,135,presenting?(job.phase==JOB_DONE?"Print presented":"Canceled"):service?(job.phase==JOB_DONE?(job.step.op==MC_HOME?"Home complete":"Step complete"):"Canceled"):motors?(job.phase==JOB_DONE?"Motors released":"Canceled"):"Heater off",1,mint);
        char buf[24];const char *note=motor_note(buf);
        if(note && !motors)mid(160,158,note,0,job.motor_state==MOTOR_OFF?mint:amber);
        box(8,181,304,52,10,blend(ink,ice,3));mid(160,214,macro_next()?"Review next step":"Done",1,ice);
    }else if(service){
        if(presenting){
            const char *msg=ending?"Stopping...":job.phase==JOB_HOMING?"Homing X and Y":
                job.phase==JOB_RUNNING?"Moving to Z90":"Checking position";
            mid(160,133,msg,1,white);
            mid(160,155,"Keep clear of moving axes",0,amber);
        }else mid(160,140,ending?"Stopping...":job.phase==JOB_HOMING?"Keep clear of axes":"Checking printer...",1,white);
        tool_key(0,"Stop",amber,job_allowed(job.phase,JOB_CANCEL),true);
    }else if(motors){
        mid(160,141,"Releasing motors...",1,white);
    }else{
        if(ending)mid(160,138,"Checking heater off...",1,amber);
        else if(job.phase==JOB_RUNNING){
            char amount[]="5 mm per tap";
            if(job.step.mm)amount[0]=(char)('0'+job.step.mm);
            label(15,132,heat_only?"Holding heat":moving?"Moving filament":ready?amount:
                job.left<=4?"Finishing...":"Stabilizing...",1,white);
            char left[16];duration_label(left,job.left);
            right(304,132,left+3,1,ice);
            if(!moving && job.tool_mm && job.tool_mm<(job.step.mm?job.step.mm:5)){
                char msg[]="Last tap stopped at 0 mm";
                msg[20]=(char)('0'+job.tool_mm);
                mid(160,154,msg,0,amber);
            }else mid(160,154,"Heater turns off at 00:00",0,dim);
        }else{
            mid(160,131,"Preheating to " TOOL_TARGET_TEXT " C",1,white);
            mid(160,154,heat_only?"No extrusion":"Unlocks at 200 C after 4 readings",0,dim);
        }
        tools_buttons(true);
    }
}
static void tool_tap(int x,int y,uint32_t now){
    if(tools_prompt){
        unsigned action=tools_prompt;
        int32_t remain=(int32_t)(confirm_until-now);
        if(x>=165 && x<312 && y>=181 && y<233 && remain>19000)return;
        tools_prompt=0;
        if(x>=165 && x<312 && y>=181 && y<233 && remain>0 &&
           job.phase==JOB_IDLE && tools_available() &&
           (action==JOB_RELEASE || reading.temp<=TOOL_START_MAX))
            job_command(action,job.seq,0);
        return;
    }
    if(job_ended(job.phase)){
        if(y>=181 && y<233 && x>=8 && x<312 && job_command(JOB_CLEAR,job.seq,0)){
            if(macro_next()){mac_step++;macro_review(now);}
            else mac_mode=MAC_NONE;
        }
        return;
    }
    if(job.phase==JOB_IDLE && x>=8 && x<312 && y>=113 && y<(job.motor_state==MOTOR_NONE?166:148) &&
       tools_available() && reading.temp<=TOOL_START_MAX){
        tools_prompt=JOB_PREHEAT;confirm_until=now+20000;return;
    }
    if(y<173 || y>=233 || x<8 || x>=312 || (x-8)%103>=98)return;
    int key=(x-8)/103;
    if(job.phase==JOB_IDLE){
        if(key || !tools_available())return;
        tools_prompt=JOB_RELEASE;
        confirm_until=now+20000;
    }else if(job.source==SOURCE_FILAMENT || job.source==SOURCE_MACRO || job.source==SOURCE_PRESENT){
        if(!key && job_allowed(job.phase,JOB_CANCEL))job_command(JOB_CANCEL,job.seq,0);
        else if(key && macro_direction(job.step.op,key==1) && step_on_press && press_session==job.seq && can_step())
            job_command(key==1?JOB_FEED:JOB_RETRACT,job.seq,0);
    }
}
