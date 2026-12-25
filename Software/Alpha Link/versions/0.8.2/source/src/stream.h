#pragma once
// One outstanding command. File bytes originate in the verified block reader.
// Keep the planner in charge of motion and use M400 for synchronization.
#ifndef HOST_STREAM
// The HC32 reports XYZE and step counts before the G92 E0 acknowledgement.
// This job stays in the positive 80 mm workspace. The counters can lag the
// planned position, so validate the fields without inferring movement.
static bool reset_report(const char *p){
    static const char *const labels[]={"X:"," Y:"," Z:"," E:0.00 Count X:"," Y:"," Z:"};
    for(unsigned i=0;i<6;i++){
        size_t len=strlen(labels[i]);
        if(strncmp(p,labels[i],len))return false;
        p+=len;
        uint32_t whole;
        if(!take_decimal(&p,&whole))return false;
        if(i<3){
            if(*p!='.' || p[1]<'0'||p[1]>'9'||p[2]<'0'||p[2]>'9')return false;
            if(whole>80 || (whole==80&&(p[1]!='0'||p[2]!='0')))return false;
            p+=3;
        }else if(whole>INT32_MAX)return false;
    }
    return !strcmp(p,"\r\n");
}
static bool send_line(const char *line){
    char tx[88],rx[160];unsigned len=strlen(line),n=0;
    bool home=!strcmp(line,"G28"),reset=!strcmp(line,"G92 E0"),reported=false;
    if(!len||len>=sizeof(tx)-1||!idle()||!clean())return false;
    memcpy(tx,line,len);tx[len++]='\n';
    if(uart_write_bytes(port,tx,len)!=(int)len)return false;
    int64_t end=esp_timer_get_time()+(home?20000000:!strcmp(line,"M400")?15000000:6000000);
    while(esp_timer_get_time()<end){
        uint8_t c;
        int got=uart_read_bytes(port,&c,1,pdMS_TO_TICKS(20));
        if(got<0||!clean())return false;
        if(!got)continue;
        if(!c||n>=sizeof(rx)-1)return false;
        rx[n++]=(char)c;
        if(c!='\n')continue;
        rx[n]=0;
        if(ack_only(rx))return (!home||reported) && idle();
        // A report is never an acknowledgement. Keep the same deadline
        // and accept at most one report for the outstanding command.
        if(reset && !reported && reset_report(rx))reported=true;
        else if(home && !reported && !strcmp(rx,"X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\n"))reported=true;
        else if(strcmp(rx,"echo:busy: processing\r\n") && strcmp(rx,"busy: processing\r\n"))return false;
        n=0;
    }
    return false;
}
static void best_effort_off(void){
    static const char off[]="\nM104 S0\n";
    uart_write_bytes(port,off,sizeof(off)-1);
    uart_wait_tx_done(port,pdMS_TO_TICKS(100));
}
#endif

static bool cold(const int32_t *h){return h[0]>=500&&h[0]<4500&&!h[1]&&!h[2];}
typedef struct {
    int64_t begin,stamp,paused;
    uint32_t eta_base,eta_at;
    bool heating,hot;
} Run;
static bool cancelled(void){return job_snapshot().phase==JOB_STOPPING;}
static void update_time(JobView *j,Run *a){
    j->elapsed=(unsigned)((esp_timer_get_time()-a->begin-a->paused)/1000000);
    unsigned dt=j->elapsed>=a->eta_at?j->elapsed-a->eta_at:0;
    j->left=a->eta_base>dt?a->eta_base-dt:1;
}
// A sampled software limit, independent of the requested 210 C setpoint.
enum { HOTEND_TRIP_CENTI_C = 22000 };
static bool read_heat(JobView *j,Run *a,int32_t *t){
    int32_t h[3]={0};
    if(query(105,h)!=1){j->reason=WHY_LOST;return false;}
    publish((PrintView){.state=MON_TEMP,.temp=h[0],.target=h[1],.samples=++samples});
    a->stamp=esp_timer_get_time();*t=h[0];
    if(h[0]<500||h[0]>=HOTEND_TRIP_CENTI_C||h[1]!=(a->heating?21000:0)||
       (!a->heating&&h[2]) || (a->hot&&h[0]<19300)){
        j->reason=WHY_HOT;return false;
    }
    return true;
}
static bool raise_temp(JobView *j,Run *a){
    j->phase=JOB_HEATING;job_progress(*j);
    int64_t since=esp_timer_get_time();int32_t start=-1;
    int stable=0;
    while(!cancelled()){
        int32_t t;
        if(!read_heat(j,a,&t))return false;
        if(start<0)start=t;
        int64_t dt=esp_timer_get_time()-since;
        if(dt>180000000 || (dt>20000000&&t<start+400)){j->reason=WHY_TIMEOUT;return false;}
        update_time(j,a);job_progress(*j);
        stable=(t>=20800&&t<=21500)?stable+1:0;
        if(stable>=4){
            a->hot=true;j->phase=JOB_RUNNING;job_progress(*j);return true;
        }
        wait_ms(440);
    }
    return false;
}
static bool pause_feed(JobView *j,Run *a){
    // Do not park across unverified XY travel. Lift at most 2 mm, restore
    // absolute modes and wait for a stable temperature before resuming.
    if(!send_line("M400")||cancelled())return false;
    if(!send_line("G91")||!send_line("G1 Z2 F300")||!send_line("G90")||
       !send_line("M82")||!send_line("M400"))return false;
    int64_t pause=esp_timer_get_time();
    update_time(j,a);j->phase=JOB_PAUSED;job_progress(*j);
    while(!cancelled()){
        int32_t t;
        if(!read_heat(j,a,&t))return false;
        if(esp_timer_get_time()-pause>=60000000){j->reason=WHY_TIMEOUT;return false;}
        if(job_snapshot().phase==JOB_RESUMING && t>=20500 && t<=21500){
            if(!send_line("G91")||!send_line("G1 Z-2 F300")||!send_line("G90")||
               !send_line("M82")||!send_line("M400"))return false;
            a->paused+=esp_timer_get_time()-pause;
            j->phase=JOB_RUNNING;job_progress(*j);return !cancelled();
        }
        wait_ms(400);
    }
    return false;
}
static bool marker(JobView *j,Run *a,const char *s){
    uint32_t p,r;
    if(strncmp(s,"M73 P",5))return false;
    s+=5;if(!take_decimal(&s,&p)||p>100||p<j->percent||strncmp(s," R",2))return false;
    s+=2;if(!take_decimal(&s,&r)||r>71||*s)return false;
    update_time(j,a);
    j->percent=p<100?p:99;
    a->eta_base=r?r*60:60;
    if(!p)a->eta_base=j->estimate;
    a->eta_at=j->elapsed;
    j->markers++;
    update_time(j,a);job_progress(*j);return true;
}
static bool run_lines(JobView *j,Run *a){
    char line[84];int n;
    while((n=plan_line(line,sizeof(line)))>0){
        j->plan_line++;
        if(cancelled())return false;
        if(j->phase==JOB_RUNNING && job_snapshot().phase==JOB_PAUSING &&
           (!a->hot || !pause_feed(j,a)))return false;
        if(cancelled())return false;
        if(esp_timer_get_time()-a->begin>10800000000LL){j->reason=WHY_TIMEOUT;return false;}
        if(esp_timer_get_time()-a->stamp>750000){
            int32_t t;
            if(!read_heat(j,a,&t))return false;
            update_time(j,a);job_progress(*j);
        }
        if(line[0]==';')continue;
        if(!strncmp(line,"M73 ",4)){
            if(!marker(j,a,line))return false;
            continue;
        }
        if(!strcmp(line,"M109 S210")){
            // Handle the wait locally so the screen still accepts a cancel.
            if(!a->heating||!raise_temp(j,a))return false;
            continue;
        }
        bool on=!strcmp(line,"M104 S210"),off=!strcmp(line,"M104 S0");
        if(!strcmp(line,"G28")){j->phase=JOB_HOMING;job_progress(*j);}
        else if(!strncmp(line,"G1 ",3)){
            if(strchr(line,'E')&&!a->hot)return false;
        }else if(!on&&!off&&strcmp(line,"G21")&&strcmp(line,"G90")&&strcmp(line,"M82")&&
            strcmp(line,"G92 E0")&&strcmp(line,"M400"))return false;
        if(on)a->heating=true;
        if(cancelled()||!send_line(line)){if(!strcmp(line,"G28"))j->reason=WHY_HOME;return false;}
        if(off){
            a->hot=false;a->heating=false;
            // The acknowledgement alone does not confirm shutdown. The
            // heating flag is now clear, so handle a failed check here.
            int32_t t;
            if(!read_heat(j,a,&t)){
                j->first_fault=j->reason;
                best_effort_off();
                j->reason=WHY_CUT;
                return false;
            }
        }
        j->done++;
        if((j->done%64)==0)wait_ms(10);
    }
    return n==0 && j->markers==172 && !a->heating && !cancelled();
}
static void run_local(JobView j,const char *id){
    Run a={.begin=esp_timer_get_time(),.eta_base=j.estimate};
    j.total=101204;
    bool ok=false;
    int32_t h[3];
    if(cancelled()){j.phase=JOB_CANCELLED;job_close(j);return;}
    if(!plan_open(id))j.reason=WHY_FILE;
    else if(query(115,h)!=1 || query(27,h)!=1 || query(105,h)!=1 || !cold(h))j.reason=WHY_COLD;
    else{a.stamp=esp_timer_get_time();ok=run_lines(&j,&a);}
    bool stop=cancelled();
    // Retain the original failure even if a later heater-off check fails.
    if(!ok && !stop && !j.reason)j.reason=WHY_RESPONSE;
    if(!j.first_fault)j.first_fault=j.reason;
    if(a.heating){
        a.hot=false;a.heating=false;
        int32_t t;
        bool ack=send_line("M104 S0");
        if(!ack||!read_heat(&j,&a,&t)){
            if(!j.first_fault)j.first_fault=ack?j.reason:WHY_RESPONSE;
            best_effort_off();j.reason=WHY_CUT;
        }
    }
    if(stop && !j.reason && !send_line("M400"))j.reason=WHY_RESPONSE;
    if(!plan_close() && !j.reason)j.reason=WHY_FILE;
    if(!j.first_fault)j.first_fault=j.reason;
    update_time(&j,&a);
    j.phase=j.reason?JOB_ERROR:stop?JOB_CANCELLED:JOB_DONE;
    job_close(j);
}
