#pragma once
#include <stdbool.h>
#include <stdint.h>

// A job is identified by its SD record and an ephemeral sequence number.
// Start and resume are distinct. No command or selection survives a reset.
enum JobPhase {
    JOB_IDLE, JOB_STARTING, JOB_HOMING, JOB_HEATING, JOB_RUNNING, JOB_PAUSING, JOB_PAUSED,
    JOB_RESUMING, JOB_STOPPING, JOB_CANCELLED, JOB_DONE, JOB_ERROR
};
enum JobAction { JOB_OPEN, JOB_START, JOB_PAUSE, JOB_RESUME, JOB_CANCEL, JOB_CLEAR };
enum JobReason {
    WHY_OK, WHY_FILE, WHY_UNSUPPORTED, WHY_SIZE, WHY_BUSY, WHY_LOST,
    WHY_RESPONSE, WHY_HOT, WHY_INVALID, WHY_TIMEOUT, WHY_CUT, WHY_HOME, WHY_COLD
};
enum { SOURCE_NONE, SOURCE_SCAN, SOURCE_LOCAL };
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
typedef struct {
    uint32_t phase, seq, elapsed, left, percent, done, total, reason;
    uint32_t source, estimate, flags, markers;
    uint32_t first_fault, plan_line;
    char name[72];
    Shutdown shutdown;
} JobView;
JobView job_snapshot(void);
bool job_command(unsigned action, uint32_t seq, const char *id);
bool ui_job(JobView v);
void job_init(void);
bool job_progress(JobView v);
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
        case JOB_START:case JOB_OPEN:return p==JOB_IDLE;
        case JOB_PAUSE:return p==JOB_RUNNING;
        case JOB_RESUME:return p==JOB_PAUSED;
        case JOB_CANCEL:return p>=JOB_STARTING && p<=JOB_RESUMING;
        case JOB_CLEAR:return job_ended(p);
        default:return false;
    }
}
