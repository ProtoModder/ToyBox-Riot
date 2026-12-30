#pragma once
#include "plan_layers.h"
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
            // A G92 E0 report is readback only. Presentation can leave Z at 90.
            unsigned limit=i==2?90:80;
            if(whole>limit || (whole==limit&&(p[1]!='0'||p[2]!='0')))return false;
            p+=3;
        }else if(whole>INT32_MAX)return false;
    }
    return !strcmp(p,"\r\n");
}
// G28 homes XYZ. E is the *previous* absolute extruder coordinate, not
// an axis homed by G28. Check its syntax and fixed-point representability,
// independent of the last sliced part. The plan sends G92 E0 before feeding.
static bool home_report(const char *p){
    static const char prefix[]="X:80.00 Y:80.00 Z:0.00 E:";
    if(strncmp(p,prefix,sizeof(prefix)-1))return false;
    p+=sizeof(prefix)-1;
    if(*p=='-')p++;
    uint32_t whole;
    if((*p=='0' && p[1]!='.') || !take_decimal(&p,&whole) ||
       whole>INT32_MAX/100-1 || *p++!='.')return false;
    if(p[0]<'0'||p[0]>'9'||p[1]<'0'||p[1]>'9')return false;
    return !strcmp(p+2," Count X:7529 Y:7529 Z:0\r\n");
}
// Only the UART owner touches this scratch buffer. Freeze the decision
// before returning, without draining, retrying or relaxing the parser.
static HomeTrace home_work;
static bool line_result(bool home,bool ok,const char *reason){
    if(home){
        home_work.result=reason;
        home_work.elapsed_ms=(uint32_t)(esp_timer_get_time()/1000)-home_work.start_ms;
        save_home(&home_work);
    }
    return ok;
}
static bool send_line_mode(const char *line,bool manual){
    char tx[88],rx[160];unsigned len=strlen(line),n=0;
    bool home=!strcmp(line,"G28"),reset=!strcmp(line,"G92 E0"),reported=false;
    if(home){
        memset(&home_work,0,sizeof(home_work));
        home_work.job_seq=job_snapshot().seq;
        home_work.start_ms=(uint32_t)(esp_timer_get_time()/1000);
        home_work.written=-1;
        event_fault=-1;
    }
    if(!len||len>=sizeof(tx)-1)return false;
    if(!idle())return line_result(home,false,"before_not_idle");
    if(!clean())return line_result(home,false,"before_uart_event");
    memcpy(tx,line,len);tx[len++]='\n';
    int written=uart_write_bytes(port,tx,len);
    if(home)home_work.written=written;
    if(written!=(int)len)return line_result(home,false,"short_write");
    int64_t end=esp_timer_get_time()+(manual?1400000:home?20000000:!strcmp(line,"M400")?15000000:6000000);
    while(esp_timer_get_time()<end){
        uint8_t c;
        int got=uart_read_bytes(port,&c,1,pdMS_TO_TICKS(20));
        if(got<0)return line_result(home,false,"read_error");
        if(home && got){
            if(home_work.received<HOME_BYTES)home_work.raw[home_work.received]=c;
            home_work.received++;
            if(c=='\n'){
                if(home_work.lines<HOME_LINES)
                    home_work.line_ms[home_work.lines]=(uint32_t)(esp_timer_get_time()/1000)-home_work.start_ms;
                home_work.lines++;
            }
        }
        if(!clean())return line_result(home,false,"rx_uart_event");
        if(!got)continue;
        if(!c)return line_result(home,false,"nul_byte");
        if(n>=sizeof(rx)-1)return line_result(home,false,"line_too_long");
        rx[n++]=(char)c;
        if(c!='\n')continue;
        rx[n]=0;
        if(ack_only(rx)){
            if(!home)return (!manual || !reset || reported) && idle();
            home_work.acknowledged=1;
            if(!reported)return line_result(true,false,"ack_without_position");
            if(!idle())return line_result(true,false,"after_ack_not_idle");
            return line_result(true,true,"accepted");
        }
        if(reset && !reported && reset_report(rx))reported=true;
        else if(home && home_report(rx)){
            if(reported)return line_result(true,false,"duplicate_position");
            reported=true;home_work.reported=1;
        }else if(!strcmp(rx,"echo:busy: processing\r\n")||!strcmp(rx,"busy: processing\r\n")){
            if(home)home_work.busy++;
        }else{
            if(!home)return false;
            const char *why=!strncmp(rx,"X:",2)?"position_mismatch":
                !strncmp(rx,"ok",2)?"invalid_ack":
                !strncmp(rx,"Error:",6)||!strncmp(rx,"!!",2)?"controller_error":"unexpected_line";
            return line_result(true,false,why);
        }
        n=0;
    }
    return line_result(home,false,"timeout");
}
static bool send_line(const char *line){return send_line_mode(line,false);}
static void best_effort_off(void){
    static const char off[]="\nM104 S0\n";
    uart_write_bytes(port,off,sizeof(off)-1);
    uart_wait_tx_done(port,pdMS_TO_TICKS(100));
}
#endif

// Residual heat is OK at rest. Verify target, output and sensor range on the controller.
static bool heater_off(const int32_t *h){return tools_idle(h[0],h[1],h[2]);}
typedef struct {
    int64_t begin,stamp,paused;
    uint32_t eta_base,eta_at;
    unsigned print_target;
    bool heating,hot,filament,fan;
} Run;
static bool cancelled(void){return job_snapshot().phase==JOB_STOPPING;}
static void update_time(JobView *j,Run *a){
    j->wall=(uint32_t)((esp_timer_get_time()-a->begin)/1000000);
    j->elapsed=(unsigned)((esp_timer_get_time()-a->begin-a->paused)/1000000);
    unsigned dt=j->elapsed>=a->eta_at?j->elapsed-a->eta_at:0;
    j->left=a->eta_base>dt?a->eta_base-dt:1;
}
// Both operations share the sampled hotend limit, independent of their setpoints.
static bool check_heat(JobView *j,Run *a,int32_t *t,HeatCheck *out,int64_t deadline){
    int32_t h[3]={0};
    int64_t start=esp_timer_get_time();
    bool valid=query_until(105,h,deadline)==1;
    int64_t now=esp_timer_get_time();
    HeatCheck c={.at_ms=(uint32_t)(now/1000),.age_us=(uint32_t)(now-start)};
    if(!valid)c.checks=HEAT_MISSING;
    else{
        c.sample=++samples;c.temp=h[0];c.target=h[1];c.drive=h[2];
        if(now-start>=900000 || (deadline && now>=deadline))c.checks|=HEAT_STALE;
        if(h[0]<500)c.checks|=HEAT_LOW;
        if(h[0]>=HOTEND_TRIP_CENTI_C)c.checks|=HEAT_LIMIT;
        int32_t print_target=a->print_target?(int32_t)a->print_target*100:21000;
        if(h[1]!=(a->heating?(a->filament?TOOL_TARGET_CENTI:print_target):0))c.checks|=HEAT_TARGET;
        if(!a->heating&&h[2])c.checks|=HEAT_DRIVE;
        if(a->hot&&h[0]<19300)c.checks|=HEAT_DROP;
        if(!(c.checks&HEAT_STALE))
            publish((PrintView){.state=MON_TEMP,.temp=h[0],.target=h[1],.drive=h[2],.samples=c.sample});
        a->stamp=now;*t=h[0];
    }
    *out=c;
    if(!c.checks)return true;
    j->reason=(c.checks&(HEAT_MISSING|HEAT_STALE))?WHY_LOST:WHY_HOT;
    return false;
}
static bool read_heat(JobView *j,Run *a,int32_t *t){
    HeatCheck c;
    if(check_heat(j,a,t,&c,0))return true;
    j->shutdown.prior=c;
    return false;
}
// A zero setpoint may precede the reported drive change (observed at 58 ms).
// Only an early, drive-only mismatch may enter this path. No repeated off
// command, no new movement, no retry after any invalid or late sample.
enum { OFF_EARLY_US=150000, OFF_WINDOW_US=750000, OFF_READ_US=200000 };
static bool off_recheck(JobView *j,Run *a,int64_t end,unsigned delay_ms){
    Shutdown *d=&j->shutdown;
    if(!d->rechecks)d->initial=d->off;
    else d->intermediate=d->off;
    d->rechecks++;
    wait_ms(delay_ms);
    int64_t limit=esp_timer_get_time()+OFF_READ_US;
    int32_t t;
    return check_heat(j,a,&t,&d->off,limit<end?limit:end);
}
// Shared by operator cancel, normal plan end and fault cleanup.
static bool shutdown_heat(JobView *j,Run *a){
    Shutdown *d=&j->shutdown;
    a->hot=false;a->heating=false;
    d->attempted=1;
    d->request_ms=(uint32_t)(esp_timer_get_time()/1000);
    if(send_line("M104 S0")){
        int64_t ack=esp_timer_get_time();
        d->ack_ms=(uint32_t)(ack/1000);
        uint32_t prior_reason=j->reason;
        int32_t t;
        if(check_heat(j,a,&t,&d->off,0))return true;
        if(!prior_reason && !j->first_fault && d->off.checks==HEAT_DRIVE &&
           esp_timer_get_time()-ack<OFF_EARLY_US){
            int64_t end=ack+OFF_WINDOW_US;
            if(off_recheck(j,a,end,150) && off_recheck(j,a,end,100)){
                j->reason=WHY_OK;
                return true;
            }
        }
    }else{
        d->off.checks=OFF_NO_ACK;
        j->reason=WHY_RESPONSE;
    }
    if(!j->first_fault)j->first_fault=j->reason;
    best_effort_off();
    j->reason=WHY_CUT;
    return false;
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
        // A warm restart can already be in the print band. Still require four stable samples.
        if(dt>180000000 || (dt>20000000 && t<20800 && t<start+400)){j->reason=WHY_TIMEOUT;return false;}
        update_time(j,a);job_progress(*j);
        stable=(t>=20800&&t<=21500)?stable+1:0;
        if(stable>=4){
            a->hot=true;j->tuning=true;j->phase=JOB_RUNNING;job_progress(*j);return true;
        }
        wait_ms(440);
    }
    return false;
}
static bool pause_command(JobView *j,const char *line){
    if(cancelled())return false;
    if(send_line(line))return true;
    j->reason=WHY_RESPONSE;
    return false;
}
static bool pause_position(JobView *j,Run *a,bool restore);
static bool confirm_finish(JobView *j);
static bool pause_feed(JobView *j,Run *a){
    // Do not park across unverified XY travel. Lift at most 2 mm, restore
    // absolute modes and wait for a stable temperature before resuming.
    if(!pause_command(j,"M400")||cancelled())return false;
    if(j->dynamic){
        if(!pause_position(j,a,false))return false;
    }else if(!pause_command(j,"G91")||!pause_command(j,"G1 Z2 F300")||!pause_command(j,"G90")||
       !pause_command(j,"M82")||!pause_command(j,"M400"))return false;
    int64_t pause=esp_timer_get_time(),previous=a->paused;
    j->pause_left=60;update_time(j,a);j->phase=JOB_PAUSED;job_progress(*j);
    while(!cancelled()){
        int32_t t;
        if(!read_heat(j,a,&t))return false;
        // Keep total duration ticking without charging the pause to print time.
        int64_t held=esp_timer_get_time()-pause;
        a->paused=previous+held;
        uint32_t wall=j->wall;
        update_time(j,a);
        if(held>=60000000){j->reason=WHY_TIMEOUT;return false;}
        j->pause_left=60-(unsigned)(held/1000000);
        if(j->wall!=wall && !job_progress(*j))return false;
        if(job_snapshot().phase==JOB_RESUMING && t>=20500 && t<=21500){
            if(j->dynamic){
                if(!pause_position(j,a,true))return false;
            }else if(!pause_command(j,"G91")||!pause_command(j,"G1 Z-2 F300")||!pause_command(j,"G90")||
               !pause_command(j,"M82")||!pause_command(j,"M400"))return false;
            a->paused=previous+esp_timer_get_time()-pause;
            update_time(j,a);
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
    s+=2;if(!take_decimal(&s,&r)||r>(j->dynamic?180u:71u)||*s)return false;
    update_time(j,a);
    j->percent=p<100?p:99;
    a->eta_base=r?r*60:60;
    if(!p)a->eta_base=j->estimate;
    a->eta_at=j->elapsed;
    j->markers++;
    update_time(j,a);job_progress(*j);return true;
}
// Every G1 in the pinned plan specifies its own integer F. Scaling only
// the trailing XY feedrate leaves Z, prime, retract and E positions intact.
static bool slow_xy(char *line,unsigned speed){
    if(speed==100 || strncmp(line,"G1 ",3) || (!strchr(line,'X')&&!strchr(line,'Y')))return true;
    if(strchr(line,'Z') && !plan_planar())return true; // preserve combined Z-hop travel exactly
    if(speed<TUNE_SPEED_MIN || speed>100 || speed%5)return false;
    char *f=strstr(line," F");
    if(!f)return false;
    const char *p=f+2;
    uint32_t n;
    if(!take_decimal(&p,&n)||*p||!n||n>12000)return false;
    n=n*speed/100;
    if(!n)return false;
    char rev[6];unsigned k=0;
    do{rev[k++]=(char)('0'+n%10);n/=10;}while(n);
    f+=2;while(k)*f++=rev[--k];
    *f=0;
    return true;
}
static bool tune_line(JobView *j,Run *a,char *line){
    Tune t=job_snapshot().desired;
    if(!tune_valid_for(t,j->layer,j->layers))return false;
    if(t.nozzle!=a->print_target){
        // Only the UART owner may adjust a running, already hot job.
        // Require fresh readings on both sides of the acknowledged request.
        int32_t temp;
        if(!a->hot || !a->heating || !read_heat(j,a,&temp) || cancelled())return false;
        char command[]="M104 S210";
        command[7]=(char)('0'+t.nozzle/10%10);
        command[8]=(char)('0'+t.nozzle%10);
        if(!send_line(command)){j->reason=WHY_RESPONSE;return false;}
        a->print_target=t.nozzle;
        if(!read_heat(j,a,&temp))return false;
    }
    if(!slow_xy(line,t.speed))return false;
    if(memcmp(&j->applied,&t,sizeof(t))){
        j->applied=t;
        if(!job_progress(*j))return false;
    }
    return !cancelled();
}
extern int32_t alpha_shift_z(char line[84],int32_t centi);
// Only the stream owner sends G-code. Use an absolute Z-only move at
// 1 mm/s before the next XY segment, then offset every following Z.
// Never home, enter relative mode, reset E or edit the preflight record.
static bool stream_z(JobView *j,Run *a,char line[84],int32_t *base){
    if(j->tuning && a->hot && a->heating && (strchr(line,'X') || strchr(line,'Y'))){
        JobView state=job_snapshot();
        int target=state.z_want;
        if(state.seq==j->seq && state.phase==JOB_RUNNING && target!=j->z_applied){
            int32_t z=*base+target*1000;
            if(!*base || target<j->z_low || target>j->z_high || z<250 || z>8500000){
                j->reason=WHY_POSITION;return false;
            }
            char cmd[32];
            int n=snprintf(cmd,sizeof cmd,"G1 Z%u.%05u F60",(unsigned)z/100000,(unsigned)z%100000);
            if(n<=0 || n>=(int)sizeof cmd || cancelled())return false;
            if(!send_line(cmd)){j->reason=WHY_RESPONSE;return false;}
            j->z_applied=(int16_t)target;
            if(!job_progress(*j) || cancelled())return false;
        }
    }
    if(strchr(line,'Z')){
        int32_t v=alpha_shift_z(line,j->z_applied);
        if(v<=0){j->reason=WHY_POSITION;return false;}
        *base=v;
    }
    return true;
}
static bool run_lines(JobView *j,Run *a){
    int32_t base_z=0;bool finish=false;
    char line[84];int n;
#if defined(ESP_PLATFORM) || defined(ALPHA_NATIVE_JOURNAL)
    card_checkpoint(j,0);
#endif
    while((n=plan_line(line,sizeof(line)))>0){
        unsigned last=j->layer;
        if(j->dynamic)plan_position(&j->plan_line,&j->bytes,&j->layer);
        else{
            j->plan_line++;j->bytes+=(unsigned)strlen(line)+1;
            if(j->tuning && j->layer<PLAN_LAYERS && j->plan_line==layer_start[j->layer])j->layer++;
        }
        if(cancelled())return false;
        if(j->layer!=last && !job_progress(*j))return false;
#if defined(ESP_PLATFORM) || defined(ALPHA_NATIVE_JOURNAL)
        // Acknowledged lines through the prior layer. No position is inferred.
        if(last && j->layer>last)card_checkpoint(j,last);
#endif
        if(j->phase==JOB_RUNNING && j->tuning && job_snapshot().phase==JOB_PAUSING &&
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
        if(j->dynamic && !strncmp(line,"M106 S",6)){
            const char *p=line+6;
            unsigned speed=0,n=0;
            while(*p>='0' && *p<='9' && n<3){speed=speed*10+(*p++-'0');n++;}
            if(!n || *p || speed>255 || cancelled())return false;
            if(speed)a->fan=true;
            if(!send_line(line)){j->reason=WHY_RESPONSE;return false;}
            a->fan=speed!=0;
            j->done++;
            continue;
        }
        if(!strcmp(line,"G28")){j->motor_event=MOTOR_USED;j->phase=JOB_HOMING;job_progress(*j);}
        else if(!strncmp(line,"G1 ",3)){
            if(strchr(line,'E')&&!a->hot)return false;
            if(j->tuning && !tune_line(j,a,line))return false;
            if(j->dynamic){
                if(!finish){
                    if(!stream_z(j,a,line,&base_z))return false;
                }else if(j->z_applied>0){
                    // Shutdown lift is absolute and must clear the shifted part.
                    j->finish_z+=(j->z_applied+99)/100;
                    if(j->finish_z>90){j->reason=WHY_POSITION;return false;}
                    snprintf(line,sizeof line,"G1 Z%u F300",(unsigned)j->finish_z);
                }
            }
        }else if(!on&&!off&&strcmp(line,"G21")&&strcmp(line,"G90")&&strcmp(line,"M82")&&
            strcmp(line,"G92 E0")&&strcmp(line,"M400"))return false;
        if(cancelled())return false;
        if(on)a->heating=true;
        if(off){
            // Commit the transition under the same lock as Pause. If a
            // pause won the race, service it before turning heat off.
            while(!job_begin_shutdown(j->seq)){
                if(cancelled() || job_snapshot().phase!=JOB_PAUSING || !pause_feed(j,a))return false;
            }
            finish=true;j->tuning=false;job_progress(*j);
            if(!shutdown_heat(j,a))return false;
        }else if(!send_line(line)){
            j->reason=!strcmp(line,"G28")?WHY_HOME:WHY_RESPONSE;
            return false;
        }
        if(!strcmp(line,"G28"))j->referenced=true;
        if(j->dynamic)j->filament=plan_filament();
        j->done++;
        if((j->done%64)==0)wait_ms(10);
    }
    if(n<0){j->reason=WHY_FILE;return false;}
    if(j->dynamic)plan_position(&j->plan_line,&j->bytes,&j->layer);
    return j->markers==j->expected_markers && j->done==j->total && j->layer==j->layers &&
        j->bytes==j->file_size && !a->heating && !cancelled() && (!j->dynamic || confirm_finish(j));
}
static bool print_limits(JobView *j);
static void run_local(JobView j,const char *id){
    Run a={.begin=esp_timer_get_time(),.eta_base=j.estimate,.print_target=210};
    j.desired=j.applied=(Tune){100,210,0,0};
    if(!j.dynamic){
        j.total=101204;j.expected_markers=172;j.layers=PLAN_LAYERS;j.file_size=REVIEW_BYTES;
    }
    bool ok=false;
    int32_t h[3];
    if(cancelled()){j.phase=JOB_CANCELLED;job_close(j);return;}
    if(!plan_open(id))j.reason=WHY_FILE;
    else if(query(115,h)!=1 || query(27,h)!=1 || query(105,h)!=1 || !heater_off(h))j.reason=WHY_COLD;
    else if(!j.dynamic || print_limits(&j)){a.stamp=esp_timer_get_time();ok=run_lines(&j,&a);}
    bool stop=cancelled();
    // Retain the original failure even if a later heater-off check fails.
    if(!ok && !stop && !j.reason)j.reason=WHY_RESPONSE;
    if(!j.first_fault)j.first_fault=j.reason;
    if(a.heating)shutdown_heat(&j,&a);
    if(a.fan && !send_line("M106 S0") && !j.reason)j.reason=WHY_RESPONSE;
    if(stop && !j.reason && !send_line("M400"))j.reason=WHY_RESPONSE;
    if(!plan_close() && !j.reason)j.reason=WHY_FILE;
    if(j.dynamic && j.reason==WHY_FILE)card_forget_check();
    if(!j.first_fault)j.first_fault=j.reason;
    update_time(&j,&a);
    j.phase=j.reason?JOB_ERROR:stop?JOB_CANCELLED:JOB_DONE;
    job_close(j);
}
