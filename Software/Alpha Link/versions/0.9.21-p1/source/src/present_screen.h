// Built-in macro. The saved macro bank stays at eight slots.
// The touchscreen requests a fresh position check after confirmation.
static bool present_prompt,present_press;
static bool present_available(void){
    return job.phase==JOB_IDLE && job.source==SOURCE_NONE &&
           job.can_present && job.referenced && !job.reason && !job.first_fault;
}
static bool present_ready(void){
    return present_available() && tools_available();
}
static void present_page(void){
    bool known=present_available(),ok=present_ready();
    Color accent=ok?mint:dim;
    box(8,46,304,53,10,ok?blend(ink,mint,3):tile);
    label(20,79,"Present print",1,ok?white:dim);
    right(274,78,ok?"Ready":"Locked",0,accent);
    if(ok)chev(292,72,1,mint);
    box(8,108,304,125,11,tile);
    if(!known){
        mid(160,137,"Position required",1,amber);
        mid(160,164,"Finish a print or home first.",0,white);
        mid(160,185,"Never home Z over a print.",0,white);
        mid(160,214,"Then return to this page.",0,dim);
    }else{
        mid(160,138,"Below Z90, move to Z90",1,white);
        mid(160,163,"At Z90 or higher, keep Z",0,white);
        mid(160,188,"Then home X and Y only",0,mint);
        mid(160,213,!ok?"Need idle printer / Heater off":
            reading.temp>=4500?"Hot nozzle / Keep clear":"Keep the axes untouched",0,ok && reading.temp<4500?dim:amber);
    }
}
static void present_review(void){
    box(0,0,320,240,0,ink);
    label(15,30,"Present print",2,white);
    box(8,45,304,124,12,tile);
    mid(160,74,"Home X and Y only",1,white);
    mid(160,99,"First move to Z90 if below it.",0,white);
    mid(160,124,"At Z90 or higher, Z stays put.",0,white);
    mid(160,148,"Confirm only if axes are untouched",0,amber);
    box(8,181,146,52,10,blend(ink,ice,3));mid(81,213,"Back",1,ice);
    box(165,181,147,52,10,blend(ink,amber,3));mid(238,213,"Confirm",1,amber);
}
static void present_tap(int x,int y,uint32_t now){
    if(y<181 || y>=233)return;
    if(x>=8 && x<154){present_prompt=present_press=false;return;}
    if(x>=165 && x<312 && present_press && present_ready() && mac_seq==job.seq &&
       (int32_t)(confirm_until-now)>0){
        present_prompt=present_press=false;
        if(job_command(JOB_PRESENT,mac_seq,0))mac_mode=MAC_NONE;
    }
}
