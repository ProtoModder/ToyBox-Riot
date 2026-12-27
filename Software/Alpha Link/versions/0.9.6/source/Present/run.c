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
static void save_home(HomeTrace *t){assert(0);} // No full-axis home allowed.
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
enum Fault {
    Good,Legacy,LimitsOff,ShortLimit,NoLimits,Malformed,HotEntry,WrongPosition,
    BadSwitch,LostAck,LostDrain,HighTemp,Stopped,StopAt90,BadZ,NoPosition,WrongXY,
    LostXY,WrongSwitch,WrongFinal,HotBeforeXY,Busy,LostTemp,End
};
static enum Fault fault;
#ifdef REPLAY_LIMITS
static const char *first_reply, *second_reply;
#endif
static int z,moves,xy,drains,checked,limits,after,stopAt;
static bool absolute;
#define OK "ok P15 B31\r\n"
#define OPEN "Reporting endstop status\r\nx_max: open\r\ny_max: open\r\nz_min: open\r\n" OK
#define HOME "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: open\r\n" OK
#define POS90 "X:80.00 Y:80.00 Z:90.00 E:0.00 Count X:7529 Y:7529 Z:36000\r\n"
#define MINIMUM "Min: X0.00 Y0.00 Z0.00 Max: X80.00 Y80.00 Z"
#define FULL MINIMUM "90.00\r\n" OK
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[96];static char response[256];
    assert(lease && idle() && len<sizeof(line));
    memcpy(line,buf,len);line[len]=0;rx=OK;
    us+=10000;
    if(!strcmp(line,"M211\n")){
        assert(!limits && !moves && drains==1);limits++;
        rx="echo:Soft endstops: On  " FULL;
#ifdef REPLAY_LIMITS
        if(first_reply)rx=first_reply;
#endif
        if(fault==Legacy)rx="echo:  M211 S1 ; ON\r\necho:  " FULL;
        if(fault==LimitsOff)rx="echo:Soft endstops: Off  " FULL;
        if(fault==ShortLimit)rx="echo:Soft endstops: On  " MINIMUM "80.00\r\n" OK;
        if(fault==NoLimits)rx="echo:Unknown command: M211\r\n" OK;
        if(fault==Malformed)rx="echo:Soft endstops: On  " MINIMUM "90.00\r\nError: stopped\r\n" OK;
    }else if(!strcmp(line,"M114\n")){
        assert(limits==1 && drains==1+moves+xy);
        checked=z;
        sprintf(response,"X:35.27 Y:29.47 Z:%d.00 E:0.00 Count X:3320 Y:2773 Z:%d\r\n" OK,
          z,z*400+(fault==WrongPosition?4:(fault==BadZ && z==90)?1:0));
        rx=response;
        if(xy && fault!=WrongFinal)rx=POS90 OK;
    }else if(!strcmp(line,"M119\n")){
        assert(checked==z);rx=xy?HOME:OPEN;
        if(fault==BadSwitch || (fault==WrongSwitch && xy))rx=xy?OPEN:HOME;
        if(z==90 && !xy){
            after++;
            if(fault==StopAt90)assert(job_command(JOB_CANCEL,current.seq,NULL));
        }
    }else if(!strcmp(line,"G21\n")){assert(checked==35);}
    else if(!strcmp(line,"G90\n")){assert(checked==35);absolute=true;}
    else if(!strncmp(line,"G1 Z",4)){
        char wanted[32];sprintf(wanted,"G1 Z%d F300\n",z+5);
        assert(absolute && checked==z && z<90 && !xy && !strcmp(wanted,line));
        assert(current.phase==JOB_RUNNING);
        moves++;z+=5;
        if(fault==Stopped && moves==stopAt)assert(job_command(JOB_CANCEL,current.seq,NULL));
        if(fault==LostAck && moves==4)rx="";
    }else if(!strcmp(line,"M400\n")){
        drains++;if(fault==LostDrain && moves==3)rx="";
    }else if(!strcmp(line,"G28 X Y\n")){
        assert(after==1 && checked==90 && z==90 && moves==11 && !xy);
        assert(current.phase==JOB_HOMING);
        xy++;rx="echo:busy: processing\r\n" POS90 OK;
        if(fault==WrongXY)rx="X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\n" OK;
        if(fault==NoPosition)rx=OK;
        if(fault==LostXY)rx="";
    }else assert(0);
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    wait_ms(ms);return 0;
}
static int query(unsigned code,int32_t *h){
    us+=50000;
    if(code==27)return fault!=Busy;
    if(code==115)return 1;
    assert(code==105);
    h[0]=3500;h[1]=h[2]=0;
    if(fault==HotEntry || (fault==HighTemp && moves>=4))h[0]=4500;
    if(fault==HotBeforeXY && after)h[1]=20500;
    return !(fault==LostTemp && moves>=3);
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"

static void finish(unsigned source,unsigned phase,int off){
    current=(JobView){.seq=++counter,.source=source,.phase=JOB_RUNNING};
    JobView v=current;
    v.referenced=source==SOURCE_LOCAL;v.phase=phase;v.markers=172;v.shutdown.attempted=off;v.shutdown.off.sample=99;
    job_finish(v);
    assert(!job_command(JOB_PRESENT,current.seq,NULL));
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(current.phase==JOB_IDLE && current.source==SOURCE_NONE && current.referenced==current.can_present);
}
static bool request(void){return job_command(JOB_PRESENT,current.seq,NULL);}
static void simulate(enum Fault f){
    us=5000000;rx="";fault=f;absolute=false;
    z=35;moves=xy=drains=checked=limits=after=0;
    finish(SOURCE_LOCAL,JOB_DONE,1);
    assert(current.can_present && request() && lease);
    assert(!request() && !job_command(JOB_FEED,current.seq,NULL));
    char id[17];JobView j;
    assert(job_request(&j,id) && !id[0] && j.source==SOURCE_PRESENT && !j.reason);
    run_tool(j);
    assert(!lease && current.can_present==(f==Good || f==Legacy) && !request() && !lease);
    if(f==Good || f==Legacy){
        assert(current.phase==JOB_DONE && !current.reason && moves==11 && z==90 && xy==1 && drains==13);return;
    }
    if(f==Stopped || f==StopAt90){
        assert(current.phase==JOB_CANCELLED && !xy && moves==(f==Stopped?stopAt:11));return;
    }
    assert(current.phase==JOB_ERROR && current.reason);
    if(f>=LimitsOff && f<=Malformed)assert(current.reason==WHY_LIMITS);
    if(f<=BadSwitch || f==Busy)assert(!moves && !xy);
    if(f==HighTemp || f==LostAck)assert(moves==4);
    if(f==LostDrain || f==LostTemp)assert(moves==3);
    if(f>=NoPosition && f<=WrongFinal)assert(xy==1);
    else assert(!xy);
}
int main(void){
    assert(!request());
    finish(SOURCE_LOCAL,JOB_DONE,0);assert(!request());
    finish(SOURCE_SCAN,JOB_DONE,1);assert(!request());
    finish(SOURCE_LOCAL,JOB_CANCELLED,1);assert(!request());
    finish(SOURCE_LOCAL,JOB_ERROR,1);assert(!request());
    finish(SOURCE_LOCAL,JOB_DONE,1);job_check_present(false);assert(!request());
    finish(SOURCE_LOCAL,JOB_DONE,1);us+=PRESENT_WINDOW_US;assert(!request());
    finish(SOURCE_LOCAL,JOB_DONE,1);assert(!job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_RELEASE,current.seq,NULL) && !current.can_present);
    current.phase=JOB_DONE;release_store();
    assert(job_command(JOB_CLEAR,current.seq,NULL) && !request());
    finish(SOURCE_LOCAL,JOB_DONE,1);assert(!job_command(JOB_PRESENT,current.seq-1,NULL));
    lease=true;assert(!request());lease=false;
    for(int f=0;f<End;f++){
        if(f==Stopped){for(stopAt=1;stopAt<=11;stopAt++)simulate(f);}
        else simulate(f);
    }
    puts("PASS 33 presentation scenarios, all 11 stop points, M211 limits, positions, homing, job gates and expiry");
    return 0;
}
