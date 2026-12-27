// MSVC simulation of the real job owner, response parser and service loop.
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

enum Scenario {Release,Conflict,NoAck,NoReset,HeaterAckLost,TooHot,NoRise,TargetLost,
    StopWarm,NoTap,Jog,Interrupt,ColdDrop,LostTemp,StaleTemp,SlowTap,OverLimit,
    EarlyDrive,StuckDrive,WrongDrive,LostOff,TimedOut,NoJogAck,
    AtMinimum,AtMaximum,HighDrop,OldTarget,HotEntry,Blip,TargetDuringTap,
    TripDuringTap,AtSetpoint,AfterHigh,Last};
static bool jog_case(enum Scenario s){
    return s==Jog || s==Interrupt || s==ColdDrop || s==NoJogAck ||
           s==AtMinimum || s==AtMaximum || s==HighDrop || s==TargetDuringTap ||
           s==TripDuringTap || s==AtSetpoint || s==AfterHigh;
}
static enum Scenario sim;
static bool hotwire;
static unsigned nheat,noff,nbad,ntap,nread,nrecheck,nmoves,nfeed,nretract,nrelease,nreset;
static int32_t temp;
static uint32_t samples;
static int event_fault,port;
static const char *answer;
static unsigned homes,lifts,home_drains,post_home_reads;
static bool absolute_position;
enum MotionFault { MOTION_OK, HOME_DRAIN_LOST, RECHECK_HOT, RECHECK_LOST,
                   STOP_BEFORE_LIFT, LIFT_ACK_LOST, LIFT_DRAIN_LOST };
static enum MotionFault motion_fault;
static bool wrong_home,stop_home;
static void save_home(HomeTrace *t){assert(current.step.op==MC_HOME || current.step.op==MC_PARK);}
static bool idle(void){return !*answer;}
static bool clean(void){return true;}
static void publish(PrintView p){assert(p.samples==samples);}
static void uart_wait_tx_done(int p,int timeout){}
static void wait_ms(int ms){
    us+=ms*1000;
    JobView s=job_snapshot();
    if(s.phase==JOB_HEATING){
        assert(!job_command(JOB_FEED,s.seq,NULL));
        if(sim==StopWarm)assert(job_command(JOB_CANCEL,s.seq,NULL));
    }
    if(s.phase!=JOB_RUNNING||s.tool!=TOOL_READY)return;
    assert(!job_command(JOB_PAUSE,s.seq,NULL));
    assert(!job_command(JOB_RESUME,s.seq,NULL));
    assert(!job_command(JOB_RELEASE,s.seq,NULL));
    assert(!job_command(JOB_RETRACT,s.seq+1,NULL));
    assert(temp>=20000 && temp<=21000 && nread>=4);
    if(sim==Blip)assert(nread==8); // 3 good, 1 high, then 4 new good readings
    if(sim==AfterHigh && ntap){
        assert(nmoves==2 && nread>=12); // Wait for recovery without a new tap.
        return;
    }
    if(s.step.op){
        bool forward=s.step.op!=MC_UNLOAD;
        assert(s.step.op!=MC_PREHEAT);
        assert(!job_command(forward?JOB_RETRACT:JOB_FEED,s.seq,NULL));
        if(!ntap++ && sim!=NoTap)assert(job_command(forward?JOB_FEED:JOB_RETRACT,s.seq,NULL));
        return;
    }
    if(sim==NoTap)return;
    if(sim==SlowTap){
        us+=800000;assert(!job_command(JOB_FEED,s.seq,NULL));
        assert(job_command(JOB_CANCEL,s.seq,NULL));return;
    }
    if(jog_case(sim)){
        if(ntap<2){
            assert(job_command(ntap?JOB_RETRACT:JOB_FEED,s.seq,NULL));ntap++;
            assert(!job_command(JOB_FEED,s.seq,NULL));
            job_progress(s); // simultaneous refresh must preserve just this tap
            return;
        }
    }
    assert(job_command(JOB_CANCEL,s.seq,NULL));
}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char s[96];assert(len<sizeof(s));memcpy(s,buf,len);s[len]=0;
    if(!strcmp(s,"\nM104 S0\n")){nbad++;return len;}
    assert(idle() && lease);
    answer="ok P15 B31\r\n";
    us+=10000;
    if(!strcmp(s,"G28\n")){
        assert(!hotwire && absolute_position && !homes);homes++;
        if(!wrong_home)answer="X:80.00 Y:80.00 Z:0.00 E:13.00 Count X:7529 Y:7529 Z:0\r\nok P15 B31\r\n";
        if(stop_home)assert(job_command(JOB_CANCEL,current.seq,NULL));
    }else if(!strcmp(s,"G1 Z5 F300\n")){
        assert(homes==1 && home_drains==1 && post_home_reads==1 && absolute_position);
        assert(!wrong_home && !stop_home && !hotwire && !lifts && current.phase==JOB_HOMING);
        lifts++;
        if(motion_fault==LIFT_ACK_LOST)answer="";
    }else if(!strcmp(s,"G90\n")){assert(!hotwire);absolute_position=true;}
    else if(!strcmp(s,"M84\n")){
        assert(!hotwire && (sim==Release || sim==NoAck));nrelease++;
        if(sim==NoAck)answer="";
    }else if(!strcmp(s,"M104 S205\n")){
        assert(!hotwire && !nmoves && ++nheat==1);hotwire=true;
        if(sim==HeaterAckLost)answer="";
    }else if(!strcmp(s,"M104 S0\n")){
        noff++;hotwire=false;if(sim==LostOff)answer="";
    }else if(!strcmp(s,"G92 E0\n")){
        nreset++;
        if(sim!=NoReset)answer="X:80.00 Y:80.00 Z:0.00 E:0.00 Count X:7529 Y:7529 Z:0\r\nok P15 B31\r\n";
    }else if(!strncmp(s,"G1 E",4)){
        assert(hotwire && temp>=20000 && temp<=21000 && current.phase==JOB_RUNNING && current.tool==TOOL_MOVING);
        assert(!job_command(JOB_RETRACT,current.seq,NULL));
        int n=0;assert(sscanf(s,"G1 E%d F120",&n)==1);
        char actual[32];sprintf(actual,"G1 E%d F120\n",n);assert(!strcmp(s,actual));
        if(n>0)assert(n==++nfeed);else assert(n==-(int)++nretract);
        nmoves++;
        if(sim==NoJogAck)answer="";
        if(sim==Interrupt && nmoves==2)assert(job_command(JOB_CANCEL,current.seq,NULL));
    }else if(!strcmp(s,"M400\n")){
        if(hotwire)us+=500000;
        if(homes){
            home_drains++;
            if((motion_fault==HOME_DRAIN_LOST && !lifts) ||
               (motion_fault==LIFT_DRAIN_LOST && lifts))answer="";
        }
    }
    else assert(!strcmp(s,"G21\n")||!strcmp(s,"M82\n"));
    return len;
}
static int uart_read_bytes(int port,uint8_t *c,int n,int ms){
    if(*answer){*c=(uint8_t)*answer++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    us+=50000;
    if(code==27)return sim!=Conflict;
    if(code==115)return 1;
    assert(code==105);
    h[0]=3500;h[1]=h[2]=0;
    if(homes){
        assert(home_drains==1 && !lifts);
        post_home_reads++;
        if(motion_fault==RECHECK_LOST)return 0;
        if(motion_fault==RECHECK_HOT)h[0]=4500;
        if(motion_fault==STOP_BEFORE_LIFT)assert(job_command(JOB_CANCEL,current.seq,NULL));
        return 1;
    }
    if(hotwire){
        nread++;h[1]=20500;h[2]=46;
        temp=20515;
        if(sim==AtMinimum)temp=20000;
        if(sim==AtMaximum)temp=21000;
        if(sim==AtSetpoint)temp=20500;
        if(sim==Blip && nread==4)temp=21001;
        if(sim==OldTarget)h[1]=20000;
        if(sim==TargetDuringTap && nmoves==2)h[1]=20000;
        if(sim==TripDuringTap && nmoves==2)temp=22000;
        if(sim==HighDrop && nmoves==2)temp=21001;
        if(sim==AfterHigh && nread==8)temp=21001;
        if(sim==NoRise)temp=3500;
        if(sim==TooHot)temp=22000;
        if(sim==OverLimit)temp=21001;
        if(sim==TargetLost)h[1]=21000;
        if(sim==ColdDrop && nmoves==2)temp=19999;
        if(sim==LostTemp)return 0;
        if(sim==StaleTemp)us+=900000;
        h[0]=temp;
    }else if(noff){
        h[0]=19900;nrecheck++;
        if(sim==StuckDrive || (sim==EarlyDrive && nrecheck==1))h[2]=82;
    }else if(sim==HotEntry)h[0]=20501;
    else if(sim==WrongDrive)h[2]=42;
    return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"

int main(void){
    for(int t=0;t<=25000;t++){
        assert(tools_hot(t,20500)==(t>=20000 && t<=21000));
        assert(!tools_hot(t,20000) && !tools_hot(t,21000));
    }
    puts("PASS 25001 measured temperatures, required 205 C target, inclusive 200-210 C");
    for(sim=0;sim<Last;sim++){
        us=1000000;current=(JobView){0};answer="";
        nheat=noff=nbad=ntap=nread=nrecheck=nmoves=nfeed=nretract=nrelease=nreset=0;
        temp=3500;hotwire=false;
        assert(!lease);
        assert(!job_command(JOB_FEED,0,NULL));
        assert(job_command(sim<=NoAck?JOB_RELEASE:JOB_PREHEAT,0,NULL));
        assert(!job_command(JOB_START,current.seq,"print"));
        JobView j;char id[17];
        if(sim==TimedOut)us+=3500000;
        assert(job_request(&j,id) && lease && !id[0]);
        if(j.reason){assert(sim==TimedOut);j.phase=JOB_ERROR;job_close(j);}
        else run_tool(j);
        assert(job_ended(current.phase) && !lease && !hotwire && noff==nheat);
        assert(!job_command(JOB_FEED,current.seq,NULL));
        assert(!job_command(JOB_PREHEAT,current.seq,NULL));
        if(nmoves)assert(current.motor_event==MOTOR_USED && job_snapshot().motor_left==300);
        if(!jog_case(sim))assert(!nmoves);
        if(sim!=Release && sim!=NoAck)assert(!nrelease);
        switch(sim){
        case Release:assert(nrelease==1&&!nheat&&current.phase==JOB_DONE);break;
        case HotEntry:case Conflict:case WrongDrive:case TimedOut:assert(!nheat&&current.phase==JOB_ERROR);break;
        case NoAck:case NoReset:assert(!nheat&&current.reason==WHY_RESPONSE);break;
        case HeaterAckLost:assert(noff && current.reason==WHY_RESPONSE);break;
        case NoRise:case OverLimit:assert(current.reason==WHY_TIMEOUT);break;
        case NoTap:assert(current.phase==JOB_DONE&&us>=60000000&&us<65000000);break;
        case AtMinimum:case AtMaximum:case AtSetpoint:case Jog:assert(nfeed==5&&nretract==5&&nreset==3&&current.phase==JOB_CANCELLED);break;
        case Interrupt:assert(nmoves==2&&nreset==2&&current.phase==JOB_CANCELLED);break;
        case Blip:case StopWarm:case SlowTap:assert(current.phase==JOB_CANCELLED && !nbad);break;
        case TooHot:case TargetLost:case OldTarget:assert(current.reason==WHY_HOT);break;
        case TripDuringTap:case TargetDuringTap:
            assert(nmoves==2 && noff==1 && current.reason==WHY_HOT && current.first_fault==WHY_HOT);
            assert(current.shutdown.prior.checks==(sim==TripDuringTap?HEAT_LIMIT:HEAT_TARGET));break;
        case AfterHigh:case HighDrop:case ColdDrop:assert(nmoves==2 && nreset==2 && current.tool_mm==2 && current.phase==JOB_DONE);break;
        case LostTemp:case StaleTemp:assert(current.reason==WHY_LOST);break;
        case NoJogAck:assert(nmoves==1&&current.reason==WHY_RESPONSE);break;
        case EarlyDrive:assert(current.shutdown.rechecks==2&&current.reason==0&&nrecheck==3);break;
        case StuckDrive:case LostOff:assert(current.reason==WHY_CUT && nbad==1);break;
        default:assert(0);
        }
        assert(job_command(JOB_CLEAR,current.seq,NULL) && current.phase==JOB_IDLE);
    }
    printf("PASS %d simulated tools sessions with real parser, job arbitration, temperature, stop and shutdown logic\n",Last);
    return 0;
}
