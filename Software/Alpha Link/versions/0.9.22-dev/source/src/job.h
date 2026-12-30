#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "macros.h"
#include "pla.h"
#include "plate.h"

// A job is identified by its SD record and an ephemeral sequence number.
// Start and resume are distinct. No command or selection survives a reset.
enum JobPhase {
    JOB_IDLE, JOB_STARTING, JOB_HOMING, JOB_HEATING, JOB_RUNNING, JOB_PAUSING, JOB_PAUSED,
    JOB_RESUMING, JOB_STOPPING, JOB_CANCELLED, JOB_DONE, JOB_ERROR
};
enum JobAction { JOB_OPEN, JOB_START, JOB_PAUSE, JOB_RESUME, JOB_CANCEL, JOB_CLEAR,
    JOB_RELEASE, JOB_PREHEAT, JOB_FEED, JOB_RETRACT, JOB_PRESENT };
enum JobReason {
    WHY_OK, WHY_FILE, WHY_UNSUPPORTED, WHY_SIZE, WHY_BUSY, WHY_LOST,
    WHY_RESPONSE, WHY_HOT, WHY_INVALID, WHY_TIMEOUT, WHY_CUT, WHY_HOME, WHY_COLD,
    WHY_LIMITS, WHY_POSITION, WHY_XY
};
enum { LIMIT_UNREAD, LIMIT_DISABLED, LIMIT_GEOMETRY, LIMIT_CHANGED };
enum { SOURCE_NONE, SOURCE_SCAN, SOURCE_LOCAL, SOURCE_MOTORS, SOURCE_FILAMENT, SOURCE_MACRO, SOURCE_PRESENT, SOURCE_JOG };
// Snapshot state describes the last verified command, not a current sensor.
enum MotorState { MOTOR_NONE, MOTOR_COUNTING, MOTOR_WAIT, MOTOR_RELEASING,
                  MOTOR_OFF, MOTOR_UNCERTAIN };
enum MotorEvent { MOTOR_NO_CHANGE, MOTOR_USED, MOTOR_RELEASE_ACK, MOTOR_RELEASE_ERROR };
enum { TOOL_LOCKED, TOOL_READY, TOOL_FEED, TOOL_RETRACT, TOOL_MOVING };
static inline bool is_tool(uint32_t src){
    return src==SOURCE_MOTORS || src==SOURCE_FILAMENT || src==SOURCE_MACRO ||
           src==SOURCE_PRESENT || src==SOURCE_JOG;
}
// Filament service only. Keep the existing entry ceiling independent from
// the movement window. All comparisons use unrounded centi-degrees.
#define TOOL_TARGET_C 205
#define TOOL_STRINGIFY_INNER(x) #x
#define TOOL_STRINGIFY(x) TOOL_STRINGIFY_INNER(x)
#define TOOL_TARGET_TEXT TOOL_STRINGIFY(TOOL_TARGET_C)
enum {
    TOOL_TARGET_CENTI=TOOL_TARGET_C*100, TOOL_START_MAX=20500,
    TOOL_MOVE_MIN=20000, TOOL_MOVE_MAX=21000,
    HOTEND_TRIP_CENTI_C=22000 // sampled fault threshold for both printing and manual service
};
_Static_assert(TOOL_MOVE_MIN < TOOL_TARGET_CENTI && TOOL_TARGET_CENTI < TOOL_MOVE_MAX &&
               TOOL_MOVE_MAX < HOTEND_TRIP_CENTI_C,"filament temperature bounds");
static inline bool tools_idle(int32_t temp,int32_t target,int32_t drive){
    return temp>=500 && temp<HOTEND_TRIP_CENTI_C && !target && !drive;
}
static inline bool tool_move_temp(int32_t temp){
    return temp>=TOOL_MOVE_MIN && temp<=TOOL_MOVE_MAX;
}
static inline bool tools_hot(int32_t temp,int32_t target){
    return target==TOOL_TARGET_CENTI && tool_move_temp(temp);
}
enum { WARN_ZERO=1, WARN_LIMITS=2, WARN_TEMP=4 };
// Monotonic uptime in ms, modulo 2^32. Age bounds local query time only.
enum HeatChecks {
    HEAT_LOW=1, HEAT_LIMIT=2, HEAT_TARGET=4, HEAT_DRIVE=8,
    HEAT_DROP=16, HEAT_MISSING=32, HEAT_STALE=64, OFF_NO_ACK=128
};
typedef struct {
    uint32_t checks,sample,at_ms,age_us;
    int32_t temp,target,drive;
} HeatCheck;
typedef struct {
    uint32_t request_ms,ack_ms,attempted;
    HeatCheck prior,off;
    // off always holds the decisive sample. Earlier observations survive.
    uint32_t rechecks;
    HeatCheck initial,intermediate;
} Shutdown;
// Settings live only for the current physically started SD job. No UART strings.
enum { RULE_OFF, RULE_PAUSE, RULE_FULL_SPEED, RULE_RESET_TUNE };
enum { PLAN_LAYERS=150, TUNE_SPEED_MIN=50, TUNE_TEMP_MIN=205, TUNE_TEMP_MAX=210 };
typedef struct {uint16_t speed,nozzle,after,rule;} Tune;
static inline bool tune_valid_for(Tune t,unsigned layer,unsigned layers){
    return t.speed>=TUNE_SPEED_MIN && t.speed<=100 && !(t.speed%5) &&
        t.nozzle>=TUNE_TEMP_MIN && t.nozzle<=TUNE_TEMP_MAX &&
        (t.rule==RULE_OFF?!t.after:(t.rule<=RULE_RESET_TUNE && t.after>=1 &&
         t.after>=layer && t.after<layers));
}
typedef struct {
    uint32_t phase, seq, elapsed, left, percent, done, total, reason;
    uint32_t revision,layer,bytes,wall;
    char file_id[17];
    Tune desired,applied;
    // Hundredths of a mm. A live edit belongs only to this SD job.
    int16_t z_want,z_applied,z_low,z_high,z_saved;
    bool tuning,bridge,dynamic,off_only;
    uint8_t mesh_profile,guide,pause_left;
    uint32_t source, estimate, flags, markers;
    uint32_t first_fault, plan_line;
    uint32_t tool,tool_ms,tool_mm;
    uint16_t present_left; // seconds left on the UART-verified position reference
    uint16_t motor_left; // whole seconds remaining, rounded up
    uint8_t motor_state,motor_event;
    bool can_present;
    bool referenced; // UART owner verified the axis reference during this operation.
    uint8_t limit_profile,limit_issue; // M211 evidence for this job only
    MacroStep step;
    char name[72];
    uint32_t layers, file_size, expected_markers, check_error, finish_z, filament;
    Jog jog;
    Shutdown shutdown;
} JobView;
JobView job_snapshot(void);
bool job_review_ready(uint32_t seq);
typedef struct {uint32_t code,slot,step,revision,crc;} BridgeCommand;
bool job_heater_off(uint32_t seq,uint32_t revision,bool bridge,uint32_t *receipt);
bool job_bridge(uint32_t seq,uint32_t revision,BridgeCommand cmd,const MacroBank *bank,int32_t temp,uint32_t *accepted);
bool job_macro(uint32_t seq,const MacroBank *snapshot,unsigned slot,unsigned index);
bool job_command(unsigned action, uint32_t seq, const char *id);
static inline bool live_z_ready(const JobView *j){
    return j->source==SOURCE_LOCAL && j->phase==JOB_RUNNING && j->dynamic &&
        j->tuning && j->filament && !j->reason && !j->first_fault &&
        j->z_want==j->z_applied;
}
bool job_z(uint32_t seq,uint32_t revision,int delta);
bool job_tune(uint32_t seq,uint32_t revision,Tune value);
bool job_control(uint32_t seq,uint32_t revision,unsigned action);
bool ui_job(JobView v);
void job_init(void);
bool job_check_present(bool live_idle);
bool job_motor_claim(void);
void job_motor_result(bool attempted,bool confirmed);
bool job_progress(JobView v);
bool job_begin_shutdown(uint32_t seq);
void job_finish(JobView v);
bool job_request(JobView *v,char *id);
void job_close(JobView v);
bool job_prepared(const char *id);
bool job_scan_wait(JobView *v);
static inline bool job_ended(unsigned p){
    return p==JOB_DONE || p==JOB_CANCELLED || p==JOB_ERROR;
}
static inline bool job_allowed(unsigned p,unsigned action){
    switch(action){
        case JOB_PRESENT:case JOB_RELEASE:case JOB_PREHEAT:
        case JOB_START:case JOB_OPEN:return p==JOB_IDLE;
        case JOB_FEED:case JOB_RETRACT:
        case JOB_PAUSE:return p==JOB_RUNNING;
        case JOB_RESUME:return p==JOB_PAUSED;
        case JOB_CANCEL:return p>=JOB_STARTING && p<=JOB_RESUMING;
        case JOB_CLEAR:return job_ended(p);
        default:return false;
    }
}
