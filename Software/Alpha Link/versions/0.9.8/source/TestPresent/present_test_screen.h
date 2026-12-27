// This built-in test never enters the editable bank. Both taps must be
// made during one fresh idle session. No auto-start following cooldown.
static bool test_bed_clear,test_press;
static bool test_ready(void){
    return job.phase==JOB_IDLE && job.source==SOURCE_NONE && !job.reason &&
           tools_available() && reading.temp<4500;
}
static void test_review(void){
    bool ok=test_ready();
    label(14,29,"Test Present",2,white);
    right(305,27,"Cold test",0,ice);
    box(8,43,304,76,11,tile);
    mid(160,65,"Home XYZ, then move to Z35",0,white);
    mid(160,87,"Position XY, lift to Z90, home XY",0,white);
    mid(160,108,!tools_available()?"Wait for live idle printer":!ok?
        "Cool below 45 C":"Remove the print. Keep clear.",0,amber);
    Color c=!ok?dim:test_bed_clear?mint:ice;
    box(8,126,304,46,10,blend(ink,c,2));
    box(22,139,20,20,4,c);box(24,141,16,16,3,ink);
    if(test_bed_clear)check(32,149,mint);
    label(55,155,"Bed is empty",1,c);
    box(8,181,146,52,10,blend(ink,ice,3));mid(81,213,"Back",1,ice);
    bool enabled=ok && test_bed_clear;
    box(165,181,147,52,10,enabled?blend(ink,amber,3):tile);
    mid(238,213,enabled?"Run test":"Locked",1,enabled?amber:dim);
}
static void test_tap(int x,int y,uint32_t now){
    if(x>=8 && x<154 && y>=181 && y<233){
        mac_mode=MAC_LIST;test_bed_clear=test_press=false;return;
    }
    if(!test_ready() || job.seq!=mac_seq || (int32_t)(confirm_until-now)<=0)return;
    if(y>=126 && y<172 && x>=8 && x<312){
        test_bed_clear=!test_bed_clear;
        test_press=false;
        confirm_until=now+20000;
        return;
    }
    if(x>=165 && x<312 && y>=181 && y<233 && test_press && test_bed_clear){
        test_bed_clear=test_press=false;
        mac_mode=job_command(JOB_PRESENT_TEST,job.seq,0)?MAC_NONE:MAC_LIST;
    }
}
