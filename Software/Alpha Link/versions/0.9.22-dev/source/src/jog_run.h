#pragma once
// Referenced moves only. Initial M114 and drained M114 after every
// segment must agree with the stored pose, XYZ step counts and unchanged E.
static bool jog_read(JobView *j,PresentPose *p,bool initial){
    PresentPose q={0};
    if(!present_check(j,P_START,&q))return false;
    Jog a=j->jog;
    if(q.x!=a.x || q.y!=a.y || q.z!=a.z || q.sz!=4u*a.z || (!initial && q.e!=p->e)){
        j->reason=WHY_POSITION;return false;
    }
    *p=q;return true;
}
static bool jog_to(JobView *j,PresentPose *p,int32_t *h,int x,int y,int z,bool slow){
    bool lateral=x!=j->jog.x || y!=j->jog.y;
    if(x<0 || x>8000 || y<0 || y>8000 || z<0 || z>(j->limit_profile==LIMIT_STD90?9000:9800) ||
       (lateral && (z<500 || z!=j->jog.z)) || (z<100 && x>7500)){
        j->reason=WHY_INVALID;return false;
    }
    if(!lateral && z==j->jog.z)return true;
    if(!present_temperature(j,h))return false;
    char line[48];
    if(lateral)snprintf(line,sizeof line,"G1 X%d.%02d Y%d.%02d F1200",x/100,x%100,y/100,y%100);
    else snprintf(line,sizeof line,"G1 Z%d.%02d F%d",z/100,z%100,slow || z<100 || j->jog.z<100?60:300);
    if(cancelled())return false;
    j->motor_event=MOTOR_USED;
    if(!send_line(line) || !send_line("M400")){j->reason=WHY_RESPONSE;return false;}
    j->jog.x=x;j->jog.y=y;j->jog.z=z;
    return jog_read(j,p,false);
}
// Finish a known-point approach slowly. Drain and check each segment before
// continuing. Never lower automatically to contact or to the print offset.
static bool jog_approach(JobView *j,PresentPose *p,int32_t *h,int x,int y,int target){
    int stage=target<100?100:target+50;
    if(j->jog.z>stage && !jog_to(j,p,h,x,y,stage,false))return false;
    return jog_to(j,p,h,x,y,target,true);
}
static void verified_home(JobView *j,int32_t *h){
    PresentPose pose={0};
    if(!present_check(j,P_LIMITS,&pose))return;
    macro_home_motion(j,h);
    if(j->reason || cancelled() || !j->referenced)return;
    j->jog=(Jog){.x=8000,.y=8000,.z=500,.op=J_HOME};
    if(!jog_read(j,&pose,true) || !present_check(j,P_SWITCHES,&pose))j->referenced=false;
}
// One explicit bed-down step before Home. The HC32 has no reported
// Z-max switch. Its logical counters constrain the command and check the
// change, but do not measure physical clearance or establish a reference.
static void lower_unhomed(JobView *j,int32_t *h){
    if(j->referenced || j->guide || j->jog.arg!=100){j->reason=WHY_INVALID;return;}
    PresentPose expected={0};
    if(!present_check(j,P_LIMITS,&expected) || !tool_line(j,"G21") ||
       !present_check(j,P_START,&expected))return;
    unsigned end=j->limit_profile==LIMIT_STD90?90u:98u;
    if(expected.z+100>end*100 || expected.sz+Z_STEPS_MM>end*Z_STEPS_MM){
        j->reason=WHY_INVALID;return;
    }
    if(!present_temperature(j,h))return;
    // Restore absolute mode even on cancellation or a lost ack. Never retry
    // a motion. Drain before checking the exact XYZ counters and unchanged E.
    bool mode=tool_line(j,"G91");
    bool sent=mode && !cancelled();
    if(sent)j->motor_event=MOTOR_USED;
    bool step=sent && send_line("G1 Z1 F60");
    bool restored=send_line("G90");
    bool drained=!sent || send_line("M400");
    if(!restored || !drained || (sent && !step)){j->reason=WHY_RESPONSE;return;}
    if(!step || cancelled())return;
    expected.z+=100;
    expected.sz+=Z_STEPS_MM;
    if(present_check(j,P_POSITION,&expected))present_temperature(j,h);
}
static void jog_run(JobView *j,int32_t *h){
    Jog a=j->jog;
    if((a.op>=J_CLEAR && a.op<J_RECENTER) || a.op==J_SET_A || a.op==J_SET_B || a.op==J_PIN){
        if(!plate_update(a))j->reason=WHY_FILE;
        return;
    }
    if(a.op==J_LOWER){lower_unhomed(j,h);return;}
    if(a.op==J_HOME){verified_home(j,h);return;}
    if(a.op==J_GUIDE && a.arg==1){
        verified_home(j,h);
        if(j->reason || cancelled() || !j->referenced)return;
        a=j->jog;a.op=J_GUIDE;a.arg=1;
    }
    PresentPose pose={0};
    if(!present_check(j,P_LIMITS,&pose))return;
    if(!j->referenced || !jog_read(j,&pose,true)){j->reason=WHY_POSITION;return;}
    // Capture at the verified position, then lift and travel as a
    // single transaction. A failed move never drops the captured reading.
    // Only the destination may approach. The ninth capture finishes lifted.
    if(a.op==J_GUIDE || a.op==J_ADVANCE){
        if(a.op==J_ADVANCE){
            if(!guiding(j->guide) || a.arg!=guide_point(j->guide) ||
               !plate_here(a,a.arg) || cancelled()){j->reason=WHY_INVALID;return;}
            Jog mark=a;mark.op=J_MARK;
            if(!plate_update(mark)){j->reason=WHY_INVALID;return;}
            j->guide++;
        }else j->guide=1;
        a.op=J_POINT;
        if(guiding(j->guide))a.arg=guide_point(j->guide);
        // On the ninth point a.arg still names the current XY, so only
        // the verified clearance lift is requested.
        j->jog.op=J_POINT;j->jog.arg=a.arg;
    }
    if(a.op==J_MARK || a.op==J_RECENTER){
        if(!plate_update(a))j->reason=WHY_INVALID;
        return;
    }
    PlateBank bank=plate_view();
    int point=plate_at(a);
    int x=a.x,y=a.y,z=a.z;
    switch(a.op){
    case J_LEFT:x-=a.arg;break;
    case J_RIGHT:x+=a.arg;break;
    case J_FRONT:y-=a.arg;break;
    case J_BACK:y+=a.arg;break;
    case J_UP:
        z-=a.arg;
        if(a.arg>=100 && z<(int)plate_floor(&bank,point)){j->reason=WHY_INVALID;return;}
        break;
    case J_DOWN:z+=a.arg;break;
    case J_POINT:x=plate_x(a.arg);y=plate_y(a.arg);break;
    case J_APPROACH:{
        int guard=(int)plate_near(&bank,point),target=a.arg?guard:100;
        if(!guard || target<guard || target>=z || z>500){j->reason=WHY_INVALID;return;}
        z=target;
        break;
    }
    default:j->reason=WHY_INVALID;return;
    }
    if(x<0 || x>8000 || y<0 || y>8000 || z<0 || z>9800 ||
       (a.op==J_UP && a.arg>=100 && z<100)){
        j->reason=WHY_INVALID;return;
    }
    if(!tool_line(j,"G21") || !tool_line(j,"G90"))return;
    j->phase=JOB_RUNNING;job_progress(*j);
    if(a.op==J_POINT || (a.op>=J_LEFT && a.op<=J_BACK)){
        int travel=(int)plate_floor(&bank,-1);
        if(travel<500)travel=500;
        if(z<travel){
            if(!jog_to(j,&pose,h,a.x,a.y,travel,false))return;
            z=travel;
        }
        if(!jog_to(j,&pose,h,x,y,z,false))return;
        // One verified transaction on the ESP32. Never descend for free XY
        // jogs, unknown points, the finish lift or extra clearance above Z5.
        if(a.op==J_POINT && j->guide!=GUIDE_DONE && z==500){
            int target=(int)plate_near(&bank,a.arg);
            if(target>0 && target<z && !jog_approach(j,&pose,h,x,y,target))return;
        }
    }else if(a.op==J_APPROACH && a.arg==1){
        if(!jog_approach(j,&pose,h,x,y,z))return;
    }else if(!jog_to(j,&pose,h,x,y,z,false))return;
    if(present_temperature(j,h) && (a.op==J_UP || a.op==J_DOWN))plate_update(j->jog);
}
