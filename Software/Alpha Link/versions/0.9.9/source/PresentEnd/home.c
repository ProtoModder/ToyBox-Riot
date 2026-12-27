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
// A real home followed by a separate user confirmation.
enum Fault { Normal, NotHomed, KnownSwitchOpen, Shifted, WrongE, LostHome, Hot,
             ChangedCount, WrongFinalZ, Canceled, PowerLost, Expired, ExpiredBeforeClear,
             Busy, Multi, Park, Off, CancelHome, CaseEnd };
static enum Fault fault;
static unsigned stop_at,moves,homes,xy,z,checked,limits;
static bool drained;
static char report[130];
#define OK "ok P15 B31\r\n"
#define HOME "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: open\r\n" OK
static void save_home(HomeTrace *h){assert(current.source==SOURCE_MACRO);}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[96];assert(lease && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;us+=10000;
    if(current.source==SOURCE_MACRO){
        if(!strcmp(line,"G28\n")){
            homes++;rx="X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\n" OK;
            if(fault==CancelHome)assert(job_command(JOB_CANCEL,current.seq,NULL));
            if(fault==LostHome)rx="";
        }else if(!strcmp(line,"G1 Z5 F300\n")){assert(homes==1);z=5;drained=false;}
        else if(!strcmp(line,"M400\n"))drained=true;
        else assert(!strcmp(line,"G21\n")||!strcmp(line,"G90\n")||!strcmp(line,"M82\n"));
    }else{
        assert(current.source==SOURCE_PRESENT && homes==1);
        if(!strcmp(line,"M211\n")){
            assert(!limits && !moves);limits++;
            rx=fault==Off?"echo:Soft endstops: Off  Min: X0 Y0 Z0 Max: X80 Y80 Z98\r\n" OK:wire;
        }else if(!strcmp(line,"M114\n") || !strcmp(line,"G28 X Y\n")){
            if(line[0]=='G'){assert(z==90 && checked==90 && drained && !xy && moves==17);xy++;drained=false;}
            else assert(drained && limits==1);
            checked=z;
            snprintf(report,sizeof report,"X:80.00 Y:80.00 Z:%u.00 E:%d.00 Count X:%u Y:7529 Z:%u\r\n" OK,
                fault==NotHomed || (fault==WrongFinalZ&&xy)?0:z,fault==WrongE && checked && current.phase==JOB_RUNNING?1:0,
                fault==Shifted || (fault==ChangedCount && z==25)?7528:7529,400*z);
            rx=report;
        }else if(!strcmp(line,"M119\n")){
            assert(checked==z);rx=fault==KnownSwitchOpen?
                "Reporting endstop status\r\nx_max: open\r\ny_max: TRIGGERED\r\nz_min: open\r\n" OK:HOME;
        }else if(!strcmp(line,"G21\n") || !strcmp(line,"G90\n"))assert(checked==5);
        else if(!strcmp(line,"M400\n"))drained=true;
        else if(!strncmp(line,"G1 Z",4)){
            char want[40];snprintf(want,sizeof want,"G1 Z%u F300\n",z+5);
            assert(!xy && drained && checked==z && !strcmp(line,want) && z<90);
            moves++;z+=5;drained=false;
            if(fault==Canceled && moves==stop_at)assert(job_command(JOB_CANCEL,current.seq,NULL));
        }else assert(0);
    }
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    if(code==27 || code==115)return 1;
    assert(code==105);h[0]=(fault==Hot && current.source==SOURCE_PRESENT)?4500:2300;
    h[1]=h[2]=0;return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"

static void try_present(enum Fault f){
    fault=f;moves=homes=xy=z=checked=limits=0;us=4000000;rx="";drained=false;
    assert(!lease);
    macro_defaults(&selected);
    if(f==Multi){
        selected.items[0].count=2;selected.items[0].steps[1].op=MC_RELEASE;
        selected.crc=macro_crc(&selected);
    }
    current=(JobView){.seq=++counter};
    assert(!job_command(JOB_PRESENT,current.seq,NULL));
    assert(job_macro(current.seq,&selected,f==Park?6:0,0));
    JobView j;char id[17];assert(job_request(&j,id));run_tool(j);
    assert(!lease && !xy && !moves && homes==1);
    if(f==CancelHome || f==LostHome){
        assert(!current.can_present && !job_command(JOB_PRESENT,current.seq,NULL));return;
    }
    assert(current.can_present && current.phase==JOB_DONE && z==5 && drained);
    assert(!job_command(JOB_PRESENT,current.seq,NULL));
    us+=f==ExpiredBeforeClear?HOME_PRESENT_US:15000000;
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(current.phase==JOB_IDLE && current.source==SOURCE_NONE && current.done==0);
    assert(!job_command(JOB_PRESENT,current.seq-1,NULL));
    assert(current.can_present==(f!=ExpiredBeforeClear));
    assert(current.referenced==current.can_present);
    if(f==PowerLost){job_check_present(false);job_check_present(true);}
    if(f==Expired)us+=HOME_PRESENT_US-15000000;
    if(f==Busy)lease=true;
    if(f>=PowerLost && f<=Busy){
        assert(!job_command(JOB_PRESENT,current.seq,NULL));lease=false;return;
    }
    assert(job_command(JOB_PRESENT,current.seq,NULL) && job_request(&j,id));
    assert(j.source==SOURCE_PRESENT && j.referenced && !j.step.op);
    run_tool(j);
    assert(!lease && current.can_present==(f==Normal || f==Multi || f==Park) && !job_command(JOB_PRESENT,current.seq,NULL) && homes==1);
    if(f==Normal || f==Multi || f==Park)assert(current.phase==JOB_DONE && xy==1 && z==90 && checked==90 && drained);
    else if(f==Canceled)assert(current.phase==JOB_CANCELLED && !xy && moves==stop_at && drained);
    else{
        assert(current.phase==JOB_ERROR && current.reason);
        if(f==ChangedCount)assert(z==25 && !xy);
        else if(f==WrongE)assert(z==10 && !xy && moves==1);
        else if(f==WrongFinalZ)assert(xy==1);
        else assert(!moves && !xy && z==5);
    }
}
int main(void){
    FILE *f=fopen("M211.reply","rb");assert(f);
    assert(fread(wire,1,sizeof wire,f)==87);fclose(f);
    for(int i=0;i<CaseEnd;i++){
        if(i==Canceled)for(stop_at=1;stop_at<=17;stop_at++)try_present(i);
        else try_present(i);
    }
    puts("PASS Home All to Present Print, Z5 to Z90, no second XYZ home, reference, switches, locked states, all 17 stops");
    return 0;
}
