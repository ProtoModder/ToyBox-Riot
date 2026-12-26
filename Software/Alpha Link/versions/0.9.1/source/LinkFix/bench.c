// Offline only. Use the production response parser and print loop with in-memory
// simulated I/O. No COM ports, network, device access, heater or motion capability.
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "job.h"
#include "monitor.h"
#include "native_job.h"

enum Case { NoReport, PositionThenOK, SingleError, HeatTimeout, RiseTooLow,
    TempOver, HotDrop, UnexpectedTarget, WrongOutput, Stale, PauseTimeout,
    BadShutdownReply, LostShutdown, BusyController, EarlyCancel, FinalOffMismatch,
    FinalOffNoReading, BelowLimit, AtLimit, AboveLimit, MidPrintLimit,
    PauseLimit, OffLimit, Split, BusyThenPosition, NoAck, BadCoord, BadCount, BadE, Repeat, ErrorAck, Resend, WrongLine, ExtraAck, DuplicateHome, MissingHome, Count };
static enum Case test;
static const char *names[]={"ack only","position + ack","error only","heat timeout",
    "insufficient rise","above 222 C","below 193 C during print","wrong heat target",
    "nonzero output after stop","lost temperature reply","60s pause",
    "shutdown ack missing","off request unconfirmed","controller busy","cancel during heating",
    "normal final off acknowledged but still on","normal final off acknowledged but no reading",
    "one 219.99 C sample, then normal heat","220.00 C heating","220.01 C heating",
    "220.00 C mid-print","220.00 C while paused","220.00 C at shutdown check",
    "fragmented report and ack","processing before report","missing ack","malformed position",
    "overflow count","nonzero reset E","duplicate report","error then ack","resend request",
    "position for wrong command","extra ack","double home report","missing home report"};
static const char *const reasons[]={"OK","FILE","UNSUPPORTED","SIZE","BUSY","LOST","RESPONSE",
    "HOT","INVALID","TIMEOUT","CUT","HOME","COLD"};
enum {port=0};
#define pdMS_TO_TICKS(n) (n)
static char home[256],position[256],reply[300];
static unsigned unread,ix,samples;
static uint64_t us;
static bool heater;
static JobView v;
static int preheat,primary_off,fallback,extrusion,resets,after_heat,heat_queries;
static FILE *plan;
static int64_t esp_timer_get_time(void){return us;}
static void wait_ms(unsigned n){us+=n*1000;}
static HomeTrace saved_home;
static int event_fault;
static void save_home(HomeTrace *h){saved_home=*h;saved_home.pending=(int)unread;saved_home.event=event_fault;}
// Optional injections for the separate host-only G28 trace regression.
static int inject_event,inject_short,inject_read,inject_nul;
static bool clean(void){
    if(inject_event==1 || (inject_event==2 && ix>0)){
        event_fault=3;
        return false;
    }
    return true;
}
static bool idle(void){return !unread;}
static void uart_wait_tx_done(int p,int ms){(void)p;(void)ms;}
static int uart_write_bytes(int p,const char *s,unsigned n){
    if(inject_short)return 1;
    char tx[100];assert(n<sizeof(tx));memcpy(tx,s,n);tx[n]=0;
    if(!strcmp(tx,"\nM104 S0\n")){
        fallback++;if(test!=LostShutdown)heater=false;return n;
    }
    assert(!unread);
    const char *answer="ok P15 B31\r\n";
    char combo[300];
    if(!strcmp(tx,"G28\n")){
        answer=home;
        if(test==DuplicateHome){strcpy(combo,home);strcpy(strstr(combo,"ok "),strstr(home,"X:"));answer=combo;}
        if(test==MissingHome)answer="ok P15 B31\r\n";
    }
    if(test==WrongLine&&!strcmp(tx,"G1 Z0.2 F300\n"))answer=position;
    if(!strcmp(tx,"M104 S210\n")){heater=true;preheat++;}
    if(!strcmp(tx,"M104 S0\n")){
        primary_off++;
        if(test!=LostShutdown&&test!=FinalOffMismatch&&test!=FinalOffNoReading)heater=false;
        if(test==BadShutdownReply||test==LostShutdown)answer="";
    }
    if(!strcmp(tx,"G92 E0\n")){
        resets++;
        if(test==PositionThenOK||test==Split)answer=position;
        if(test==BusyThenPosition){strcpy(combo,"echo:busy: processing\r\n");strcat(combo,position);answer=combo;}
        if(test==NoAck){strcpy(combo,position);strstr(combo,"\n")[1]=0;answer=combo;}
        if(test==BadCoord)answer="X:1.2 Y:14.00 Z:5.00 E:0.00 Count X:0 Y:0 Z:0\r\nok P15 B31\r\n";
        if(test==BadCount)answer="X:1.20 Y:14.00 Z:5.00 E:0.00 Count X:0 Y:0 Z:4294967296\r\nok P15 B31\r\n";
        if(test==BadE){strcpy(combo,position);strstr(combo," E:")[3]='1';answer=combo;}
        if(test==Repeat){strcpy(combo,position);strcpy(strstr(combo,"\n")+1,position);answer=combo;}
        if(test==ErrorAck)answer="Error: thermal runaway\r\nok P15 B31\r\n";
        if(test==Resend)answer="Resend: 12\r\n";
        if(test==ExtraAck){strcpy(combo,position);strcat(combo,"ok P15 B31\r\n");answer=combo;}
        if(test==SingleError)answer="Error: halted\r\n";
        if((test==PauseTimeout||test==PauseLimit)&&resets==1)v.phase=JOB_PAUSING;
    }
    if(!strncmp(tx,"G1 ",3)&&strchr(tx,'E'))extrusion++;
    if(heater&&resets)after_heat++;
    strcpy(reply,answer);ix=0;unread=(unsigned)strlen(reply);
    us+=30000;return n;
}
static int uart_read_bytes(int p,unsigned char *c,int n,int ms){
    if(inject_read)return -1;
    if(inject_nul){*c=0;return 1;}
    if(!unread){wait_ms(ms);return 0;}
    static int last=-1;
    if(test==Split&&resets==1&&unread>0&&strlen(reply)==strlen(position)&&last!=(int)ix){
        last=(int)ix;wait_ms(ms);return 0;
    }
    *c=(unsigned char)reply[ix++];unread--;return 1;
}
static JobView job_snapshot(void){return v;}
static bool job_progress(JobView j){if(v.phase!=JOB_STOPPING)v=j;return true;}
static void job_close(JobView j){v=j;}
static void publish(PrintView p){(void)p;}
static bool plan_open(const char *id){plan=fopen("../Print/Alpha_OrcaCube_PLA.gcode","rb");return plan!=NULL;}
static int plan_line(char *s,unsigned cap){
    if(!fgets(s,cap,plan))return 0;
    char *end=strchr(s,'\n');assert(end);*end=0;return 1;
}
static bool plan_close(void){return !fclose(plan);}
static int query(unsigned code,int32_t *h){
    us+=60000;
    if(code==27&&test==BusyController)return 0;
    if(code!=105)return 1;
    h[0]=heater?20950:2000;h[1]=heater?21000:0;h[2]=heater?80:0;
    if(!heater && primary_off && test==WrongOutput)h[2]=20;
    if(primary_off && test==FinalOffNoReading)return 0;
    if(primary_off && test==OffLimit)h[0]=22000;
    if(heater){
        heat_queries++;
        if(test==EarlyCancel)v.phase=JOB_STOPPING;
        if(test==HeatTimeout)h[0]=heat_queries==1?2000:13000;
        if(test==RiseTooLow)h[0]=2000;
        if(test==TempOver)h[0]=22201;
        if(test==BelowLimit&&heat_queries==1)h[0]=21999;
        if(test==AtLimit)h[0]=22000;
        if(test==AboveLimit)h[0]=22001;
        if(test==MidPrintLimit&&extrusion>0)h[0]=22000;
        if(test==PauseLimit&&v.phase==JOB_PAUSED)h[0]=22000;
        if(test==HotDrop&&after_heat)h[0]=19299;
        if(test==UnexpectedTarget)h[1]=20500;
        if(test==Stale)return 0;
        if((test==BadShutdownReply||test==LostShutdown||test==WrongOutput)&&resets)return 0;
    }
    return 1;
}
static int query_until(unsigned code,int32_t *out,int64_t deadline){
    return deadline && esp_timer_get_time()>=deadline ? 0 : query(code,out);
}
#include "stream.h"
static void fixture(const char *fn,char *buf){
    FILE *f=fopen(fn,"rb");assert(f);
    size_t n=fread(buf,1,255,f);assert(n&&n<255);buf[n]=0;fclose(f);
}
int main(void){
    setvbuf(stdout,NULL,_IONBF,0);
    assert(Count==36 && Count==sizeof(names)/sizeof(names[0]));
    assert(reset_report("X:5.13 Y:67.00 Z:0.20 E:0.00 Count X:28 Y:9 Z:80\r\n"));
    assert(!reset_report("X:80.01 Y:67.00 Z:0.20 E:0.00 Count X:28 Y:9 Z:80\r\n"));
    assert(!reset_report("X:0.00 Y:0.00 Z:1.00 E:0.00 Count X:0 Y:0 Z:8!\r\n"));
    fixture("G28.reply",home);
    // Actual cold G92 E0 response from this HC32.
    fixture("G92.reply",position);
    puts("Offline replay with captured G28 and G92 responses.");
    puts("case | primary shutdown writes | fallback writes | unconsumed bytes | final reason | simulated heater");
    for(test=0;test<Count;test++){
        ix=unread=us=preheat=primary_off=fallback=extrusion=resets=after_heat=heat_queries=0;
        heater=false;
        v=(JobView){.phase=JOB_STARTING,.source=SOURCE_LOCAL,.estimate=4308};
        run_local(v,"offline");
        printf("%s | %d | %d | %u | %s | %s\n",names[test],primary_off,fallback,unread,reasons[v.reason],heater?"on":"off");
        if(test==NoReport||test==BelowLimit||test==PositionThenOK||test==Split||test==BusyThenPosition)assert(v.phase==JOB_DONE&&v.markers==172&&extrusion>0);
        else if(test==EarlyCancel)assert(v.phase==JOB_CANCELLED);
        else assert(v.phase==JOB_ERROR);
        if(test==PositionThenOK||test==Split||test==BusyThenPosition){
            assert(v.done==101204&&v.plan_line==101379&&resets==1393&&!unread&&primary_off==1&&!fallback&&!v.reason&&!v.first_fault);
            printf("  Complete: %u lines, %u commands, %u markers, %d resets.\n",v.plan_line,v.done,v.markers,resets);
        }
        if(test>=NoAck&&test<=ExtraAck){
            assert(v.first_fault==WHY_RESPONSE&&!extrusion&&resets==1);
            assert(v.plan_line==(test==WrongLine?13:12));
            assert(v.done==(test==WrongLine?9:8));
            assert(primary_off+fallback==1);
            if(test==ErrorAck)assert(v.reason==WHY_CUT&&fallback==1);
        }
        if(test==DuplicateHome||test==MissingHome)assert(v.reason==WHY_HOME&&!preheat&&!extrusion);
        if(test==FinalOffNoReading)assert(v.first_fault==WHY_LOST);
        if(test==FinalOffMismatch)assert(v.first_fault==WHY_HOT);
        if(test==SingleError)assert(v.reason==WHY_RESPONSE&&primary_off==1&&!fallback);
        if(test==HeatTimeout||test==RiseTooLow||test==PauseTimeout)assert(v.reason==WHY_TIMEOUT);
        if(test==TempOver||test==HotDrop||test==UnexpectedTarget)assert(v.reason==WHY_HOT);
        if(test==Stale)assert(v.reason==WHY_LOST);
        if(test==BadShutdownReply||test==LostShutdown||test==WrongOutput)assert(v.reason==WHY_CUT&&fallback==1);
        if(test==BusyController)assert(!preheat);
        if(test==FinalOffMismatch||test==FinalOffNoReading||test==OffLimit)
            assert(v.reason==WHY_CUT&&fallback==1&&primary_off==1);
        if(test==AtLimit||test==AboveLimit||test==MidPrintLimit||test==PauseLimit)
            assert(v.reason==WHY_HOT&&primary_off==1);
        if(test==AtLimit||test==AboveLimit)assert(!extrusion&&heat_queries==1);
        if(test==MidPrintLimit)assert(extrusion>0);
        assert(heater==(test==LostShutdown));
    }
    puts("PASS 36 offline cases, including a failed simulated heater-off command. An unanswered fallback cannot guarantee physical isolation.");
    return 0;
}
