#define main regular_ui
#include "../Print/testui.c"
#undef main
static void read_at(int t){
    ui_readings((PrintView){.state=MON_LIVE,.temp=t,.samples=reading.samples+1});
}
static void open_test(void){
    click(110,19);assert(mac_mode==MAC_LIST);
    click(146,20);assert(mac_mode==MAC_TEST && !test_bed_clear);
}
int main(void){
    preview();sdConnected=1;
    for(int k=0;k<49;k++){
        ui.screen=PRINT_STATUS;choose_theme(k);action=-1;mac_mode=MAC_NONE;
        macro_defaults(&fixture);
        ui_job((JobView){.seq=100});
        read_at(4500);open_test();
        click(111,150);ms+=1250;click(220,210);
        assert(!test_bed_clear && action==-1);
        click(68,210);assert(mac_mode==MAC_LIST);
        if(k==1)dump("test-list.raw");else screen();
        click(146,20);read_at(3260);
        if(k==1)dump("test-locked.raw");else screen();
        ms+=1100;click(228,205);assert(action==-1);
        click(95,150);assert(test_bed_clear);
        click(225,206);assert(action==-1);
        read_at(4500);assert(tick_ui(ms,0,0,0));assert(mac_mode==MAC_NONE && !test_bed_clear);
        read_at(2300);open_test();click(46,148);ms+=20000;
        assert(tick_ui(ms,0,0,0));assert(mac_mode==MAC_NONE && action==-1);
        open_test();click(69,150);ui_job((JobView){.seq=101});
        assert(tick_ui(ms,0,0,0));assert(mac_mode==MAC_NONE && action==-1);
        open_test();click(46,148);click(65,210);
        assert(action==-1 && mac_mode==MAC_LIST && !test_bed_clear);
        click(144,19);click(62,150);ms+=1200;
        if(k==1)dump("test-review.raw");else screen();
        click(226,206);assert(action==JOB_PRESENT_TEST && !panel_calls && mac_mode==MAC_NONE);
        JobView v={.phase=JOB_HOMING,.seq=102,.source=SOURCE_PRESENT_TEST};
        ui_job(v);action=-1;screen();
        v.phase=JOB_RUNNING;v.done=20;ui_job(v);
        if(k==1)dump("test-active.raw");else screen();
        click(170,205);assert(action==-1);
        click(60,210);assert(action==JOB_CANCEL);
        v.phase=JOB_DONE;ui_job(v);
        if(k==1)dump("test-done.raw");else screen();
        click(170,210);assert(action==JOB_CLEAR);
    }
    puts("PASS 49 Test Present screens, explicit bed clear, lockout, cooldown, back, expiry, stale job and stop");
    return 0;
}
