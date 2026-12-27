// The UI is the only command source. The owner reports actual progress.
// Never put a UART command in a queue, persist an action or resume on reset.
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "card.h"
#include "moon.h"
#include "job.h"

static portMUX_TYPE lock=portMUX_INITIALIZER_UNLOCKED;
static JobView current;
static uint32_t counter;
static int64_t requested_at;
static int64_t present_until;
#define PRESENT_WINDOW_US 600000000LL

// A verified local finish and a standalone Home All have separate start
// positions. Neither survives a reset, telemetry loss or dismissal.
#define HOME_PRESENT_US 60000000LL
void job_check_present(bool live_idle){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    if(!live_idle || now>=present_until)current.can_present=false;
    portEXIT_CRITICAL(&lock);
}
static bool macro_stopped;
static TaskHandle_t reader;
static char selection[17];

JobView job_snapshot(void){
    portENTER_CRITICAL(&lock);
    JobView v=current;
    portEXIT_CRITICAL(&lock);
    return v;
}
bool job_prepared(const char *id){
    return id && strlen(id)==16 && card_is_plan(id);
}
// A panel tap authorizes only the reviewed step, never a playlist.
bool job_macro(uint32_t seq,const MacroBank *snapshot,unsigned slot,unsigned index){
    if(!snapshot || !macro_valid(snapshot) || slot>=snapshot->count ||
       index>=snapshot->items[slot].count || !take_store())return false;
    if(!macro_matches(snapshot->revision,snapshot->crc)){release_store();return false;}
    const Macro *m=&snapshot->items[slot];
    MacroStep step=m->steps[index];
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=current.seq==seq && current.phase==JOB_IDLE;
    if(ok){
        requested_at=now;macro_stopped=false;
        current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
            .source=macro_heat(step.op)?SOURCE_FILAMENT:SOURCE_MACRO,.step=step,
            .home_origin=step.op==MC_HOME && m->count==1};
        memcpy(current.name,m->name,sizeof(m->name));
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();
    return ok;
}
bool job_command(unsigned action,uint32_t seq,const char *id){
    if(action==JOB_OPEN && (!reader || !id || strlen(id)!=16))return false;
    if(action==JOB_START && !job_prepared(id))return false;
    bool claim=action==JOB_START || action==JOB_RELEASE || action==JOB_PREHEAT ||
               action==JOB_PRESENT || action==JOB_PRESENT_TEST;
    if(claim && !take_store())return false;
    bool wake=false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=current.seq==seq && job_allowed(current.phase,action);
    if(action==JOB_PRESENT_TEST)ok=ok && current.source==SOURCE_NONE && !current.reason;
    if(action==JOB_PRESENT)
        ok=ok && current.can_present && !current.reason && !current.first_fault && now<present_until &&
            ((current.source==SOURCE_LOCAL && !current.home_origin) ||
             (current.source==SOURCE_MACRO && current.home_origin &&
              current.step.op==MC_HOME && current.done==5));
    if(action==JOB_FEED || action==JOB_RETRACT)
        ok=ok && current.source==SOURCE_FILAMENT && current.tool==TOOL_READY &&
           macro_direction(current.step.op,action==JOB_FEED) && !current.reason && current.left && (uint32_t)(now/1000)-current.tool_ms<700;
    if(is_tool(current.source) && (action==JOB_PAUSE || action==JOB_RESUME))ok=false;
    if(ok){
        switch(action){
            case JOB_PRESENT_TEST:
                requested_at=now;present_until=0;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
                    .source=SOURCE_PRESENT_TEST,.name="Test Present"};
                break;
            case JOB_PRESENT:
                requested_at=now;present_until=0;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
                    .source=SOURCE_PRESENT,.home_origin=current.home_origin,.name="Present print"};
                break;
            case JOB_RELEASE:case JOB_PREHEAT:
                requested_at=now;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
                    .source=action==JOB_RELEASE?SOURCE_MOTORS:SOURCE_FILAMENT};
                break;
            case JOB_FEED:case JOB_RETRACT:
                current.tool=action==JOB_FEED?TOOL_FEED:TOOL_RETRACT;
                current.tool_ms=(uint32_t)(now/1000);
                break;
            case JOB_START:
                memcpy(selection,id,17);requested_at=now;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.source=SOURCE_LOCAL,
                    .left=4308,.estimate=4308,.name="Sample_Cube_PLA.gcode"};
                break;
            case JOB_OPEN:
                memcpy(selection,id,17);
                current=(JobView){.phase=JOB_RUNNING,.seq=++counter,.source=SOURCE_SCAN,.left=UINT32_MAX};
                wake=true;break;
            case JOB_PAUSE: current.phase=JOB_PAUSING;break;
            case JOB_RESUME:current.phase=JOB_RESUMING;break;
            case JOB_CANCEL:
                if(current.step.op)macro_stopped=true;
                current.phase=JOB_STOPPING;break;
            case JOB_CLEAR:current=(JobView){.seq=++counter};break;
        }
    }
    portEXIT_CRITICAL(&lock);
    if(!ok && claim)release_store();
    if(wake)xTaskNotifyGive(reader);
    return ok;
}
// The UART task consumes a physical confirmation once. It cannot survive
// a reconnect, reset or delayed start, and owns the storage lease to close.
bool job_request(JobView *v,char *id){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=(current.source==SOURCE_LOCAL || is_tool(current.source)) && !job_ended(current.phase);
    if(ok){
        *v=current;
        if(is_tool(current.source))id[0]=0;else memcpy(id,selection,17);
        if(now-requested_at>=3500000 || v->phase!=JOB_STARTING)v->reason=WHY_TIMEOUT;
    }
    portEXIT_CRITICAL(&lock);
    return ok;
}
void job_close(JobView v){job_finish(v);release_store();}
bool job_progress(JobView v){
    portENTER_CRITICAL(&lock);
    bool ok=v.seq==current.seq && v.source==current.source && !job_ended(current.phase);
    if(ok){
        // An action may have been received during I/O. A sample can never undo it.
        unsigned p=current.phase;
        // A ready-state refresh cannot erase an unconsumed tap. A temperature
        // lock or an explicit busy transition invalidates the tap instead.
        if(v.source==SOURCE_FILAMENT && v.tool==TOOL_READY &&
           (current.tool==TOOL_FEED || current.tool==TOOL_RETRACT)){
            v.tool=current.tool;v.tool_ms=current.tool_ms;
        }
        if(p==JOB_STOPPING || (p==JOB_PAUSING && v.phase!=JOB_PAUSED) ||
           (p==JOB_RESUMING && v.phase!=JOB_RUNNING))v.phase=p;
        current=v;
    }
    portEXIT_CRITICAL(&lock);
    return ok;
}
void job_finish(JobView v){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    if(current.seq==v.seq && current.source==v.source){
        if(current.phase==JOB_STOPPING && (v.source==SOURCE_SCAN || (v.step.op && macro_stopped && v.phase==JOB_DONE)))v.phase=JOB_CANCELLED;
        if(current.phase==JOB_STOPPING && v.phase==JOB_DONE &&
           (v.source==SOURCE_LOCAL || v.source==SOURCE_PRESENT || v.source==SOURCE_PRESENT_TEST))v.phase=JOB_CANCELLED;
        const HeatCheck *off=&v.shutdown.off;
        bool printed=v.source==SOURCE_LOCAL && !v.home_origin && v.markers==172 &&
            v.shutdown.attempted && off->sample && !off->checks && !off->target && !off->drive;
        bool homed=v.source==SOURCE_MACRO && current.home_origin && v.home_origin &&
            v.step.op==MC_HOME && v.done==5 && !macro_stopped;
        v.can_present=v.phase==JOB_DONE && !job_ended(current.phase) &&
            !v.reason && !v.first_fault && (printed || homed);
        present_until=v.can_present?now+(homed?HOME_PRESENT_US:PRESENT_WINDOW_US):0;
        if(v.phase==JOB_DONE){v.left=0;v.percent=100;}
        else v.left=UINT32_MAX;
        current=v;
    }
    portEXIT_CRITICAL(&lock);
}
static int64_t began, paused_at;
bool job_scan_wait(JobView *v){
    for(;;){
        JobView s=job_snapshot();
        if(s.seq!=v->seq || s.phase==JOB_STOPPING)return false;
        int64_t now=esp_timer_get_time();
        if(s.phase==JOB_PAUSING){paused_at=now;v->phase=JOB_PAUSED;job_progress(*v);}
        else if(s.phase==JOB_RESUMING){began+=now-paused_at;v->phase=JOB_RUNNING;job_progress(*v);}
        else if(s.phase==JOB_RUNNING){
            uint64_t elapsed=now-began;
            v->elapsed=elapsed/1000000u;
            if(v->done && v->total){
                v->percent=(uint32_t)((uint64_t)v->done*100/v->total);
                if(v->percent>99)v->percent=99;
                uint64_t remain=(elapsed/1000)*(v->total-v->done)/v->done;
                v->left=(uint32_t)((remain+999)/1000);
            }
            job_progress(*v);return true;
        }else if(s.phase!=JOB_PAUSED)return false;
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}
static void scan_worker(void *unused){
    for(;;){
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        JobView v=job_snapshot();
        if(v.source!=SOURCE_SCAN)continue;
        began=esp_timer_get_time();paused_at=0;
        if(!take_store())v.reason=WHY_BUSY;
        else{
            if(!card_scan(selection,&v) && !v.reason)v.reason=WHY_FILE;
            release_store();
        }
        v.phase=v.reason?JOB_ERROR:JOB_DONE;
        job_finish(v);
    }
}
void job_init(void){
    if(xTaskCreate(scan_worker,"filecheck",6144,NULL,3,&reader)!=pdPASS)reader=NULL;
}
