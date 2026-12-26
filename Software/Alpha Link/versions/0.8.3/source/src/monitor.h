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
void monitor_start(void);
PrintView monitor_snapshot(void);
