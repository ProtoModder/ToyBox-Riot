// MSVC simulation of the real job owner, response parser and Test Present.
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
static void save_home(HomeTrace *t){assert(current.source==SOURCE_PRESENT_TEST);}
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
static int z,checked,limits,xyz,xy,placed,absolute,reset,drained,stop_at;
enum Fault { Pass, LowerLimit, MalformedLimit, NoHome, StopHome, BadReset, BadZero,
             Switched, NoDrain, TooHot, HoldSwitch, CancelLift, CancelPlace,
             WrongPlace, ChangedLimit, WrongEnd, NoAckXY, LostPosition, HotEntry };
static enum Fault fault;
#ifdef REPLAY_LIMITS
static const char *first_reply, *second_reply;
#endif
#define OK "ok P15 B31\r\n"
#define BOUNDS "echo:Soft endstops: On  Min: X0.00 Y0.00 Z0.00 Max: X80.00 Y80.00 Z90.00\r\n" OK
#define SWITCHES "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: "
#define TRIGGERED SWITCHES "TRIGGERED\r\n" OK
#define LIFTED SWITCHES "open\r\n" OK
#define OPEN "Reporting endstop status\r\nx_max: open\r\ny_max: open\r\nz_min: open\r\n" OK
#define ZERO "X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\n" OK
static void stop(void){assert(job_command(JOB_CANCEL,current.seq,NULL));}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[96];static char response[256];
    assert(lease && idle() && len<sizeof(line));memcpy(line,buf,len);line[len]=0;
    us+=10000;rx=OK;
    if(!strcmp(line,"M211\n")){
        assert(drained && (limits==0 || (limits==1 && placed && z==35)));
        limits++;rx=BOUNDS;
#ifdef REPLAY_LIMITS
        if(limits==1 && first_reply)rx=first_reply;
        if(limits==2 && second_reply)rx=second_reply;
#endif
        if(fault==LowerLimit || (fault==ChangedLimit && limits==2))
            rx="echo:Soft endstops: On  Min: X0.00 Y0.00 Z0.00 Max: X80.00 Y80.00 Z80.00\r\n" OK;
        if(fault==MalformedLimit)rx="echo:Unknown command: M211\r\n" OK;
    }else if(!strcmp(line,"G28\n")){
        assert(!xyz && !placed && limits==1 && absolute && current.phase==JOB_HOMING);
        xyz++;z=0;drained=0;
        if(fault!=NoHome)rx="X:80.00 Y:80.00 Z:0.00 E:1.00 Count X:7529 Y:7529 Z:0\r\n" OK;
        if(fault==StopHome)stop();
    }else if(!strcmp(line,"G92 E0\n")){
        assert(drained && xyz==1 && !z && !reset);
        reset++;if(fault!=BadReset)rx=ZERO;
    }else if(!strcmp(line,"M114\n")){
        assert(drained && reset);checked=z;
        if(!placed || xy)
            sprintf(response,"X:80.00 Y:80.00 Z:%d.00 E:0.00 Count X:7529 Y:7529 Z:%d\r\n" OK,
                z,z*400+(fault==BadZero || (fault==WrongEnd && xy)));
        else
            sprintf(response,"X:35.27 Y:29.47 Z:%d.00 E:0.00 Count X:3320 Y:2773 Z:%d\r\n" OK,
                z,z*400+(fault==WrongPlace));
        rx=response;
        if(fault==LostPosition && z==20)rx="";
    }else if(!strcmp(line,"M119\n")){
        assert(z==checked);
        rx=z==0?TRIGGERED:placed&&!xy?OPEN:LIFTED;
        if(fault==Switched && !z)rx=OPEN;
        if(fault==HoldSwitch && z==5)rx=TRIGGERED;
    }else if(!strcmp(line,"G21\n") || !strcmp(line,"M82\n")){assert(limits);}
    else if(!strcmp(line,"G90\n")){assert(limits);absolute++;}
    else if(!strncmp(line,"G1 Z",4)){
        char expected[32];sprintf(expected,"G1 Z%d F300\n",z+5);
        assert(!strcmp(expected,line) && current.phase==JOB_RUNNING);
        assert(xyz==1 && !xy && drained && z==checked && z<90);
        if(z>=35)assert(placed && limits==2);
        z+=5;drained=0;
        if(fault==CancelLift && z==stop_at)stop();
    }else if(!strcmp(line,"G1 X35.272 Y29.467 F1200\n")){
        assert(drained && z==35 && z==checked && !placed && limits==1);
        placed++;drained=0;
        if(fault==CancelPlace)stop();
    }else if(!strcmp(line,"G28 X Y\n")){
        assert(drained && placed && z==90 && z==checked && !xy && limits==2);
        xy++;drained=0;
        if(fault!=NoAckXY)rx="X:80.00 Y:80.00 Z:90.00 E:0.00 Count X:7529 Y:7529 Z:36000\r\n" OK;
    }else if(!strcmp(line,"M400\n")){
        drained=1;if(fault==NoDrain && z==10)rx="";
    }else assert(0); // Includes extrusion, heater commands and unexpected moves.
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    wait_ms(ms);return 0;
}
static int query(unsigned code,int32_t *h){
    us+=50000;
    if(code==27 || code==115)return 1;
    assert(code==105);h[0]=3500;h[1]=h[2]=0;
    if(fault==TooHot && z==15)h[0]=4500;
    if(fault==HotEntry)h[1]=20500;
    return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"

static bool request(void){return job_command(JOB_PRESENT_TEST,current.seq,NULL);}
static void simulate(enum Fault f){
    us=5000000;rx="";fault=f;z=checked=-1;
    limits=xyz=xy=placed=absolute=reset=drained=0;
    current=(JobView){.seq=++counter};
    assert(!job_command(JOB_PRESENT,current.seq,NULL));
    assert(request() && lease && current.phase==JOB_STARTING);
    assert(!request() && !job_command(JOB_FEED,current.seq,NULL));
    char id[17];JobView j;
    assert(job_request(&j,id) && !id[0] && j.source==SOURCE_PRESENT_TEST && !j.reason);
    run_tool(j);
    assert(!lease && !current.can_present && !request() && !lease && !job_command(JOB_PRESENT,current.seq,NULL));
    if(f==Pass){
        assert(current.phase==JOB_DONE && !current.reason && xyz==1 && xy==1 && placed==1);
        assert(z==90 && checked==90 && drained && limits==2);return;
    }
    if(f==StopHome || f==CancelLift || f==CancelPlace){
        assert(current.phase==JOB_CANCELLED && !xy && drained);
        assert(z==(f==StopHome?0:f==CancelLift?stop_at:35));return;
    }
    assert(current.phase==JOB_ERROR && current.reason);
    if(f==LowerLimit || f==MalformedLimit || f==HotEntry)assert(!xyz);
    if(f==NoHome || f==BadReset || f==BadZero || f==Switched)assert(!z && !placed);
    if(f==NoDrain)assert(z==10);
    if(f==TooHot)assert(z==15);
    if(f==LostPosition)assert(z==20);
    if(f==HoldSwitch)assert(z==5);
    if(f==WrongPlace || f==ChangedLimit)assert(placed && z==35);
    if(f==WrongEnd || f==NoAckXY)assert(xy==1 && z==90);
    else assert(!xy);
}
int main(void){
    for(unsigned p=JOB_STARTING;p<=JOB_ERROR;p++){
        current=(JobView){.phase=p,.source=SOURCE_LOCAL,.can_present=true};
        assert(!request() && !lease);
    }
    current=(JobView){0};lease=true;assert(!request());lease=false;
    assert(!job_command(JOB_PRESENT_TEST,42,NULL));
    for(int f=0;f<=HotEntry;f++){
        if(f==CancelLift){for(stop_at=5;stop_at<=90;stop_at+=5)simulate(f);}
        else simulate(f);
    }
    puts("PASS 36 Test Present cases, all 18 Z stop points, empty-bed setup, strict limits, same post-print path");
    return 0;
}
