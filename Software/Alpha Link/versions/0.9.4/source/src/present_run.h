#pragma once
// Only the UART owner executes presentation. The post-print path needs a
// completed verified job. An independent panel test must recreate and check
// the actual starting position. Neither action is an ALM1 opcode.
enum { PRESENT_START_Z=35, PRESENT_END_Z=90, PRESENT_STEP=5 };

static bool present_word(const char **p,const char *word){
    size_t n=strlen(word);
    if(strncmp(*p,word,n))return false;
    *p+=n;return true;
}
static void present_spaces(const char **p){while(**p==' ')(*p)++;}
static bool present_axis(const char **p,char axis,unsigned target){
    present_spaces(p);
    if(**p!=axis)return false;
    (*p)++;
    if(**p==':')(*p)++;
    present_spaces(p);
    uint32_t v;
    if(!take_decimal(p,&v) || v!=target)return false;
    if(**p=='.'){
        (*p)++;
        unsigned n=0;
        while(**p=='0'){n++;(*p)++;}
        if(!n || n>4)return false;
    }
    return **p==' ' || **p=='\r';
}
// M211 describes configured travel. Never derive a move target from it.
// This Alpha uses the Marlin 1.1.x language_cn.h one-byte MSG_ON (B3)
// and MSG_OFF (B5). Accept that encoding only for the captured report.
// See ZLimits/M211.reply for the wire bytes including the separate ack.
enum { LIMIT_STD90=1, LIMIT_STD98, LIMIT_ALPHA98 };
_Static_assert(PRESENT_END_Z==90 && PRESENT_END_Z<98, "Preserve Z90 target");
static unsigned present_profile(const char *p,uint8_t *issue){
    *issue=LIMIT_UNREAD;
    if(!strcmp(p,"echo:Soft endstops: \xB3   Min: X0.00 Y0.00 Z0.00  Max: X80.00 Y80.00 Z98.00\r\n"))
        return LIMIT_ALPHA98;
    // Recognize the single-line and split Marlin reports. M211 has NO
    // arguments. Never enable, disable or change a limit to make it pass.
    present_word(&p,"echo:");present_spaces(&p);
    if(present_word(&p,"Soft endstops:")){
        present_spaces(&p);
        if(present_word(&p,"Off ") || present_word(&p,"OFF ") || present_word(&p,"\xB5 ")){
            *issue=LIMIT_DISABLED;return 0;
        }
        if(present_word(&p,"\xB3 ")){*issue=LIMIT_GEOMETRY;return 0;}
        if(!present_word(&p,"On") && !present_word(&p,"ON"))return 0;
    }else{
        present_word(&p,"Soft endstops\r\n");
        present_word(&p,"echo:");present_spaces(&p);
        if(present_word(&p,"M211 S0 ")){*issue=LIMIT_DISABLED;return 0;}
        if(!present_word(&p,"M211 S1 ; "))return false;
        if(!present_word(&p,"ON") && !present_word(&p,"On"))return false;
    }
    if(*p!=' ' && *p!='\r')return false;
    present_spaces(&p);
    if(present_word(&p,"\r\n")){present_word(&p,"echo:");present_spaces(&p);}
    *issue=LIMIT_GEOMETRY;
    if(!present_word(&p,"Min:") || !present_axis(&p,'X',0) ||
       !present_axis(&p,'Y',0) || !present_axis(&p,'Z',0))return false;
    present_spaces(&p);
    if(present_word(&p,"\r\n")){present_word(&p,"echo:");present_spaces(&p);}
    if(!present_word(&p,"Max:") || !present_axis(&p,'X',80) ||
       !present_axis(&p,'Y',80))return 0;
    const char *zp=p;
    unsigned profile=LIMIT_STD90;
    if(!present_axis(&p,'Z',PRESENT_END_Z)){
        p=zp;profile=LIMIT_STD98;
        if(!present_axis(&p,'Z',98))return 0;
    }
    present_spaces(&p);
    return !strcmp(p,"\r\n")?profile:0;
}
static bool present_bounds(JobView *j,const char *frame){
    uint8_t issue;
    unsigned profile=present_profile(frame,&issue);
    if(!profile){j->limit_issue=issue;return false;}
    if(j->limit_profile && j->limit_profile!=profile){
        j->limit_issue=LIMIT_CHANGED;return false;
    }
    j->limit_profile=(uint8_t)profile;
    return true;
}

static bool present_coordinates(const char *p,unsigned z,bool homed){
    // The only verified print ends at X35.29 Y29.467, E0, absolute Z35.
    // Check both the controller coordinates and synchronized step counts.
    if(!present_word(&p,homed?"X:80.00 Y:80.00 Z:":"X:35.29 Y:29.47 Z:"))return false;
    uint32_t height,xcount,ycount,zcount;
    if(!take_decimal(&p,&height) || height!=z ||
       !present_word(&p,".00 E:0.00 Count X:") || !take_decimal(&p,&xcount) ||
       !present_word(&p," Y:") || !take_decimal(&p,&ycount) ||
       !present_word(&p," Z:") || !take_decimal(&p,&zcount) ||
       strcmp(p,"\r\n") || zcount!=z*400u)return false;
    if(homed)return xcount==7529 && ycount==7529;
    return xcount>=3320 && xcount<=3322 && ycount>=2772 && ycount<=2774;
}
static bool present_position(const char *p,unsigned z,bool homed){
    if(z<PRESENT_START_Z || z>PRESENT_END_Z || (homed && z!=PRESENT_END_Z))return false;
    return present_coordinates(p,z,homed);
}
typedef enum { P_LIMITS, P_POSITION, P_SWITCHES, P_HOME_XY, P_TEST_HOME, P_TEST_STOPS } PresentRead;
static bool present_exchange(JobView *j,PresentRead op,unsigned z,bool homed){
    static const char *const commands[]={"M211\n","M114\n","M119\n","G28 X Y\n","M114\n","M119\n"};
    const char *tx=commands[op];
    int len=(int)strlen(tx);
    bool home=op==P_HOME_XY;
    if(!idle() || !clean() || cancelled() || uart_write_bytes(port,tx,len)!=len)return false;
    int64_t end=esp_timer_get_time()+(home?20000000:1000000);
    char frame[256];
    unsigned used=0,start=0;
    while(esp_timer_get_time()<end && used<sizeof(frame)-1){
        uint8_t c;
        int n=uart_read_bytes(port,&c,1,pdMS_TO_TICKS(20));
        if(n<0 || !clean())return false;
        if(!n)continue;
        if(!c)return false;
        frame[used++]=(char)c;
        if(c!='\n')continue;
        frame[used]=0;
        const char *line=frame+start;
        if(home && (!strcmp(line,"echo:busy: processing\r\n") || !strcmp(line,"busy: processing\r\n"))){
            used=start;continue;
        }
        if(ack_only(line)){
            if(!start || !idle() || !clean() || esp_timer_get_time()>=end)return false;
            frame[start]=0;
            if(op==P_LIMITS)return present_bounds(j,frame);
            if(op==P_TEST_HOME)
                return homed && z<=PRESENT_START_Z && z%PRESENT_STEP==0 &&
                    present_coordinates(frame,z,true);
            if(op==P_TEST_STOPS)
                return !strcmp(frame,"Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: TRIGGERED\r\n");
            if(op==P_SWITCHES)return !strcmp(frame,homed?
                "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: open\r\n":
                "Reporting endstop status\r\nx_max: open\r\ny_max: open\r\nz_min: open\r\n");
            return present_position(frame,z,homed);
        }
        start=used;
    }
    return false;
}

static bool present_temperature(JobView *j,int32_t *h){
    if(cancelled())return false;
    if(query(105,h)!=1){j->reason=WHY_LOST;return false;}
    if(!cold(h)){j->reason=WHY_COLD;return false;}
    publish((PrintView){.state=MON_TEMP,.temp=h[0],.target=h[1],.drive=h[2],.samples=++samples});
    return !cancelled();
}
static bool present_check(JobView *j,PresentRead op,unsigned z,bool homed){
    if(cancelled())return false;
    if(present_exchange(j,op,z,homed))return !cancelled();
    if(!cancelled())j->reason=op==P_LIMITS?WHY_LIMITS:op==P_HOME_XY?WHY_XY:WHY_POSITION;
    return false;
}
static void present_print(JobView *j,int32_t *h){
    static const char *const lifts[]={
        "G1 Z40 F300","G1 Z45 F300","G1 Z50 F300","G1 Z55 F300",
        "G1 Z60 F300","G1 Z65 F300","G1 Z70 F300","G1 Z75 F300",
        "G1 Z80 F300","G1 Z85 F300","G1 Z90 F300"};
    _Static_assert(sizeof(lifts)/sizeof(*lifts)==(PRESENT_END_Z-PRESENT_START_Z)/PRESENT_STEP,
                   "Fixed 5 mm moves from Z35 to Z90");
    if(!cold(h)){j->reason=WHY_COLD;return;}
    if(!present_check(j,P_LIMITS,0,false) ||
       !present_check(j,P_POSITION,PRESENT_START_Z,false) ||
       !present_check(j,P_SWITCHES,0,false))return;
    if(cancelled() || !tool_line(j,"G21") || cancelled() || !tool_line(j,"G90"))return;
    j->phase=JOB_RUNNING;j->done=PRESENT_START_Z;job_progress(*j);
    for(unsigned i=0;i<sizeof(lifts)/sizeof(*lifts);i++){
        if(!present_temperature(j,h))return;
        // Drain every accepted segment, including one already in flight at Stop.
        if(!send_line(lifts[i]) || !send_line("M400")){j->reason=WHY_RESPONSE;return;}
        unsigned z=PRESENT_START_Z+(i+1)*PRESENT_STEP;
        if(!present_check(j,P_POSITION,z,false))return;
        j->done=z;job_progress(*j);
    }
    if(!present_check(j,P_SWITCHES,0,false) || !present_temperature(j,h))return;
    j->phase=JOB_HOMING;job_progress(*j);
    // Never substitute full G28. Require the XY home report to retain Z90.
    if(!present_check(j,P_HOME_XY,PRESENT_END_Z,true))return;
    if(!send_line("M400")){j->reason=WHY_RESPONSE;return;}
    if(!present_check(j,P_POSITION,PRESENT_END_Z,true) ||
       !present_check(j,P_SWITCHES,0,true))return;
    present_temperature(j,h);
}
