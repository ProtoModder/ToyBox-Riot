// Service steps cannot confirm file reviews or operate the filament controls.
// The next step requires a fresh confirmation and the same on-card record.
static BridgeCommand last_bridge;
// A single purpose idle recovery. No saved macro may continue from it.
bool job_heater_off(uint32_t seq,uint32_t revision,bool bridge,uint32_t *receipt){
    if(!take_store())return false;
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=current.phase==JOB_IDLE && current.source==SOURCE_NONE &&
        current.seq==seq && current.revision==revision && !current.reason &&
        !current.first_fault && motor_state!=MOTOR_RELEASING;
    if(ok){
        requested_at=now;macro_stopped=false;last_bridge=(BridgeCommand){0};
        current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,.bridge=bridge,
            .source=SOURCE_MACRO,.off_only=true,.step={.op=MC_COOL},.name="Heater off"};
        if(receipt)*receipt=current.seq;
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();
    else monitor_wake_jog();
    return ok;
}
bool job_bridge(uint32_t seq,uint32_t revision,BridgeCommand cmd,const MacroBank *bank,
                int32_t temp,uint32_t *accepted){
    // No automatic continuation after checking. Review decisions have to
    // match the exact session and file, including under the final job lock.
    if(cmd.code==15 || cmd.code==16 || cmd.code==17){
        static const char hex[]="0123456789abcdef";
        char id[17]={0};
        for(unsigned i=0;i<16;i++)id[i]=hex[((i<8?cmd.slot:cmd.step)>>(28-4*(i%8)))&15];
        if(cmd.code==17)return issue(JOB_CLEAR,seq,id,true,revision,accepted);
        char name[192];
        if(card_status().state!=SD_READY || !card_filename(id,name) || memcmp(name,id,16))return false;
        if(cmd.code==16){
            if(!job_review_ready(seq) || temp<500 || temp>=HOTEND_TRIP_CENTI_C)return false;
            return issue(JOB_START,seq,id,true,revision,accepted);
        }
        return issue(JOB_OPEN,seq,id,true,revision,accepted);
    }
    // Reuse the touchscreen admission and motion path, including the locked
    // deadline check under the same mutex. Never substitute Home all.
    if(cmd.code==14)return job_heater_off(seq,revision,true,accepted);
    if(cmd.code==13)return job_jog(seq,revision,cmd.slot,cmd.step,accepted);
    if(cmd.code==12){
        if(temp<500 || temp>=HOTEND_TRIP_CENTI_C)return false;
        return issue(JOB_PRESENT,seq,NULL,true,revision,accepted);
    }
    if(cmd.code==10 || cmd.code==11){
        JobView v=job_snapshot();
        if(!v.bridge || v.seq!=seq || v.revision!=revision ||
           (cmd.code==10 ? v.phase!=JOB_DONE : !job_allowed(v.phase,JOB_CANCEL)))return false;
        *accepted=seq;
        return job_command(cmd.code==10?JOB_CLEAR:JOB_CANCEL,seq,NULL);
    }
    MacroStep step={0};
    const char *label;
    bool next=false;
    if(cmd.code==9){
        if(!bank || !macro_valid(bank) || bank->revision!=cmd.revision || bank->crc!=cmd.crc ||
           cmd.slot>=bank->count || cmd.step>=bank->items[cmd.slot].count)return false;
        const Macro *m=&bank->items[cmd.slot];
        step=m->steps[cmd.step];label=m->name;next=cmd.step!=0;
    }else{
        if(cmd.code!=MC_HOME && cmd.code!=MC_RELEASE && cmd.code!=MC_COOL)return false;
        step.op=cmd.code;
        label=step.op==MC_HOME?"Home all":step.op==MC_RELEASE?"Motors off":"Cooldown";
    }
    if(!macro_step_valid(step) || temp<500 || temp>=HOTEND_TRIP_CENTI_C ||
       (macro_heat(step.op) && temp>TOOL_START_MAX) ||
       !take_store())return false;
    if(cmd.code==9 && !macro_matches(cmd.revision,cmd.crc)){release_store();return false;}
    int64_t now=esp_timer_get_time();
    portENTER_CRITICAL(&lock);
    bool ok=motor_state!=MOTOR_RELEASING && current.seq==seq && current.revision==revision &&
        (next?(current.bridge && current.phase==JOB_DONE && !current.reason && !current.first_fault &&
            last_bridge.code==9 && last_bridge.slot==cmd.slot && last_bridge.step+1==cmd.step &&
            last_bridge.revision==cmd.revision && last_bridge.crc==cmd.crc)
         :(current.phase==JOB_IDLE && current.source==SOURCE_NONE));
    if(ok){
        requested_at=now;macro_stopped=false;last_bridge=cmd;
        current=(JobView){.phase=JOB_STARTING,.seq=++counter,.left=UINT32_MAX,.bridge=true,
            .source=macro_heat(step.op)?SOURCE_FILAMENT:SOURCE_MACRO,.step=step};
        strcpy(current.name,label); // fixed labels or a validated ALM1 name (19 bytes maximum)
        *accepted=current.seq;
    }
    portEXIT_CRITICAL(&lock);
    if(!ok)release_store();
    return ok;
}
