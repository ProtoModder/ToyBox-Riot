#pragma once
// Only the UART owner executes presentation, from a fresh reference.
// Travel limits and the drained starting position are read on every run.
enum { PRESENT_END_Z=90, PRESENT_STEP=5 };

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

// Coordinates are reported to 0.01 mm. Use the drained Z counter to
// resolve fractional positions near a boundary (400 steps per mm).
enum { Z_STEPS_MM=400, HOME_XY_COUNT=7529, XY_MAX_100=8000 };
typedef struct {
    uint32_t x,y,z,sx,sy,sz;
    int32_t e;
} PresentPose;

static bool present_decimal(const char **p,uint32_t *v){
    uint32_t whole;
    if(!take_decimal(p,&whole) || whole>INT32_MAX/100-1 || **p!='.')return false;
    const char *q=*p+1;
    if(q[0]<'0' || q[0]>'9' || q[1]<'0' || q[1]>'9')return false;
    *v=whole*100u+10u*(q[0]-'0')+(q[1]-'0');
    *p=q+2;
    return true;
}
static bool present_xy(uint32_t coord,uint32_t steps){
    if(coord>XY_MAX_100 || steps>HOME_XY_COUNT)return false;
    if(coord==XY_MAX_100)return steps==HOME_XY_COUNT;
    // Allow one step for the combined coordinate and counter rounding.
    uint32_t a=coord*HOME_XY_COUNT,b=steps*XY_MAX_100;
    return (a>b?a-b:b-a)<=XY_MAX_100;
}
static bool present_coordinates(const char *p,uint8_t profile,PresentPose *v){
    if(profile!=LIMIT_STD90 && profile!=LIMIT_STD98 && profile!=LIMIT_ALPHA98)return false;
    unsigned max_z=profile==LIMIT_STD90?90u:98u;
    if(!present_word(&p,"X:") || !present_decimal(&p,&v->x) ||
       !present_word(&p," Y:") || !present_decimal(&p,&v->y) ||
       !present_word(&p," Z:") || !present_decimal(&p,&v->z) ||
       !present_word(&p," E:"))return false;
    bool negative=present_word(&p,"-");
    uint32_t e;
    if(!present_decimal(&p,&e) || !present_word(&p," Count X:") || !take_decimal(&p,&v->sx) ||
       !present_word(&p," Y:") || !take_decimal(&p,&v->sy) ||
       !present_word(&p," Z:") || !take_decimal(&p,&v->sz) || strcmp(p,"\r\n"))return false;
    v->e=negative?-(int32_t)e:(int32_t)e;
    if(!present_xy(v->x,v->sx) || !present_xy(v->y,v->sy) ||
       v->z>max_z*100 || v->sz>max_z*Z_STEPS_MM)return false;
    uint32_t rounded=v->z*(Z_STEPS_MM/100);
    return (rounded>v->sz?rounded-v->sz:v->sz-rounded)<=2;
}
static bool present_switches(const char *p,const PresentPose *v){
    return present_word(&p,"Reporting endstop status\r\nx_max: ") &&
        present_word(&p,v->sx==HOME_XY_COUNT?"TRIGGERED":"open") &&
        present_word(&p,"\r\ny_max: ") &&
        present_word(&p,v->sy==HOME_XY_COUNT?"TRIGGERED":"open") &&
        present_word(&p,"\r\nz_min: ") &&
        present_word(&p,v->sz==0?"TRIGGERED":"open") && !strcmp(p,"\r\n");
}
static bool present_matches(const PresentPose *a,const PresentPose *b){
    return a->x==b->x && a->y==b->y && a->z==b->z && a->e==b->e &&
        a->sx==b->sx && a->sy==b->sy && a->sz==b->sz;
}

typedef enum { P_LIMITS, P_START, P_POSITION, P_SWITCHES, P_HOME_XY } PresentRead;
static bool present_exchange(JobView *j,PresentRead op,PresentPose *expected){
    static const char *const commands[]={"M211\n","M114\n","M114\n","M119\n","G28 X Y\n"};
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
            if(op==P_SWITCHES)return present_switches(frame,expected);
            PresentPose actual;
            if(!present_coordinates(frame,j->limit_profile,&actual))return false;
            if(op==P_START){*expected=actual;return true;}
            return present_matches(&actual,expected);
        }
        start=used;
    }
    return false;
}

static bool present_temperature(JobView *j,int32_t *h){
    if(cancelled())return false;
    if(query(105,h)!=1){j->reason=WHY_LOST;return false;}
    if(!heater_off(h)){j->reason=WHY_COLD;return false;}
    publish((PrintView){.state=MON_TEMP,.temp=h[0],.target=h[1],.drive=h[2],.samples=++samples});
    return !cancelled();
}
static bool present_check(JobView *j,PresentRead op,PresentPose *pose){
    if(cancelled())return false;
    if(present_exchange(j,op,pose))return !cancelled();
    if(!cancelled())j->reason=op==P_LIMITS?WHY_LIMITS:op==P_HOME_XY?WHY_XY:WHY_POSITION;
    return false;
}
static void present_print(JobView *j,int32_t *h){
    static const char *const lifts[]={
        "G1 Z5 F300","G1 Z10 F300","G1 Z15 F300","G1 Z20 F300","G1 Z25 F300","G1 Z30 F300",
        "G1 Z35 F300","G1 Z40 F300","G1 Z45 F300","G1 Z50 F300","G1 Z55 F300","G1 Z60 F300",
        "G1 Z65 F300","G1 Z70 F300","G1 Z75 F300","G1 Z80 F300","G1 Z85 F300","G1 Z90 F300"};
    _Static_assert(PRESENT_STEP==5 && sizeof(lifts)/sizeof(*lifts)==PRESENT_END_Z/PRESENT_STEP,
                   "Only increasing absolute Z moves up to Z90");
    if(j->source!=SOURCE_PRESENT || !j->referenced){j->reason=WHY_POSITION;return;}
    j->referenced=false;
    if(!heater_off(h)){j->reason=WHY_COLD;return;}
    // run_tool has already drained the planner. Verify a stable pose on
    // both sides of the switch check and unit/absolute-mode selection.
    PresentPose pose={0};
    if(!present_check(j,P_LIMITS,&pose) || !present_check(j,P_START,&pose) ||
       !present_check(j,P_SWITCHES,&pose))return;
    if(cancelled() || !tool_line(j,"G21") || cancelled() || !tool_line(j,"G90") ||
       !present_check(j,P_POSITION,&pose))return;
    // Start on the next higher 5 mm boundary, never round down or issue
    // a Z command at/above Z90. Only the first segment can be shorter.
    unsigned first=pose.sz/(PRESENT_STEP*Z_STEPS_MM);
    for(unsigned i=first;i<sizeof(lifts)/sizeof(*lifts);i++){
        if(!present_temperature(j,h))return;
        if(i==first){j->phase=JOB_RUNNING;j->done=pose.z/100;job_progress(*j);}
        if(cancelled())return;
        // Drain every accepted segment, including one already in flight at Stop.
        j->motor_event=MOTOR_USED;
        if(!send_line(lifts[i]) || !send_line("M400")){j->reason=WHY_RESPONSE;return;}
        unsigned z=(i+1)*PRESENT_STEP;
        pose.z=z*100;pose.sz=z*Z_STEPS_MM;
        if(!present_check(j,P_POSITION,&pose))return;
        j->done=z;job_progress(*j);
    }
    if(pose.sz<PRESENT_END_Z*Z_STEPS_MM){j->reason=WHY_POSITION;return;}
    if(!present_check(j,P_SWITCHES,&pose) || !present_temperature(j,h))return;
    j->phase=JOB_HOMING;job_progress(*j);
    // The home report AND the drained readback must retain Z, its exact
    // step count and E. No full-home fallback on a missing or bad reply.
    pose.x=pose.y=XY_MAX_100;pose.sx=pose.sy=HOME_XY_COUNT;
    j->motor_event=MOTOR_USED;
    if(!present_check(j,P_HOME_XY,&pose))return;
    if(!send_line("M400")){j->reason=WHY_RESPONSE;return;}
    if(!present_check(j,P_POSITION,&pose) || !present_check(j,P_SWITCHES,&pose))return;
    if(present_temperature(j,h))j->referenced=true;
}
