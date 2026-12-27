#define main regular_ui
#include "../Print/testui.c"
#undef main
static void pages(int k){
    click(116,20);assert(mac_mode==MAC_LIST && mac_page==0);
    if(k==1)dump("first.raw");else screen();
    click(145,18);assert(mac_page==0 && mac_mode==MAC_LIST && !present_prompt);
    click(260,21);assert(mac_page==4);
    if(k==1)dump("second.raw");else screen();
    click(260,21);assert(mac_page==8 && !present_prompt);
}
int main(void){
    preview();sdConnected=1;macro_defaults(&fixture);
    for(int k=0;k<ALPHA_THEME_COUNT;k++){
        ui.screen=PRINT_STATUS;choose_theme(k);action=-1;mac_mode=MAC_NONE;
        JobView v={.seq=100,.phase=JOB_DONE,.source=SOURCE_MACRO,.step={.op=MC_HOME},
            .can_present=true,.referenced=true,.done=5,.percent=100};
        ui_job(v);ui_readings((PrintView){.state=MON_LIVE,.temp=2300,.samples=reading.samples+1});
        assert(!present_available() && !present_prompt);
        if(k==1)dump("home-done.raw");else screen();
        click(221,210);assert(action==JOB_CLEAR && !present_prompt);action=-1;
        v=(JobView){.seq=101,.can_present=true,.referenced=true};ui_job(v);
        pages(k);
        if(k==1)dump("page-three.raw");else screen();
        click(123,130);click(125,211);assert(!present_prompt && action==-1);
        click(124,71);assert(present_prompt && action==-1);
        if(k==1)dump("home-confirm.raw");else screen();
        click(222,210);assert(action==-1);
        click(80,210);assert(!present_prompt && action==-1 && mac_page==8);
        click(120,70);ms+=1100;v.can_present=false;ui_job(v);
        assert(!present_prompt && !present_available() && action==-1);
        if(k==1)dump("page-locked.raw");else screen();
        click(120,70);click(212,210);assert(!present_prompt && action==-1);
        click(255,20);assert(mac_page==0);
        click(40,20);assert(mac_mode==MAC_NONE);pages(0);
        v.can_present=true;v.seq++;ui_job(v);
        click(160,70);assert(present_prompt);ms+=1100;v.seq++;ui_job(v);
        click(240,210);assert(!present_prompt && action==-1);
        click(160,70);ms+=1100;click(224,210);
        assert(action==JOB_PRESENT && mac_mode==MAC_NONE && !panel_calls);
        action=-1;v.seq++;v.phase=JOB_STARTING;v.source=SOURCE_PRESENT;
        v.can_present=false;ui_job(v);screen();assert(!present_prompt);
        v.phase=JOB_DONE;ui_job(v);click(218,205);assert(action==JOB_CLEAR);
    }
    puts("PASS all 50 themes, independent page 3 only, no completion shortcuts, lockout, expiry, sequence, wraparound");
    return 0;
}
