#pragma once
#include <stdint.h>

// UI and API get a copy of the latest complete exchange. Values are in
// hundredths of a degree Celsius and elapsed seconds, never time since boot.
enum { MON_WAIT, MON_LIVE, MON_LOST, MON_FAULT, MON_TEMP };
typedef struct {
    uint32_t state;
    int32_t temp,target,drive;
    uint32_t seconds,samples,stack;
} PrintView;
// Captured only by the UART owner, separate from the live C/Rust snapshot.
enum { HOME_BYTES=512, HOME_LINES=16 };
typedef struct {
    const char *result;
    uint32_t job_seq, start_ms, elapsed_ms, received, lines, busy;
    int written, event, pending, rx_high, tx_high, idle_pending;
    uint32_t line_ms[HOME_LINES];
    uint8_t raw[HOME_BYTES];
    uint8_t reported, acknowledged;
} HomeTrace;
void monitor_homing(HomeTrace *out);
int monitor_console(unsigned code,uint32_t seq,char *out);
void monitor_start(void);
void monitor_wake_jog(void);
PrintView monitor_snapshot(void);
