#pragma once
// Enter through the same store lease and sequence as macros. There is no FIFO.
static bool jog_valid(unsigned op,unsigned n){
    bool coarse=n==100 || n==500 || n==1000;
    if(op>=J_LEFT && op<=J_BACK)return coarse;
    if(op==J_UP || op==J_DOWN)return coarse || n==1 || n==5 || n==10;
    if(op==J_LOWER)return n==100;
    if(op==J_SET_A || op==J_SET_B)return n>0 && n<19600;
    if(op==J_PIN)return n<=2;
    if(op==J_POINT || op==J_MARK)return n<9;
    if(op>=J_SAVE && op<=J_ENABLE)return n<2;
    if(op==J_APPROACH)return n<=1;
    if(op==J_CLOSER || op==J_FARTHER)return n==1 || n==5 || n==10;
    if(op==J_RECENTER)return n<2;
    if(op==J_GUIDE)return n<=1;
    if(op==J_ADVANCE)return n<9;
    if(op==J_LEAVE || op==J_ZERO)return n==0;
    return (op==J_HOME || op==J_CLEAR || op==J_OFF) && n==0;
}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned n,uint32_t *receipt){
    if(!jog_valid(op,n) || (((op>=J_MARK && op<J_LEAVE) || op==J_SET_A || op==J_SET_B || op==J_PIN) && card_status().state!=SD_READY))return false;
    if(!(cached_profile_op(op)?take_cached_profile():take_store()))return false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool known=current.referenced && current.jog.op && now+1500000<present_until &&
        motor_state==MOTOR_COUNTING && now-motor_sample<MOTOR_FRESH_US;
    // HOME + calibrate is a distinct request. Never silently home if a
    // reference expires between a tap and dispatch.
    bool active=known && guiding(current.guide);
    bool ok=motor_state!=MOTOR_RELEASING && current.phase==JOB_IDLE && current.source==SOURCE_NONE &&
        current.seq==seq && current.revision==rev && (op==J_HOME || op>=J_CLEAR || known) &&
        (op!=J_LOWER || (!known && (!current.jog.op || !current.referenced || now>=present_until))) &&
        (op!=J_MARK || (!active && plate_measured(n,current.jog))) &&
        (op!=J_RECENTER || (known && plate_manual_center(current.jog))) &&
        (op!=J_GUIDE || (!active && (n==1?!known:known))) &&
        (op!=J_ADVANCE || (active && n==guide_point(current.guide) &&
                           guide_measured(current.guide,current.jog))) &&
        (op!=J_LEAVE || active);
    if(ok && op==J_LEAVE){
        current.guide=0;current.seq=++counter;
        if(receipt)*receipt=current.seq;
        portEXIT_CRITICAL(&lock);
        release_store();
        return true;
    }
    if(ok){
        Jog p=known?current.jog:(Jog){0};
        uint8_t guide=active && (op==J_ADVANCE || op==J_UP || op==J_DOWN || op==J_APPROACH)?current.guide:0;
        p.op=op;p.arg=n;p.error=0;
        requested_at=now;
        current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,
            .source=SOURCE_JOG,.jog=p,.guide=guide,.referenced=known,.name="Jog & mesh"};
        if(receipt)*receipt=current.seq;
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();else monitor_wake_jog();
    return ok;
}
// Retain only the verified coordinates. Profile operations never extend a reference.
static void jog_finish_locked(JobView v,int64_t now){
    bool success=v.phase==JOB_DONE && !v.reason && current.phase!=JOB_STOPPING;
    bool moved=v.motor_event==MOTOR_USED;
    if(moved)motor_countdown(now);
    bool keep=v.referenced && success && (moved || now<present_until);
    present_until=keep?(moved?now+HOME_PRESENT_US:present_until):0;
    v.jog.error=success?0:v.reason?v.reason:WHY_POSITION;
    current=(JobView){.seq=++counter,.jog=v.jog,.guide=keep?v.guide:0,.can_present=keep,.referenced=keep};
}
