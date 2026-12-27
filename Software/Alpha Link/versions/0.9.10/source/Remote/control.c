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
static MacroBank bank;bool macro_matches(uint32_t a,uint32_t b){return a==bank.revision && b==bank.crc;}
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
static uint32_t receipt;
static bool do_step(BridgeCommand cmd,int temp){
    return job_bridge(current.seq,current.revision,cmd,&bank,temp,&receipt);
}
static void finish(void){
    JobView v;char id[17];assert(job_request(&v,id) && v.bridge && v.seq==receipt);
    v.phase=JOB_DONE;job_close(v);assert(!leased);
}
int main(void){
    macro_defaults(&bank);
    bank.items[0].count=2;
    bank.items[0].steps[1]=(MacroStep){MC_LOAD,2,30,0};
    bank.crc=macro_crc(&bank);
    assert(macro_valid(&bank));
    BridgeCommand run={9,0,0,bank.revision,bank.crc},next=run;next.step++;
    BridgeCommand release={2},cool={8},stop={11},dismiss={10};
    assert(!do_step(next,2000) && !do_step(run,4500));
    assert(!do_step((BridgeCommand){MC_LOAD},2000));
    assert(!do_step((BridgeCommand){9,0,0,bank.revision,0},2000));
    assert(!do_step((BridgeCommand){9,8,0,bank.revision,bank.crc},2000));
    assert(take_store() && !do_step(release,2000));release_store();
    assert(do_step(run,2000) && current.step.op==MC_HOME && leased);
    assert(!do_step(run,2000) && !do_step(next,2000));
    finish();
    assert(!do_step(next,20600));
    assert(!job_bridge(0,0,next,&bank,2000,&receipt));
    assert(do_step(next,2000) && current.source==SOURCE_FILAMENT);
    assert(current.step.mm==2 && current.step.seconds==30);
    assert(do_step(stop,2000) && current.phase==JOB_STOPPING);
    JobView v=current;v.phase=JOB_CANCELLED;job_close(v);
    assert(!do_step(dismiss,2000));
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(do_step(release,2000));finish();assert(do_step(dismiss,2000));
    assert(do_step(cool,2000));finish();assert(do_step(dismiss,2000));
    assert(job_macro(current.seq,&bank,0,0));
    assert(!do_step(stop,2000));
    v=current;v.phase=JOB_DONE;job_close(v);assert(!do_step(dismiss,2000));
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    assert(job_command(JOB_START,current.seq,"0123456789abcdef"));
    assert(!do_step(stop,2000) && !do_step(cool,2000) && !do_step(run,2000));
    puts("PASS bridge jobs, prior step, limits, SD revision, stale confirmation, panel and print isolation");
    return 0;
}

