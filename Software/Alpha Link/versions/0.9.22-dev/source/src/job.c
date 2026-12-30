// One SD job lock for panel and paired Bridge. A checked Bridge review expires
// after two minutes, on any change of job, or on the first accepted decision.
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
// The UART owner records motion and provides live idle samples. No timer,
// position or pending action survives a reset. All state below uses lock.
#define MOTOR_IDLE_US (300LL * 1000000)
#define MOTOR_FRESH_US 5000000LL
#define PRESENT_WINDOW_US MOTOR_IDLE_US
#define HOME_PRESENT_US 60000000LL

static uint8_t motor_state;
static int64_t motor_due,motor_sample;

static bool motor_quiet(void){
    return (current.phase==JOB_IDLE || job_ended(current.phase)) &&
        current.reason!=WHY_CUT && current.first_fault!=WHY_CUT;
}
static void motor_countdown(int64_t now){
    motor_state=MOTOR_COUNTING;
    motor_sample=now;
    motor_due=now+MOTOR_IDLE_US;
}
static bool motor_due_now(int64_t now){
    return motor_state==MOTOR_COUNTING && motor_quiet() && now>=motor_due &&
           now>=motor_sample && now-motor_sample<MOTOR_FRESH_US;
}

// Called by the UART owner once per status cycle, including on link loss.
// A gap or busy controller requires another full interval of verified idle.
bool job_check_present(bool live_idle){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    if(current.can_present && (!live_idle || now>=present_until || (current.jog.op && now-motor_sample>=MOTOR_FRESH_US))){
        current.can_present=false;current.referenced=false;
    }
    if(!live_idle && motor_state==MOTOR_OFF)motor_state=MOTOR_NONE;
    if(motor_state==MOTOR_COUNTING || motor_state==MOTOR_WAIT){
        if(!live_idle || !motor_quiet()){
            motor_state=MOTOR_WAIT;
        }else if(motor_state==MOTOR_WAIT || now-motor_sample>=MOTOR_FRESH_US){
            motor_countdown(now);
        }else motor_sample=now;
    }
    bool due=motor_due_now(now);
    portEXIT_CRITICAL(&lock);
    return due;
}

// Claim the same storage lease as a manual action and recheck the state
// under the job lock. Even a competing file scan cannot start mid-release.
// Preserve the job result and any diagnostics on an undismissed screen.
bool job_motor_claim(void){
    if(!take_store())return false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=motor_due_now(now);
    if(ok){
        motor_state=MOTOR_RELEASING;
        present_until=0;
        current.can_present=current.referenced=false;
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();
    return ok;
}
void job_motor_result(bool attempted,bool confirmed){
    portENTER_CRITICAL(&lock);
    bool owned=motor_state==MOTOR_RELEASING;
    if(owned){
        // Never retry a command that may have reached the controller.
        motor_state=!attempted?MOTOR_WAIT:confirmed?MOTOR_OFF:MOTOR_UNCERTAIN;
    }
    portEXIT_CRITICAL(&lock);
    if(owned)release_store();
}
static bool macro_stopped;
static TaskHandle_t reader;
static char selection[17];
static int64_t review_until;
static bool review_locked(uint32_t seq,int64_t now){
    return current.seq==seq && current.bridge && current.source==SOURCE_SCAN &&
        current.phase==JOB_DONE && !current.reason && !current.first_fault &&
        current.layers && current.total && current.done==current.total && now<review_until;
}
bool job_review_ready(uint32_t seq){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ready=review_locked(seq,now);
    portEXIT_CRITICAL(&lock);
    return ready;
}

JobView job_snapshot(void){
    portENTER_CRITICAL(&lock);
    JobView v=current;
    v.motor_state=(v.phase==JOB_IDLE || job_ended(v.phase))?motor_state:MOTOR_NONE;
    int64_t until=motor_due,reference=present_until;
    portEXIT_CRITICAL(&lock);
    int64_t now=esp_timer_get_time();
    v.present_left=0;
    if(v.can_present && v.referenced && !v.reason && !v.first_fault && reference>now &&
       (v.phase==JOB_IDLE || v.phase==JOB_DONE) && v.motor_state!=MOTOR_RELEASING)
        v.present_left=(uint16_t)((reference-now+999999)/1000000);
    if(v.phase==JOB_IDLE && v.present_left<=1)v.guide=0;
    v.motor_left=0;
    if(v.motor_state==MOTOR_COUNTING && (v.phase==JOB_IDLE || job_ended(v.phase))){
        int64_t left=until-esp_timer_get_time();
        if(left>0)v.motor_left=(uint16_t)((left+999999)/1000000);
    }
    return v;
}
bool job_prepared(const char *id){
    return id && strlen(id)==16 && (card_is_plan(id) || card_plan_details(id,NULL));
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
    bool ok=motor_state!=MOTOR_RELEASING && current.seq==seq && current.phase==JOB_IDLE;
    if(ok){
        requested_at=now;macro_stopped=false;
        current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
            .source=macro_heat(step.op)?SOURCE_FILAMENT:SOURCE_MACRO,.step=step};
        memcpy(current.name,m->name,sizeof(m->name));
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();
    return ok;
}
bool job_z(uint32_t seq,uint32_t revision,int delta){
    if(delta!=1 && delta!=-1 && delta!=5 && delta!=-5 && delta!=10 && delta!=-10)return false;
    portENTER_CRITICAL(&lock);
    int target=current.z_applied+delta;
    bool ok=current.seq==seq && current.revision==revision && live_z_ready(&current)
        && target>=current.z_low && target<=current.z_high;
    if(ok){current.z_want=(int16_t)target;current.revision++;}
    portEXIT_CRITICAL(&lock);
    return ok;
}
bool job_tune(uint32_t seq,uint32_t revision,Tune value){
    portENTER_CRITICAL(&lock);
    bool ok=current.seq==seq && current.revision==revision && current.tuning &&
        current.source==SOURCE_LOCAL && current.phase==JOB_RUNNING && !current.reason &&
        !current.first_fault && tune_valid_for(value,current.layer,current.layers);
    if(ok){current.desired=value;current.revision++;}
    portEXIT_CRITICAL(&lock);
    return ok;
}
static bool issue(unsigned action,uint32_t seq,const char *id,bool remote,uint32_t revision,uint32_t *receipt){
    if(action==JOB_OPEN && (!reader || !id || strlen(id)!=16))return false;
    if(action==JOB_START && !job_prepared(id))return false;
    bool claim=action==JOB_START || action==JOB_RELEASE || action==JOB_PREHEAT ||
               action==JOB_PRESENT;
    if(claim && !take_store())return false;
    PlanInfo info={0};
    bool dynamic=action==JOB_START && card_plan_details(id,&info);
    if(action==JOB_START && !dynamic && !card_is_plan(id)){release_store();return false;}
    bool wake=false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    // Only a completed SD check can be approved. A Bridge review must also
    // match the current verified bytes, its initiating UI and its revision.
    bool reviewed=action==JOB_START && dynamic && current.source==SOURCE_SCAN &&
        current.phase==JOB_DONE && !current.reason && !current.first_fault &&
        current.layers==info.stats.layers && !memcmp(current.file_id,id,17);
    bool ok=motor_state!=MOTOR_RELEASING && current.seq==seq &&
        (reviewed || job_allowed(current.phase,action));
    if(remote && action==JOB_OPEN)ok=ok && current.source==SOURCE_NONE && current.revision==revision;
    else if(remote && action==JOB_START)
        ok=ok && reviewed && current.revision==revision && review_locked(seq,now) &&
            current.total==info.stats.bytes;
    else if(remote && action==JOB_CLEAR)ok=ok && current.revision==revision && id &&
        (current.source==SOURCE_SCAN || current.source==SOURCE_LOCAL) && !memcmp(current.file_id,id,17);
    else if(remote && action==JOB_PRESENT)ok=ok && current.revision==revision;
    else if(remote)ok=ok && current.source==SOURCE_LOCAL && current.revision==revision &&
        (action==JOB_CANCEL || (current.tuning && !current.reason && !current.first_fault &&
         (action==JOB_PAUSE || action==JOB_RESUME)));
    if(action==JOB_PRESENT)
        ok=ok && current.source==SOURCE_NONE && current.can_present && current.referenced &&
            !current.reason && !current.first_fault && now<present_until;
    if(action==JOB_FEED || action==JOB_RETRACT)
        ok=ok && current.source==SOURCE_FILAMENT && current.tool==TOOL_READY &&
           macro_direction(current.step.op,action==JOB_FEED) && !current.reason && current.left && (uint32_t)(now/1000)-current.tool_ms<700;
    if((is_tool(current.source) || (current.source==SOURCE_LOCAL && !current.tuning)) &&
       (action==JOB_PAUSE || action==JOB_RESUME))ok=false;
    if(ok){
        switch(action){
            case JOB_PRESENT:{
                requested_at=now;present_until=0;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
                    .source=SOURCE_PRESENT,.referenced=true,.bridge=remote,.name="Present print"};
                if(receipt)*receipt=current.seq;
                break;
            }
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
                review_until=0;
                memcpy(selection,id,17);requested_at=now;
                current=(JobView){.phase=JOB_STARTING,.seq=++counter,.source=SOURCE_LOCAL,.bridge=remote,
                    .desired={100,210,0,0},.applied={100,210,0,0},
                    .left=4308,.estimate=4308,.name="Sample_Cube_PLA.gcode",
                    .layers=PLAN_LAYERS,.expected_markers=172,.total=101204,.file_size=3251336};
                if(dynamic){
                    current.dynamic=true;
                    current.finish_z=info.stats.finish_z;
                    current.mesh_profile=info.active;
                    current.z_saved=info.trim;current.z_low=info.zmin;current.z_high=info.zmax;
                    current.layers=info.stats.layers;current.total=info.stats.commands;
                    current.file_size=info.stats.bytes;current.expected_markers=info.stats.markers;
                    current.left=current.estimate=info.stats.seconds;
                    memcpy(current.name,info.name,sizeof(current.name));
                }
                memcpy(current.file_id,id,17);
                break;
            case JOB_OPEN:
                review_until=0;
                memcpy(selection,id,17);
                current=(JobView){.phase=JOB_RUNNING,.seq=++counter,.source=SOURCE_SCAN,.left=UINT32_MAX,.bridge=remote};
                memcpy(current.file_id,id,17);
                wake=true;break;
            case JOB_PAUSE: current.phase=JOB_PAUSING;current.revision++;break;
            case JOB_RESUME:current.phase=JOB_RESUMING;current.revision++;break;
            case JOB_CANCEL:
                if(current.step.op)macro_stopped=true;
                current.phase=JOB_STOPPING;current.revision++;break;
            case JOB_CLEAR:{
                review_until=0;
                bool keep=current.phase==JOB_DONE && current.referenced && current.can_present &&
                    !current.reason && !current.first_fault && now<present_until;
                // A verified Home from the regular command or macro is also
                // a Jog reference. Dismissing never extends the hold.
                Jog verified=keep && current.source==SOURCE_MACRO && current.jog.op==J_HOME?
                    current.jog:(Jog){0};
                current=(JobView){.seq=++counter,.can_present=keep,.referenced=keep,.jog=verified};
                if(!keep)present_until=0;
                break;
            }
        }
    }
    if(ok && receipt)*receipt=current.seq;
    portEXIT_CRITICAL(&lock);
    if(!ok && claim)release_store();
    if(wake)xTaskNotifyGive(reader);
    return ok;
}
bool job_command(unsigned action,uint32_t seq,const char *id){
    return issue(action,seq,id,false,0,NULL);
}
bool job_control(uint32_t seq,uint32_t revision,unsigned action){
    if(action!=JOB_PAUSE && action!=JOB_RESUME && action!=JOB_CANCEL)return false;
    return issue(action,seq,NULL,true,revision,NULL);
}
#include "monitor.h"
#include "jog_job.h"
#include "remote_job.h"
// The UART task consumes one confirmed job request. It cannot survive
// a reconnect, reset or delayed start, and owns the storage lease to close.
bool job_request(JobView *v,char *id){
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=(current.source==SOURCE_LOCAL || is_tool(current.source)) && !job_ended(current.phase);
    if(ok){
        *v=current;
        if(is_tool(current.source))id[0]=0;else memcpy(id,selection,17);
        if(now-requested_at>=3500000 || v->phase!=JOB_STARTING ||
           (v->source==SOURCE_JOG && ((v->jog.op>J_HOME && v->jog.op<=J_MARK) || v->jog.op==J_RECENTER ||
            v->jog.op==J_ADVANCE || (v->jog.op==J_GUIDE && !v->jog.arg)) &&
            (!v->referenced || now>=present_until)))v->reason=WHY_TIMEOUT;
    }
    portEXIT_CRITICAL(&lock);
    return ok;
}
void job_close(JobView v){job_finish(v);release_store();}
bool job_begin_shutdown(uint32_t seq){
    portENTER_CRITICAL(&lock);
    bool ok=current.seq==seq && current.source==SOURCE_LOCAL && current.phase==JOB_RUNNING && current.tuning;
    if(ok){current.tuning=false;current.revision++;}
    portEXIT_CRITICAL(&lock);
    return ok;
}
bool job_progress(JobView v){
    portENTER_CRITICAL(&lock);
    bool ok=v.seq==current.seq && v.source==current.source && !job_ended(current.phase);
    if(ok){
        // An action may have been received during I/O. A sample can never undo it.
        unsigned p=current.phase;
        if(v.source==SOURCE_LOCAL){
            v.desired=current.desired;
            v.z_want=v.tuning?current.z_want:v.z_applied;
            v.revision=current.revision;
            // Consume an armed rule once, just before the new layer starts.
            if(v.tuning && v.layer>current.layer && v.desired.rule &&
               v.layer>v.desired.after){
                if(p==JOB_RUNNING && v.desired.rule==RULE_PAUSE)p=JOB_PAUSING;
                if(v.desired.rule==RULE_FULL_SPEED)v.desired.speed=100;
                if(v.desired.rule==RULE_RESET_TUNE)v.desired=(Tune){100,210,0,RULE_OFF};
                v.desired.rule=RULE_OFF;v.desired.after=0;v.revision++;
            }
            if(v.phase!=current.phase || v.tuning!=current.tuning)v.revision++;
        }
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
    bool record=false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    if(current.seq==v.seq && current.source==v.source){
        if(v.source==SOURCE_JOG){
            jog_finish_locked(v,now);
            portEXIT_CRITICAL(&lock);
            return;
        }
        record=v.source==SOURCE_LOCAL && !job_ended(current.phase);
        if(current.phase==JOB_STOPPING && (v.source==SOURCE_SCAN || (v.step.op && macro_stopped && v.phase==JOB_DONE)))v.phase=JOB_CANCELLED;
        if(current.phase==JOB_STOPPING && v.phase==JOB_DONE &&
           (v.source==SOURCE_LOCAL || v.source==SOURCE_PRESENT))v.phase=JOB_CANCELLED;
        // Arm on possible motor use, including an interrupted move. Neither
        // clearing a result nor browsing the panel renews the deadline.
        if(!job_ended(current.phase)){
            if(v.motor_event==MOTOR_RELEASE_ACK)motor_state=MOTOR_OFF;
            else if(v.motor_event==MOTOR_RELEASE_ERROR)motor_state=MOTOR_UNCERTAIN;
            else if(v.motor_event==MOTOR_USED || motor_state==MOTOR_COUNTING || motor_state==MOTOR_WAIT)
                motor_countdown(now);
        }
        const HeatCheck *off=&v.shutdown.off;
        bool printed=v.source==SOURCE_LOCAL && v.expected_markers && v.markers==v.expected_markers &&
            v.done==v.total && v.layer==v.layers &&
            v.shutdown.attempted && off->sample && !off->checks && !off->target && !off->drive;
        // Only the UART owner can establish or reverify the reference.
        // No particular macro name, slot, Z height or E reset is required.
        bool motion=(v.source==SOURCE_MACRO && !v.off_only && !macro_stopped) || v.source==SOURCE_PRESENT;
        v.can_present=v.referenced && v.phase==JOB_DONE && !job_ended(current.phase) &&
            !v.reason && !v.first_fault && (printed || motion);
        v.referenced=v.can_present;
        present_until=v.can_present?now+(printed?PRESENT_WINDOW_US:HOME_PRESENT_US):0;
        if(v.phase==JOB_DONE){v.left=0;v.percent=100;}
        else v.left=UINT32_MAX;
        v.tuning=false;v.desired=(Tune){0};v.revision=current.revision+1;
        if(v.source==SOURCE_SCAN && v.bridge && v.phase==JOB_DONE && !job_ended(current.phase))
            review_until=now+120000000LL;
        current=v;
    }
    portEXIT_CRITICAL(&lock);
    if(record)card_record_print(&v);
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
        bool claimed=take_store();
        if(!claimed)v.reason=WHY_BUSY;
        else if(!card_scan(selection,&v) && !v.reason)v.reason=WHY_FILE;
        v.phase=v.reason?JOB_ERROR:JOB_DONE;
        job_finish(v);
        if(claimed){
            // A cancellation can race the closing hash or FAT sync. The
            // storage lease prevents any Start until that result is resolved.
            JobView result=job_snapshot();
            if(result.seq!=v.seq || result.phase!=JOB_DONE)card_forget_check();
            release_store();
        }
    }
}
void job_init(void){
    if(xTaskCreate(scan_worker,"filecheck",6144,NULL,3,&reader)!=pdPASS)reader=NULL;
}
