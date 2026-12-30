// Built-in macro. The saved macro bank stays at eight slots.
// The touchscreen requests a fresh position check at execution.
static bool present_press;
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
    box(8,58,304,53,10,ok?blend(ink,mint,3):tile);
    label(20,91,"Present print",1,ok?white:dim);
    right(274,90,ok?"Ready":"Locked",0,accent);
    if(ok)chev(292,84,1,mint);
    box(8,117,304,116,11,tile);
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
