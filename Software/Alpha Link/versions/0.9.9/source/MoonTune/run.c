// Host implementation of only the storage, timer and UART boundary.
// Uses the production job manager, stream checks, control arbitration and pinned file.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "native_job.h"
#include "monitor.h"
typedef void httpd_req_t;
#include "card.h"
static int64_t now;
static int64_t esp_timer_get_time(void){return now;}
static bool leased;
bool take_store(void){if(leased)return false;leased=true;return true;}
void release_store(void){assert(leased);leased=false;}
bool card_is_plan(const char *id){return !strcmp(id,"0123456789abcdef");}
bool card_scan(const char *id,JobView *v){assert(false);return false;}
bool macro_matches(uint32_t a,uint32_t b){return false;}
typedef int portMUX_TYPE;
typedef void *TaskHandle_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
#define pdMS_TO_TICKS(n) (n)
#define vTaskDelay(n) ((void)0)
#define xTaskNotifyGive(a) ((void)0)
#define ulTaskNotifyTake(a,b) ((void)0)
#define pdPASS 1
#define xTaskCreate(...) 1
#include "../src/job.c"

static FILE *file;
static unsigned samples,reads,hot,mode,changes,off,pauses,slow,fast,wire;
static char original[96];
bool plan_open(const char *id){
    assert(leased && card_is_plan(id));
    file=fopen("Sample_Cube_PLA.gcode","rb");return !!file;
}
bool plan_close(void){return fclose(file)==0;}
int plan_line(char *s,unsigned cap){
    if(!fgets(s,cap,file))return feof(file)?0:-1;
    char *end=strchr(s,'\n');assert(end);*end=0;strcpy(original,s);reads++;
    if(reads==30){
        assert(current.layer==1 && current.tuning && current.phase==JOB_RUNNING);
        uint32_t job=current.seq,r=current.revision;
        assert(!job_control(job,r,JOB_START));
        assert(!job_tune(job+1,r,(Tune){75,206,1,RULE_PAUSE}));
        assert(!job_tune(job,r,(Tune){75,211,1,RULE_PAUSE}));
        assert(!job_tune(job,r,(Tune){75,206,150,RULE_PAUSE}));
        assert(job_tune(job,r,(Tune){75,206,1,mode==2?RULE_FULL_SPEED:RULE_PAUSE}));
        assert(!job_tune(job,r,(Tune){80,208,1,RULE_PAUSE}));
        assert(!job_control(job,r,JOB_CANCEL));
    }
    if(reads==300 && mode==6)assert(job_control(current.seq,current.revision,JOB_CANCEL));
    if(reads==350 && mode==7)assert(job_control(current.seq,current.revision,JOB_PAUSE));
    return 1;
}
static void publish(PrintView p){assert(p.samples>0);}
static void best_effort_off(void){assert(0);}
static bool send_line(const char *s){
    wire++;now+=30000;
    if(!strcmp(s,"M104 S0")){hot=0;off++;return true;}
    if(!strcmp(s,"M104 S210")){assert(!hot);hot=210;return true;}
    if(!strcmp(s,"M104 S206")){
        assert(current.phase==JOB_RUNNING&&current.layer==1&&hot==210);
        changes++;
        if(mode==3)return false;
        if(mode!=4)hot=206;
        return true;
    }
    if(!strcmp(s,"G1 Z2 F300") && current.phase==JOB_PAUSING){pauses++;return true;}
    if(!strncmp(s,"G1 ",3) && current.phase==JOB_RUNNING){
        if((strchr(s,'X')||strchr(s,'Y')) && !strchr(s,'Z') && reads>=30){
            const char *f=strstr(original," F");
            assert(f&&!strncmp(s,original,f-original));
            unsigned expected=atoi(f+2);
            if(mode==2 && current.layer>=2)fast++;
            else{expected=expected*75/100;slow++;}
            assert(atoi(strstr(s," F")+2)==expected);
        }else assert(!strcmp(s,original));
    }
    return true;
}
static void wait_ms(unsigned n){now+=1000*n;}
static int query(unsigned code,int32_t *v){
    if(code==27||code==115)return 1;
    assert(code==105);now+=40000;
    v[0]=hot?hot*100:2100;v[1]=hot*100;v[2]=hot?40:0;
    if(hot==206 && mode==5)v[0]=22000;
    if(current.phase==JOB_PAUSED){
        assert(mode==1||mode==7||mode==8);
        assert(current.layer==2||mode==7);
        if(mode==8){
            if(current.wall>=current.elapsed+10)assert(current.left>0);
            return 1;
        }
        assert(!job_tune(current.seq,current.revision,(Tune){90,205,0,0}));
        assert(job_control(current.seq,current.revision,JOB_RESUME));
        assert(!job_control(current.seq,current.revision,JOB_RESUME));
    }
    return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t deadline){return query(code,h);}
#define HOST_STREAM
#include "stream.h"
int main(void){
    for(mode=1;mode<=8;mode++){
        reads=hot=off=changes=pauses=slow=fast=wire=0;
        assert(job_command(JOB_START,current.seq,"0123456789abcdef"));
        JobView start;char id[17];assert(job_request(&start,id));
        assert(!job_tune(current.seq,current.revision,(Tune){80,206,0,0}));
        run_local(start,id);
        assert(!leased && off==1 && !hot && changes==1 && !current.tuning);
        assert(!job_control(current.seq,current.revision,JOB_RESUME));
        fprintf(stderr,"mode=%d phase=%u fault=%u reason=%u line=%u layer=%u pauses=%u target=%u bytes=%u\n",mode,current.phase,current.first_fault,current.reason,current.plan_line,current.layer,pauses,current.applied.nozzle,current.bytes);
        if(mode==1||mode==2||mode==7){
            assert(current.phase==JOB_DONE && current.percent==100 && current.layer==150);
            assert(current.bytes==REVIEW_BYTES && current.markers==172 && slow);
            if(mode==2)assert(fast && !pauses);
            else assert(pauses==(mode==7?2:1));
        }else if(mode==6)assert(current.phase==JOB_CANCELLED);
        else{
            assert(current.phase==JOB_ERROR);
            if(mode==8)assert(current.wall>=current.elapsed+59);
            assert(current.reason==(mode==3?WHY_RESPONSE:mode==8?WHY_TIMEOUT:WHY_HOT));
        }
        printf("PASS scenario %u, %u commands, %u layers, %u slow, %u restored, %u pauses, off verified\n",
          mode,wire,current.layer,slow,fast,pauses);
        assert(job_command(JOB_CLEAR,current.seq,NULL));
    }
    return 0;
}
