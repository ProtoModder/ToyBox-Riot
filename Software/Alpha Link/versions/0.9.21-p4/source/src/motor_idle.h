#pragma once
// Invoked only by watch(), never from the panel, bridge or a timer task.
// A failed preflight restarts the idle wait. An ambiguous M84 response
// leaves the panel showing an unconfirmed release, without another M84.
static void motor_idle_release(void){
    if(!job_motor_claim())return;
    int32_t h[3]={0},clock[3]={0};
    bool ready=query(115,h)==1 && query(27,h)==1 &&
        send_line_mode("M400",true) && query(105,h)==1 &&
        tools_idle(h[0],h[1],h[2]) && query(31,clock)==1 && !clock[0] &&
        query(27,h)==1;
    bool ok=ready && send_line_mode("M84",true);
    job_motor_result(ready,ok);
}
