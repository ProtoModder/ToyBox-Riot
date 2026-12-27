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
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
// Real job gating, owner and response parser. No device I/O.
#define OK "ok P15 B31\r\n"
static unsigned drains,releases,checks,homes;
enum Fault { Clean, Busy, BusyAfterDrain, Heating, Output, PrintTime, MissingTime,
    WrongPrinter, DrainFailed, NoAck, BadAck, Last };
static enum Fault fault;
static const char *id="0123456789abcdef";
static void save_home(HomeTrace *t){assert(t->acknowledged);}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[40];assert(lease && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;
    if(!strcmp(line,"M400\n")){
        drains++;
        if(fault==DrainFailed)rx="";
    }else if(!strcmp(line,"M84\n")){
        assert(drains && (motor_state==MOTOR_RELEASING || current.source==SOURCE_MOTORS));
        if(motor_state==MOTOR_RELEASING){
            assert(!current.can_present && !current.referenced && checks==2);
            assert(!job_command(JOB_CLEAR,current.seq,NULL));
            assert(!job_command(JOB_OPEN,current.seq,id));
            assert(!job_command(JOB_START,current.seq,id));
            assert(!job_command(JOB_PRESENT,current.seq,NULL));
            assert(!job_macro(current.seq,&selected,0,0));
        }
        releases++;
        if(fault==NoAck)rx="";
        if(fault==BadAck)rx="Error: stopped\r\n";
    }else{
        assert(current.source==SOURCE_MACRO);
        if(!strcmp(line,"G28\n")){
            homes++;
            rx="X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\n" OK;
        }else assert(!strcmp(line,"G21\n") || !strcmp(line,"G90\n") ||
            !strcmp(line,"M82\n") || !strcmp(line,"G1 Z5 F300\n"));
    }
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    assert(lease);
    if(code==115)return fault!=WrongPrinter;
    if(code==27){checks++;return fault!=Busy && !(fault==BusyAfterDrain && checks==2);}
    if(code==31){h[0]=fault==PrintTime?40:0;return fault==MissingTime?2:1;}
    assert(code==105);
    h[0]=2350;h[1]=fault==Heating?20500:0;h[2]=fault==Output?1:0;return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"
#include "../src/motor_idle.h"

static void boot(void){
    assert(!lease);current=(JobView){.seq=++counter};motor_state=MOTOR_NONE;
    fault=Clean;us=5100000000LL;rx="";drains=releases=checks=homes=0;
    macro_defaults(&selected);reader=(void *)1;
}
static void tick(unsigned sec){
    for(unsigned i=0;i<sec;i++){
        us+=1000000;
        if(job_check_present(true))motor_idle_release();
    }
}
static void arm(unsigned phase){
    boot();
    current=(JobView){.seq=++counter,.source=SOURCE_LOCAL,.phase=JOB_RUNNING};
    JobView v=current;v.phase=phase;v.motor_event=MOTOR_USED;
    v.referenced=true;v.markers=172;v.shutdown.attempted=1;v.shutdown.off.sample=117;
    if(phase==JOB_ERROR)v.reason=v.first_fault=WHY_RESPONSE;
    job_finish(v);
    assert(current.can_present==(phase==JOB_DONE));
    assert(job_snapshot().motor_left==300);
}
int main(void){
    boot();tick(601);assert(!checks && !releases && !drains);
    for(unsigned phase=JOB_CANCELLED;phase<=JOB_ERROR;phase++){
        arm(phase);
        uint32_t seq=current.seq;tick(299);
        assert(!checks && job_snapshot().motor_left==1);
        us+=999999;assert(!job_check_present(true));
        us++;assert(job_check_present(true));motor_idle_release();
        assert(releases==1 && !lease && drains==1 && motor_state==MOTOR_OFF);
        assert(current.phase==phase && current.seq==seq && current.shutdown.off.sample==117);
        assert(current.reason==(phase==JOB_ERROR?WHY_RESPONSE:0));
        assert(!current.referenced && !current.can_present);
        assert(job_command(JOB_CLEAR,seq,NULL));
        assert(!job_command(JOB_PRESENT,current.seq,NULL));
        tick(700);assert(releases==1);
    }
    for(unsigned p=JOB_STARTING;p<=JOB_STOPPING;p++){
        arm(JOB_DONE);tick(299);current.phase=p;
        tick(605);assert(!checks && !releases && !job_motor_claim());
    }
    arm(JOB_DONE);tick(299);assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_START,current.seq,id));tick(600);assert(!releases);release_store();
    arm(JOB_DONE);tick(299);assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_PRESENT,current.seq,NULL));tick(600);assert(!releases);release_store();
    arm(JOB_DONE);tick(292);assert(job_command(JOB_CLEAR,current.seq,NULL));tick(7);
    lease=true;tick(3);assert(!checks && !current.can_present);lease=false;tick(1);
    assert(releases==1 && !lease);
    arm(JOB_DONE);tick(299);job_check_present(false);assert(!current.can_present);
    tick(300);assert(!releases);tick(1);assert(releases==1);
    arm(JOB_DONE);tick(295);us+=7000000;tick(300);assert(!releases);tick(1);assert(releases==1);
    arm(JOB_DONE);tick(299);us+=1000000;assert(job_check_present(true));
    assert(job_command(JOB_CLEAR,current.seq,NULL) && job_command(JOB_OPEN,current.seq,id));
    motor_idle_release();assert(!lease && !releases && !checks);
    arm(JOB_ERROR);current.reason=WHY_CUT;tick(610);assert(!releases);
    for(int i=Busy;i<Last;i++){
        arm(JOB_DONE);fault=(enum Fault)i;tick(300);
        assert(!lease && !current.can_present && current.phase==JOB_DONE);
        assert(releases==(i>=NoAck?1:0));
        if(i>=NoAck){
            assert(motor_state==MOTOR_UNCERTAIN);
            fault=Clean;rx="";tick(601);assert(releases==1);
        }else{
            assert(motor_state==MOTOR_WAIT);
            checks=0;fault=Clean;tick(300);assert(!releases);tick(1);assert(releases==1);
        }
    }
    JobView j;char name[17];
    arm(JOB_DONE);tick(299);assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_RELEASE,current.seq,NULL) && job_request(&j,name));
    run_tool(j);assert(current.phase==JOB_DONE && motor_state==MOTOR_OFF);
    tick(600);assert(releases==1);
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_macro(current.seq,&selected,0,0) && job_request(&j,name));
    run_tool(j);assert(homes==1 && current.can_present && job_snapshot().motor_left==300);
    checks=0;tick(60);assert(!current.can_present && releases==1);
    tick(239);assert(releases==1);tick(1);assert(releases==2 && homes==1 && !lease);
    puts("PASS five-minute idle release, all active phases, clock gaps, stored results, motor use, contention, telemetry, ACK and no repeats");
    return 0;
}
