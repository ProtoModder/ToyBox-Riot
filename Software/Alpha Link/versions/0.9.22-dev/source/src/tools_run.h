#pragma once
// Runs only in the UART owner's task. The panel can request one fixed
// action at a time. Only the owner sends commands or verifies heater-off.
enum { TOOL_PREHEAT_US=180000000, TOOL_SESSION_US=60000000 };

static bool tool_line(JobView *j,const char *line){
    if(send_line_mode(line,true))return true;
    j->reason=WHY_RESPONSE;
    return false;
}
static bool tool_move(JobView *j,Run *a,bool feed,int64_t until,bool *reset){
    // The same absolute E mode as the cube. Require an actual E=0 report
    // before using absolute distances. One short move can be in flight.
    static const char *const forward[]={
        "G1 E1 F120","G1 E2 F120","G1 E3 F120","G1 E4 F120","G1 E5 F120"};
    static const char *const reverse[]={
        "G1 E-1 F120","G1 E-2 F120","G1 E-3 F120","G1 E-4 F120","G1 E-5 F120"};
    j->tool_mm=0;
    unsigned amount=j->step.op?j->step.mm:5;
    if(!amount || amount>5 || !macro_direction(j->step.op,feed)){j->reason=WHY_INVALID;return false;}
    for(unsigned i=0;i<amount;i++){
        if(cancelled() || esp_timer_get_time()>=until)return false;
        int32_t t;
        if(!read_heat(j,a,&t))return false;
        if(!tool_move_temp(t)){
            // Drop the remainder of this tap. Never auto-resume a partial move.
            if(*reset && !tool_line(j,"G92 E0"))return false;
            *reset=false;
            j->tool=TOOL_LOCKED;
            job_progress(*j);
            return true;
        }
        if(cancelled() || esp_timer_get_time()>=until)return false;
        *reset=true;
        j->motor_event=MOTOR_USED;
        if(!tool_line(j,feed?forward[i]:reverse[i]) || !tool_line(j,"M400"))return false;
        j->done++;j->tool_mm++;
    }
    if(cancelled())return false;
    if(!tool_line(j,"G92 E0"))return false;
    *reset=false;
    return true;
}
static void tool_session(JobView *j,Run *a,bool *reset){
    if(cancelled() || !tool_line(j,"G21") || cancelled() || !tool_line(j,"M82") ||
       cancelled() || !tool_line(j,"G92 E0") || cancelled())return;
    a->heating=true;
    if(!tool_line(j,"M104 S" TOOL_TARGET_TEXT))return;
    j->phase=JOB_HEATING;
    job_progress(*j);
    int32_t first=-1;
    int64_t since=esp_timer_get_time(),until=0;
    unsigned stable=0;
    while(!cancelled()){
        int32_t t;
        if(!read_heat(j,a,&t))return;
        int64_t now=esp_timer_get_time();
        if(first<0)first=t;
        if(!until && (now-since>=TOOL_PREHEAT_US ||
           (now-since>20000000 && first<19500 && t<first+400))){
            j->reason=WHY_TIMEOUT;return;
        }
        bool in_range=tool_move_temp(t); // read_heat already checked the actual target.
        if(!in_range)stable=0;
        else if(stable<4)stable++;
        if(!until && stable==4){
            until=now+(j->step.op?(int64_t)j->step.seconds*1000000:TOOL_SESSION_US);
            a->hot=true;
            j->phase=JOB_RUNNING;
        }
        if(until && now>=until)return;
        j->elapsed=(uint32_t)((now-a->begin)/1000000);
        j->left=until?(uint32_t)((until-now+999999)/1000000):UINT32_MAX;
        JobView input=job_snapshot();
        if(input.seq!=j->seq || input.phase==JOB_STOPPING)return;
        bool ready=j->step.op!=MC_PREHEAT && until && stable==4 && until-now>=4000000;
        if(ready && (input.tool==TOOL_FEED || input.tool==TOOL_RETRACT)){
            bool fresh=(uint32_t)(now/1000)-input.tool_ms<700;
            j->tool=TOOL_MOVING;
            job_progress(*j);
            if(fresh && !cancelled() && !tool_move(j,a,input.tool==TOOL_FEED,until,reset))return;
            if(j->tool==TOOL_LOCKED)stable=0;
            continue;
        }
        j->tool=ready?TOOL_READY:TOOL_LOCKED;
        j->tool_ms=(uint32_t)(now/1000);
        job_progress(*j);
        wait_ms(until?140:360);
    }
}

static void macro_home_motion(JobView *j,int32_t *h){
    if(!heater_off(h)){j->reason=WHY_COLD;return;}
    j->phase=JOB_HOMING;job_progress(*j);
    if(cancelled() || !tool_line(j,"G21") || cancelled() || !tool_line(j,"G90") ||
       cancelled() || !tool_line(j,"M82") || cancelled())return;
    j->motor_event=MOTOR_USED;
    if(!send_line("G28")){j->reason=WHY_HOME;return;}
    if(!send_line("M400")){j->reason=WHY_RESPONSE;return;}
    // Both Home all and Park end at absolute Z5. G90 and the accepted
    // XYZ home report establish the reference before this single lift.
    if(cancelled())return;
    if(query(105,h)!=1 || !heater_off(h)){j->reason=WHY_COLD;return;}
    if(cancelled())return;
    if(!send_line("G1 Z5 F300") || !send_line("M400"))j->reason=WHY_RESPONSE;
    else if(!cancelled()){j->done=5;j->referenced=true;}
}
#include "present_run.h"
// Accepted controller reports allow at least 90 mm of Z travel. PLA v1
// caps logical Z at 80.4. The Rust reader limits corrected Z to 85 mm,
// leaving room for a 2 mm pause lift and a 5 mm final lift.
static bool print_limits(JobView *j){
    PresentPose pose={0};
    return present_check(j,P_LIMITS,&pose);
}
#include <stdio.h>
// A single UART owner holds this pose only between a pause and its resume.
// Restore the actual drained step count, including fractional Z hops.
// Never enter relative positioning on a profile job.
static PresentPose before_pause;
static bool pause_position(JobView *j,Run *a,bool restore){
    PresentPose pose={0};
    if(!present_check(j,P_LIMITS,&pose) || !present_check(j,P_START,&pose))return false;
    if(!restore){
        if(!pose.sz || pose.sz>85*Z_STEPS_MM){j->reason=WHY_POSITION;return false;}
        before_pause=pose;
    }
    PresentPose lifted=before_pause;
    lifted.z+=200;lifted.sz+=2*Z_STEPS_MM;
    if(restore && !present_matches(&pose,&lifted)){j->reason=WHY_POSITION;return false;}
    PresentPose expected=restore?before_pause:lifted;
    if(!expected.sz || expected.sz>87*Z_STEPS_MM){j->reason=WHY_POSITION;return false;}
    int32_t t;
    if(!read_heat(j,a,&t) || cancelled())return false;
    if(restore && (t<20500 || t>21500)){j->reason=WHY_HOT;return false;}
    char line[32];
    unsigned steps=expected.sz;
    int len=snprintf(line,sizeof(line),"G1 Z%u.%05u F300",steps/Z_STEPS_MM,(steps%Z_STEPS_MM)*250u);
    return len>0 && len<(int)sizeof(line) && pause_command(j,"G90") &&
        pause_command(j,"M82") && pause_command(j,line) && pause_command(j,"M400") &&
        present_check(j,P_POSITION,&expected) && read_heat(j,a,&t) && !cancelled();
}
static bool confirm_finish(JobView *j){
    PresentPose actual={0};
    if(!present_check(j,P_LIMITS,&actual) || !present_check(j,P_START,&actual))return false;
    // The reader emits ceil(final logical Z + highest map correction) + 5.
    if(actual.e || j->finish_z<6 || j->finish_z>90 || actual.sz!=j->finish_z*Z_STEPS_MM){
        j->reason=WHY_POSITION;return false;
    }
    return !cancelled();
}
#include "jog_run.h"
// Called by the UART owner only, after fresh M105 and M31 responses.
static inline bool controller_ready(const JobView *j,int clock_status,int seconds,const int32_t h[3]){
    if(clock_status!=1 || seconds || j->reason || j->first_fault)return false;
    if(!j->off_only)return heater_off(h);
    return j->source==SOURCE_MACRO && j->step.op==MC_COOL &&
           h[0]>=500 && h[0]<HOTEND_TRIP_CENTI_C;
}
static void run_tool(JobView j){
    Run a={.begin=esp_timer_get_time(),.filament=j.source==SOURCE_FILAMENT};
    int32_t h[3]={0};
    bool reset=false;
    if(j.off_only){
        if(j.source!=SOURCE_MACRO || j.step.op!=MC_COOL)j.reason=WHY_INVALID;
        else if(!cancelled())shutdown_heat(&j,&a);
    }else if((j.step.op && (!macro_step_valid(j.step) || macro_heat(j.step.op)!=a.filament)) ||
       (j.source==SOURCE_MACRO && !j.step.op)){
        j.reason=WHY_INVALID;
    }else if(j.source==SOURCE_JOG && cached_profile_op(j.jog.op)){
        // Admission and fresh idle M105/M31 already passed. No motor,
        // heater or SD job commands are needed to select an in-memory map.
        if(!cancelled() && !plate_update(j.jog))j.reason=WHY_FILE;
    }else if(query(115,h)!=1 || query(27,h)!=1 || !tool_line(&j,"M400") ||
       query(105,h)!=1 || !tools_idle(h[0],h[1],h[2]) || (a.filament && h[0]>TOOL_START_MAX)){
        if(!j.reason)j.reason=WHY_COLD;
    }else if(!cancelled()){
        if(j.source==SOURCE_JOG)jog_run(&j,h);
        else if(j.source==SOURCE_PRESENT)present_print(&j,h);
        else if(a.filament)tool_session(&j,&a,&reset);
        else if(j.source==SOURCE_MOTORS || j.step.op==MC_RELEASE){
            j.motor_event=tool_line(&j,"M84")?MOTOR_RELEASE_ACK:MOTOR_RELEASE_ERROR;
        }
        else if(j.step.op==MC_COOL)shutdown_heat(&j,&a);
        else if(j.step.op==MC_HOME || j.step.op==MC_PARK)verified_home(&j,h);
        else j.reason=WHY_INVALID;
    }
    bool stop=cancelled();
    j.first_fault=j.reason;
    j.tool=TOOL_LOCKED;
    if(a.heating){
        j.phase=JOB_STOPPING;
        job_progress(j);
        shutdown_heat(&j,&a);
    }
    // On an interrupted step, heat-off takes precedence over zeroing E.
    if(reset && !j.reason)tool_line(&j,"G92 E0");
    if(!j.first_fault)j.first_fault=j.reason;
    j.phase=j.reason?JOB_ERROR:stop?JOB_CANCELLED:JOB_DONE;
    job_close(j);
}
