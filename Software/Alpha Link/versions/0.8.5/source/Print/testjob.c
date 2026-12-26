// Offline harness. No device or serial I/O.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include "../src/job.h"
#include "../src/monitor.h"
#include "../src/native_job.h"
#define HOST_STREAM
static JobView v;
static FILE *file;
static uint32_t samples;
static int64_t time_us;
static int off_calls,off_reads;
static int heat,mode,lines,raised,restored,cut,closed,paused,duplicate,started,heated;
static int64_t esp_timer_get_time(void){return time_us;}
static void wait_ms(unsigned ms){
    time_us+=ms*1000;
    if(mode==37 && off_calls && ms==100)time_us+=500000; // scheduler stall
}
static JobView job_snapshot(void){return v;}
static bool job_progress(JobView j){
    if(v.phase==JOB_STOPPING)return true;
    v=j;
    if(v.phase==JOB_PAUSED){paused++;if(mode==17||mode==39)v.phase=JOB_STOPPING;else if(mode!=6)v.phase=JOB_RESUMING;}
    return true;
}
static void job_close(JobView j){if(j.phase==JOB_DONE){j.percent=100;j.left=0;}v=j;closed++;}
static void publish(PrintView p){assert(p.state==MON_TEMP && p.samples>0);}
static bool plan_open(const char *s){file=fopen("Alpha_OrcaCube_PLA.gcode","rb");return !!file;}
static bool plan_close(void){return !file||!fclose(file);}
static int plan_line(char *s,unsigned cap){
    if(!fgets(s,cap,file))return 0;
    char *end=strchr(s,'\n');assert(end);*end=0;
    if(mode==4 && lines==200)return -1;
    return 1;
}
static bool send_line(const char *s){
    if(off_calls && mode>=22 && mode!=31)assert(!strcmp(s,"M400"));
    if(v.phase==JOB_STOPPING)assert(!strcmp(s,"M104 S0")||!strcmp(s,"M400"));
    if(!strcmp(s,"M104 S210")){assert(!heat && started);heat=210;heated++;}
    if(!strcmp(s,"M104 S0")){heat=0;off_calls++;if(mode==5)return false;}
    if(!strcmp(s,"G28")){assert(!heat);started++;}
    if(!strcmp(s,"G1 Z2 F300")&&v.phase==JOB_PAUSING)raised++;
    if(!strcmp(s,"G1 Z-2 F300"))restored++;
    if(!strncmp(s,"G1 ",3)&&strchr(s,'E'))assert(heat==210);
    lines++;time_us+=34000;
    if(mode==18 && v.phase==JOB_RESUMING && !strcmp(s,"G91"))v.phase=JOB_STOPPING;
    if(mode==19 && v.phase==JOB_PAUSING && !strcmp(s,"G91"))v.phase=JOB_STOPPING;
    if((mode==1||mode==6||mode==39||(mode>=17&&mode<=19))&&lines==300)v.phase=JOB_PAUSING;
    if((mode>=11&&mode<=16)&&lines==4577)v.phase=JOB_STOPPING;
    if(mode>=22 && mode<=37 && mode!=31 && mode!=33 && lines==1260)v.phase=JOB_STOPPING;
    if(mode==33 && lines==300)return false;
    if(mode==2 && lines==300)v.phase=JOB_STOPPING;
    if(mode==3 && lines==300)return false;
    return true;
}
static void best_effort_off(void){cut++;}
static int query(unsigned code,int32_t *h){
    time_us+=60000;
    if(code==105){
        h[0]=heat?(mode==7?23000:mode==8?2000:21000):2000;
        h[1]=heat*100;h[2]=heat?31:0;
        if(mode==20 && heat)h[0]=22000;
        if(off_calls){
            off_reads++;
            h[0]=20984;
            if(mode>=22){
                if(off_reads==1){
                    // First sample of the 0.8.4 cancel. Later readings below are synthetic.
                    time_us-=2238;h[0]=21016;h[2]=86;
                    if(mode==30)time_us+=92238;
                    if(mode==32)h[0]=22000;
                    if(mode==34)h[1]=21000;
                }
                if(off_reads==2){
                    if(mode==23)h[2]=86;
                    if(mode==25)return 0;
                    if(mode==27)h[0]=22000;
                    if(mode==28)h[1]=21000;
                    if(mode==29)time_us+=140000;
                }
                if(off_reads==3){
                    if(mode==24)h[2]=1;
                    if(mode==26)return 0;
                    if(mode==35)h[1]=21000;
                    if(mode==36)h[0]=22000;
                }
            }
            if((mode==11&&cut==0)||mode==12||mode==20||mode==21)h[2]=31;
            if(mode==13)h[1]=21000;
            if(mode==14)return 0;
            if(mode==15)time_us+=840000;
        }
        if((mode==9||mode==38) && heat)v.phase=JOB_STOPPING;
    }
    if(code==27 && mode==10)return 0;
    return 1;
}
static int query_until(unsigned code,int32_t *out,int64_t deadline){
    return deadline && esp_timer_get_time()>=deadline ? 0 : query(code,out);
}
#include "../src/stream.h"
int main(void){
    assert(ack_only("ok P15 B31\r\n")&&ack_only("ok\n"));
    assert(!ack_only("ok P5\n")&&!ack_only("ok\nError\n")&&!ack_only("Error\n"));
    for(mode=0;mode<=39;mode++){
        off_calls=off_reads=0;
        lines=raised=restored=cut=closed=paused=started=heated=0;time_us=0;
        v=(JobView){.source=SOURCE_LOCAL,.phase=JOB_STARTING,.estimate=4308,.seq=8};
        run_local(v,"123");
        fprintf(stderr,"case %d phase %u reason %u done %u of %u markers %u pct %u pause %d off %d\n",
          mode,v.phase,v.reason,v.done,v.total,v.markers,v.percent,paused,heat==0);
        assert(closed==1 && heat==0 && heated<=1 && started<=1);
        if(mode>=22){
            Shutdown d=v.shutdown;
            assert(off_calls==1 && d.attempted);
            if(mode==22||mode==31||mode==38||mode==39){
                assert(v.phase==(mode==31?JOB_DONE:JOB_CANCELLED));
                assert(!cut && !v.reason && !v.first_fault && off_reads==3 && d.rechecks==2);
                assert(d.initial.temp==21016 && d.initial.drive==86 && d.initial.checks==HEAT_DRIVE);
                assert(d.initial.age_us==57762 && !d.intermediate.checks && !d.off.checks);
                assert(d.intermediate.sample==d.initial.sample+1 && d.off.sample==d.initial.sample+2);
                assert(d.intermediate.at_ms-d.initial.at_ms==210 && d.off.at_ms-d.intermediate.at_ms==160);
                if(mode==22)assert(v.plan_line==1268&&v.done==1260);
                if(mode==31)assert(v.done==v.total);
                if(mode==39)assert(paused==1&&!restored);
            }else{
                assert(v.phase==JOB_ERROR && v.reason==WHY_CUT && cut==1);
                if(mode==23||mode==24)assert(d.off.checks==HEAT_DRIVE&&d.off.drive>0);
                if(mode==25||mode==26||mode==37)assert(d.off.checks==HEAT_MISSING);
                if(mode==27||mode==36)assert(d.off.checks==HEAT_LIMIT);
                if(mode==28||mode==35)assert(d.off.checks==HEAT_TARGET);
                if(mode==29)assert(d.off.checks==HEAT_STALE);
                if(mode==30||mode==32||mode==33||mode==34)assert(off_reads==1&&!d.rechecks);
                if(mode==32)assert(d.off.checks==(HEAT_LIMIT|HEAT_DRIVE));
                if(mode==33)assert(v.first_fault==WHY_RESPONSE);
                if(mode==34)assert(d.off.checks==(HEAT_TARGET|HEAT_DRIVE));
                if(mode>=23 && mode<=29)assert(d.rechecks==((mode==24||mode==26)?2:1));
                if(mode==37)assert(off_reads==2 && d.rechecks==2);
            }
            continue;
        }
        if(mode<=1){
            assert(v.phase==JOB_DONE&&v.markers==172&&v.percent==100&&v.done==v.total);
            assert(paused==mode&&raised==mode&&restored==mode);
        }else if(mode==2||mode==9||(mode>=16&&mode<=19))assert(v.phase==JOB_CANCELLED&&v.percent<100);
        else assert(v.phase==JOB_ERROR);
        Shutdown d=v.shutdown;
        assert(off_calls==heated);
        if(heated)assert(d.attempted);
        if(mode==5)assert(cut&&v.reason==WHY_CUT&&d.off.checks==OFF_NO_ACK&&!d.ack_ms);
        if(mode>=11&&mode<=16){
            assert(v.plan_line==4591 && v.percent==5 && v.done==4577 && d.ack_ms==d.request_ms+34);
            if(mode!=14)assert(d.off.sample==samples&&d.off.temp==20984);
            if(mode!=16)assert(v.reason==WHY_CUT&&cut==1);
            else assert(!cut&&!d.off.checks&&!v.first_fault);
            if(mode==13)assert(d.off.checks==HEAT_TARGET&&v.first_fault==WHY_HOT);
            if(mode==14)assert(d.off.checks==HEAT_MISSING&&!d.off.sample&&v.first_fault==WHY_LOST);
            if(mode==15)assert(d.off.checks==HEAT_STALE&&d.off.age_us==900000&&v.first_fault==WHY_LOST);
        }
        if(mode==11||mode==12||mode==21){
            assert(d.off.checks==HEAT_DRIVE&&d.off.drive==31&&v.first_fault==WHY_HOT&&v.reason==WHY_CUT);
            // Simulate later idle polls without replacing the job evidence.
            int32_t later[3];
            for(int i=0;i<3;i++){
                wait_ms(1000);
                assert(query(105,later)==1);
                assert(later[2]==(mode==11?0:31));
                publish((PrintView){.state=MON_TEMP,.samples=++samples,.drive=later[2]});
                assert(v.shutdown.off.drive==31&&v.shutdown.off.sample<samples);
            }
        }
        if(mode>=17&&mode<=19)assert(!restored&&raised==(mode!=19));
        if(mode==20)assert(d.prior.checks==HEAT_LIMIT&&d.off.checks==HEAT_DRIVE&&v.first_fault==WHY_HOT&&v.reason==WHY_CUT);
        if(mode==6)assert(!restored&&v.reason==WHY_TIMEOUT);
        if(mode==10)assert(lines==0);
    }
    puts("PASS 40 stream cases including shutdown evidence, full stream, pause/lift/restore, cancel, no ack, SD error, heater-off failure, pause timeout, overtemp, failed heating, cancel while heating and occupied controller");
}
