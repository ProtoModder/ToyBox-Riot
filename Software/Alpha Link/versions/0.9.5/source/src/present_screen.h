// Only the completed job can authorize this one-shot panel action.
static bool present_prompt,present_press;
static bool present_available(void){
    return job.phase==JOB_DONE && job.can_present && !job.reason && !job.first_fault &&
        ((job.source==SOURCE_LOCAL && !job.home_origin) ||
         (job.source==SOURCE_MACRO && job.home_origin && job.step.op==MC_HOME && job.done==5));
}
static bool present_ready(void){
    return present_available() && tools_available() && reading.temp<4500;
}
static void present_buttons(void){
    box(8,188,117,45,11,blend(ink,ice,3));mid(66,217,"Dismiss",1,ice);
    bool ready=present_ready();
    box(132,188,180,45,11,ready?blend(ink,mint,3):tile);
    if(ready)mid(222,217,"Present print",1,mint);
    else mid(222,216,tools_available()?"Cool below 45 C":"Checking printer",0,dim);
}
static void present_review(void){
    box(0,0,320,240,0,ink);
    label(15,30,"Present print",2,white);
    box(8,45,304,124,12,tile);
    mid(160,74,job.home_origin?"Z5 to Z90, then home XY":"Z35 to Z90, then home XY",1,white);
    mid(160,99,"Z will not home. Keep clear.",0,white);
    mid(160,124,job.home_origin?"Empty bed only":"Leave the print in place",0,amber);
    mid(160,148,"Confirm only if axes are untouched",0,amber);
    box(8,181,146,52,10,blend(ink,ice,3));mid(81,213,"Back",1,ice);
    box(165,181,147,52,10,blend(ink,amber,3));mid(238,213,"Confirm",1,amber);
}
static void present_tap(int x,int y,uint32_t now){
    if(present_prompt){
        if(y<181 || y>=233)return;
        if(x>=8 && x<154){present_prompt=present_press=false;return;}
        if(x>=165 && x<312 && present_press && present_ready() &&
           (int32_t)(confirm_until-now)>0){
            present_prompt=present_press=false;
            job_command(JOB_PRESENT,job.seq,0);
        }
        return;
    }
    if(y<188 || y>=233)return;
    if(x>=8 && x<125)job_command(JOB_CLEAR,job.seq,0);
    else if(x>=132 && x<312 && present_ready()){
        present_prompt=true;present_press=false;confirm_until=now+20000;
    }
}
