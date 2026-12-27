// MSVC simulation of the real job owner, response parser and Present Print.
// Dummy RTOS headers only, with all device I/O implemented in memory.
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "job.h"
#include "native_job.h"
#include "monitor.h"
static int64_t us;
static int64_t esp_timer_get_time(void){return us;}
static bool lease;
bool take_store(void){if(lease)return false;lease=true;return true;}
void release_store(void){assert(lease);lease=false;}
bool card_is_plan(const char *id){return true;}
bool card_scan(const char *id,JobView *v){assert(0);return false;}
bool plan_open(const char *id){assert(0);return false;}
bool plan_close(void){assert(0);return false;}
int plan_line(char *line,unsigned cap){assert(0);return 0;}
typedef int portMUX_TYPE;
typedef void *TaskHandle_t;
typedef void httpd_req_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
#define pdMS_TO_TICKS(n) (n)
#define vTaskDelay(n) ((void)0)
#define xTaskNotifyGive(a) ((void)0)
#define ulTaskNotifyTake(a,b) ((void)0)
#define pdPASS 1
#define xTaskCreate(...) 1
static MacroBank selected;
bool macro_matches(uint32_t revision,uint32_t crc){
    return selected.crc==crc && selected.revision==revision;
}
#include "../src/job.c"


static int event_fault,port;
static const char *rx;
static uint32_t samples;
static void wait_ms(int n){us+=n*1000;}
static void publish(PrintView v){assert(v.temp>=500 && v.temp<4500 && !v.target && !v.drive);}
static char wire[128];
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
// A simulated controller exercises the real, manually confirmed job path.
// Unknown commands (including plain G28, extrusion or heating) fail the run.
static void save_home(HomeTrace *h){assert(0);}
#define OK "ok P15 B31\r\n"
enum Fault { Good, Limit90, TooHigh, Outside90, Drift, Extra, BadCount, ChangedE,
             SwitchZ, SwitchX, MovingXY, LostZ, LostSteps, EAfterHome, LateZ, Count };
static enum Fault fault;
static char reply[256];
static unsigned steps,start,moves,homes,reads,sw,drains;
static bool drained,absolute,metric;
static void report(bool home){
    unsigned s=steps, x=homes || (start&1)?8000:1234, y=homes || (start&2)?8000:6800;
    if(fault==Drift && reads>=2)s+=400;
    if(fault==MovingXY && moves)x=4000;
    if((fault==LostZ && home) || (fault==LateZ && homes && !home))s-=400;
    if(fault==BadCount)x=8001;
    unsigned z=(s+2)/4;
    if(fault==LostSteps && home)s--;
    const char *e=(fault==ChangedE && reads>=2) || (fault==EAfterHome && homes)?"0.00":"-0.80";
    snprintf(reply,sizeof reply,"X:%u.%02u Y:%u.%02u Z:%u.%02u E:%s Count X:%u Y:%u Z:%u%s\r\n" OK,
        x/100,x%100,y/100,y%100,z/100,z%100,e,(x*7529+4000)/8000,(y*7529+4000)/8000,s,
        fault==Extra?" extra":"");
    rx=reply;
}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[64];
    assert(lease && current.source==SOURCE_PRESENT && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;us+=10000;
    if(!strcmp(line,"M400\n")){drained=true;drains++;}
    else if(!strcmp(line,"M211\n")){
        assert(drained && drains==1);
        rx=fault==Limit90 || fault==Outside90?
            "echo:Soft endstops: On Min: X0 Y0 Z0 Max: X80 Y80 Z90\r\n" OK:wire;
    }else if(!strcmp(line,"M114\n")){
        assert(drained);reads++;report(false);
    }else if(!strcmp(line,"M119\n")){
        assert(drained && reads);sw++;
        snprintf(reply,sizeof reply,"Reporting endstop status\r\nx_max: %s\r\ny_max: %s\r\nz_min: %s\r\n" OK,
            ((homes || (start&1))!=(fault==SwitchX))?"TRIGGERED":"open",
            homes || (start&2)?"TRIGGERED":"open",((steps==0)!=(fault==SwitchZ))?"TRIGGERED":"open");
        rx=reply;
    }else if(!strcmp(line,"G21\n"))metric=true;
    else if(!strcmp(line,"G90\n"))absolute=true;
    else if(!strncmp(line,"G1 Z",4)){
        char want[32];unsigned next=(steps/2000+1)*5;
        snprintf(want,sizeof want,"G1 Z%u F300\n",next);
        assert(!strcmp(line,want) && next<=90 && next*400>steps && next*400-steps<=2000);
        assert(drained && absolute && metric && !homes && sw && reads==moves+2);
        assert(start<36000 && current.phase==JOB_RUNNING);
        steps=next*400;moves++;drained=false;
    }else if(!strcmp(line,"G28 X Y\n")){
        assert(drained && absolute && metric && !homes && sw==2 && reads==moves+2);
        assert(steps==(start<36000?36000:start) && current.phase==JOB_HOMING);
        homes++;drained=false;report(true);
    }else assert(0);
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    assert(code==27 || code==115 || code==105);
    h[0]=2300;h[1]=h[2]=0;return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"

static void run_at(unsigned z,enum Fault f){
    us=5000000;fault=f;start=steps=z;rx="";
    moves=homes=reads=sw=drains=0;drained=absolute=metric=false;
    // No dependency on a particular SD slot, starting height, or endpoint.
    current=(JobView){.seq=++counter,.phase=JOB_RUNNING,.source=SOURCE_MACRO};
    JobView j=current;j.phase=JOB_DONE;j.referenced=true;job_finish(j);
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_PRESENT,current.seq,NULL) && lease);
    char id[17];assert(job_request(&j,id));run_tool(j);
    assert(!lease && !job_command(JOB_PRESENT,current.seq,NULL));
    if(f==Good || f==Limit90){
        assert(current.phase==JOB_DONE && current.can_present && !current.reason);
        assert(homes==1 && steps==(z<36000?36000:z) && sw==3);
        assert(moves==(z<36000?18-z/2000:0) && drained && drains==moves+2 && reads==moves+3);
        assert(job_command(JOB_CLEAR,current.seq,NULL) && current.can_present);
        us+=HOME_PRESENT_US;job_check_present(true);
        assert(!job_command(JOB_PRESENT,current.seq,NULL));
    }else{
        assert(current.phase==JOB_ERROR && !current.can_present && current.reason);
        if(f==MovingXY)assert(moves==1 && !homes);
        else if(f>=LostZ)assert(homes==1 && !moves);
        else assert(!homes && !moves);
    }
}
int main(void){
    FILE *f=fopen("M211.reply","rb");assert(f);
    assert(fread(wire,1,sizeof wire,f)==87);fclose(f);
    current=(JobView){.source=SOURCE_MACRO,.phase=JOB_RUNNING};
    JobView v=current;v.phase=JOB_DONE;v.done=5;v.step.op=MC_HOME;job_finish(v);
    assert(!current.can_present && job_command(JOB_CLEAR,current.seq,NULL));
    assert(!job_command(JOB_PRESENT,current.seq,NULL));
    for(unsigned z=0;z<=39200;z++)run_at(z,Good);
    run_at(36000,Limit90);run_at(35996,Limit90);
    run_at(39201,TooHigh);run_at(36001,Outside90);
    for(int i=Drift;i<Count;i++)run_at(i>=LostZ?37536:7217,(enum Fault)i);
    puts("PASS 39201 start counts Z0..Z98, 3201 at/above Z90 with zero Z moves, XY only, boundaries, drift, faults and expiry");
    return 0;
}
