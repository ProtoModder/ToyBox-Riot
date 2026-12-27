#pragma once
// Fixed, cold, empty-bed test. Keep the initial XYZ home entirely out of the
// real post-print path. No extrusion, heater request, saved job or auto-run.
static void test_present(JobView *j,int32_t *h){
    static const char *const setup[]={
        "G1 Z5 F300","G1 Z10 F300","G1 Z15 F300","G1 Z20 F300",
        "G1 Z25 F300","G1 Z30 F300","G1 Z35 F300"};
    _Static_assert(sizeof(setup)/sizeof(*setup)*PRESENT_STEP==PRESENT_START_Z,
                   "Test must reach the verified print's final Z");
    if(j->source!=SOURCE_PRESENT_TEST || j->step.op || j->phase!=JOB_STARTING){
        j->reason=WHY_INVALID;return;
    }
    if(!cold(h)){j->reason=WHY_COLD;return;}
    // Fail before any axis moves if the controller cannot confirm Z90.
    if(!present_check(j,P_LIMITS,0,false) || !present_temperature(j,h))return;
    j->phase=JOB_HOMING;job_progress(*j);
    if(cancelled() || !tool_line(j,"G21") || cancelled() || !tool_line(j,"G90") ||
       cancelled() || !tool_line(j,"M82") || cancelled())return;
    if(!send_line("G28")){j->reason=WHY_HOME;return;}
    if(!send_line("M400")){j->reason=WHY_RESPONSE;return;}
    // The verified print ends with E reset. G92 changes the coordinate only.
    if(cancelled() || !tool_line(j,"G92 E0") ||
       !present_check(j,P_TEST_HOME,0,true) || !present_check(j,P_TEST_STOPS,0,true))return;

    j->phase=JOB_RUNNING;job_progress(*j);
    for(unsigned i=0;i<sizeof(setup)/sizeof(*setup);i++){
        if(!present_temperature(j,h))return;
        if(!send_line(setup[i]) || !send_line("M400")){j->reason=WHY_RESPONSE;return;}
        unsigned z=(i+1)*PRESENT_STEP;
        if(!present_check(j,P_TEST_HOME,z,true))return;
        if(i==0 && !present_check(j,P_SWITCHES,0,true))return;
        j->done=z;job_progress(*j);
    }
    if(!present_check(j,P_SWITCHES,0,true) || !present_temperature(j,h))return;
    if(!send_line("G1 X35.272 Y29.467 F1200") || !send_line("M400")){
        j->reason=WHY_RESPONSE;return;
    }
    if(!present_temperature(j,h))return;
    // Same M211, M114, M119, Z35-to-Z90 and XY-only home as a finished print.
    present_print(j,h);
}
