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
static int heat,mode,lines,raised,restored,cut,closed,paused,duplicate,started,heated;
static int64_t esp_timer_get_time(void){return time_us;}
static void wait_ms(unsigned ms){time_us+=ms*1000;}
static JobView job_snapshot(void){return v;}
static bool job_progress(JobView j){
    if(v.phase==JOB_STOPPING)return true;
    v=j;
    if(v.phase==JOB_PAUSED){paused++;if(mode!=6)v.phase=JOB_RESUMING;}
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
    if(!strcmp(s,"M104 S210")){assert(!heat && started);heat=210;heated++;}
    if(!strcmp(s,"M104 S0")){heat=0;if(mode==5)return false;}
    if(!strcmp(s,"G28")){assert(!heat);started++;}
    if(!strcmp(s,"G1 Z2 F300")&&v.phase==JOB_PAUSING)raised++;
    if(!strcmp(s,"G1 Z-2 F300"))restored++;
    if(!strncmp(s,"G1 ",3)&&strchr(s,'E'))assert(heat==210);
    lines++;time_us+=34000;
    if((mode==1||mode==6)&&lines==300)v.phase=JOB_PAUSING;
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
        if(mode==9 && heat)v.phase=JOB_STOPPING;
    }
    if(code==27 && mode==10)return 0;
    return 1;
}
#include "../src/stream.h"
int main(void){
    assert(ack_only("ok P15 B31\r\n")&&ack_only("ok\n"));
    assert(!ack_only("ok P5\n")&&!ack_only("ok\nError\n")&&!ack_only("Error\n"));
    for(mode=0;mode<=10;mode++){
        lines=raised=restored=cut=closed=paused=started=heated=0;time_us=0;
        v=(JobView){.source=SOURCE_LOCAL,.phase=JOB_STARTING,.estimate=4308,.seq=8};
        run_local(v,"123");
        fprintf(stderr,"case %d phase %u reason %u done %u of %u markers %u pct %u pause %d off %d\n",
          mode,v.phase,v.reason,v.done,v.total,v.markers,v.percent,paused,heat==0);
        assert(closed==1 && heat==0 && heated<=1 && started<=1);
        if(mode<=1){
            assert(v.phase==JOB_DONE&&v.markers==172&&v.percent==100&&v.done==v.total);
            assert(paused==mode&&raised==mode&&restored==mode);
        }else if(mode==2||mode==9)assert(v.phase==JOB_CANCELLED&&v.percent<100);
        else assert(v.phase==JOB_ERROR);
        if(mode==5)assert(cut&&v.reason==WHY_CUT);
        if(mode==6)assert(!restored&&v.reason==WHY_TIMEOUT);
        if(mode==10)assert(lines==0);
    }
    puts("PASS full stream, pause/lift/restore, cancel, no ack, SD error, heater-off failure, pause timeout, overtemp, failed heating, cancel while heating and occupied controller");
}
