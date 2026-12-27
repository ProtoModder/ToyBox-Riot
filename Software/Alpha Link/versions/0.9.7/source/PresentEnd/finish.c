// Offline only. Run the actual reviewed cube from JOB_START through JOB_DONE.
// Capture the subsequent JOB_PRESENT commands. Do not use JOB_PRESENT_TEST.
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "job.h"
#include "native_job.h"
#include "monitor.h"
static int64_t us=5000000;
static int64_t esp_timer_get_time(void){return us;}
static bool lease;
bool take_store(void){if(lease)return false;lease=true;return true;}
void release_store(void){assert(lease);lease=false;}
static const char *cube="0123456789abcdef";
bool card_is_plan(const char *id){return !strcmp(cube,id);}
bool card_scan(const char *id,JobView *v){assert(0);return false;}
static FILE *plan;
bool plan_open(const char *id){
    assert(card_is_plan(id));
    plan=fopen("Sample_Cube_PLA.gcode","rb");return plan!=NULL;
}
bool plan_close(void){return !fclose(plan);}
int plan_line(char *line,unsigned cap){
    if(!fgets(line,cap,plan))return feof(plan)?0:-1;
    char *end=strchr(line,'\n');assert(end);*end=0;return 1;
}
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
bool macro_matches(uint32_t revision,uint32_t crc){return false;}
#include "../src/job.c"

static int port,event_fault;
static uint32_t samples;
static const char *rx="";
static char limits[128],pos[160];
static int target,hotend=2400,moves,full_home,xy,off,checked,drained;
static double x,y,z,e;
static FILE *trace;
static void wait_ms(int n){us+=n*1000;}
static void publish(PrintView v){assert(v.temp>=500 && v.temp<22000);}
static void save_home(HomeTrace *t){assert(current.source==SOURCE_LOCAL && t->acknowledged);}
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
#define OK "ok P15 B31\r\n"
#define OPEN "Reporting endstop status\r\nx_max: open\r\ny_max: open\r\nz_min: open\r\n" OK
#define HOME "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: open\r\n" OK
static void report(void){
    snprintf(pos,sizeof pos,"X:%.2f Y:%.2f Z:%.2f E:%.2f Count X:%d Y:%d Z:%d\r\n" OK,
        x,y,z,e,(int)round(x*7529/80),(int)round(y*7529/80),(int)round(z*400));
    rx=pos;
}
static void axis(const char *line,char a,double *value){
    const char *p=strchr(line,a);
    if(p)*value=strtod(p+1,NULL);
}
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[96];assert(lease && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;us+=33000;
    if(current.source==SOURCE_LOCAL){
        if(!strcmp(line,"G28\n")){x=y=80;z=e=0;full_home++;report();}
        else if(!strcmp(line,"M104 S210\n")){target=hotend=21000;}
        else if(!strcmp(line,"M104 S0\n")){target=0;off++;}
        else if(!strcmp(line,"G92 E0\n")){e=0;report();}
        else if(!strncmp(line,"G1 ",3)){
            axis(line,'X',&x);axis(line,'Y',&y);axis(line,'Z',&z);axis(line,'E',&e);
        }else assert(!strcmp(line,"M400\n") || !strcmp(line,"G21\n") ||
                     !strcmp(line,"G90\n") || !strcmp(line,"M82\n"));
    }else{
        assert(current.source==SOURCE_PRESENT && !target && hotend<4500);
        fputs(line,trace);
        if(!strcmp(line,"M211\n"))rx=limits;
        else if(!strcmp(line,"M114\n")){assert(drained);report();checked=(int)z;}
        else if(!strcmp(line,"M119\n")){assert(checked==z);rx=xy?HOME:OPEN;}
        else if(!strcmp(line,"G21\n") || !strcmp(line,"G90\n"))assert(checked==35);
        else if(!strcmp(line,"M400\n"))drained=1;
        else if(!strncmp(line,"G1 Z",4)){
            char want[40];snprintf(want,sizeof want,"G1 Z%d F300\n",40+5*moves);
            assert(!xy && drained && checked==z && !strcmp(line,want) && z<90);
            moves++;z+=5;drained=0;
        }else if(!strcmp(line,"G28 X Y\n")){
            assert(!xy && drained && z==90 && checked==90 && moves==11);
            xy++;x=y=80;drained=0;report();
        }else assert(0);
    }
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    if(current.source==SOURCE_PRESENT)fprintf(trace,"M%u\n",code);
    if(code==27 || code==115)return 1;
    assert(code==105);h[0]=hotend;h[1]=target;h[2]=target?31:0;us+=40000;return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"
int main(void){
    FILE *f=fopen("M211.reply","rb");assert(f);
    assert(fread(limits,1,sizeof limits,f)==87);fclose(f);
    char id[17];JobView j;
    assert(job_command(JOB_START,current.seq,cube) && job_request(&j,id));
    run_local(j,id);
    assert(current.phase==JOB_DONE && current.source==SOURCE_LOCAL && current.can_present);
    assert(job_snapshot().motor_left==300);
    assert(!lease && !current.reason && current.markers==172 && current.done==current.total);
    assert(x==35.272 && y==29.467 && z==35 && e==0 && full_home==1 && off==1 && !target && !moves);
    printf("PASS real file, %u acknowledged, %u markers, X%.3f Y%.3f Z%.2f E%.2f, verified shutdown\n",
        current.done,current.markers,x,y,z,e);
    uint32_t result_seq=current.seq;
    assert(!job_command(JOB_PRESENT,result_seq,NULL));
    assert(job_command(JOB_CLEAR,result_seq,NULL) && current.seq!=result_seq);
    assert(!job_command(JOB_PRESENT,result_seq,NULL));
    assert(current.phase==JOB_IDLE && current.source==SOURCE_NONE && current.referenced);
    for(int i=0;i<120;i++){us+=1000000;hotend-=150;job_check_present(tools_idle(hotend,target,0));}
    int32_t cooled[3]={hotend,0,0};assert(current.can_present && !moves && cold(cooled));
    trace=fopen("present-wire.txt","wb");assert(trace);
    assert(job_command(JOB_PRESENT,current.seq,NULL) && job_request(&j,id));
    run_tool(j);fclose(trace);
    assert(!lease && current.phase==JOB_DONE && !current.reason && current.can_present);
    assert(job_snapshot().motor_left==300);
    assert(full_home==1 && off==1 && moves==11 && xy==1 && z==90 && x==80 && y==80 && !target);
    puts("PASS production Present Print after full cube, Z40 first, Z90 before XY home, no re-home of Z");
    return 0;
}
