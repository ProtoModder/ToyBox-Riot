#define main regular_ui
#include "../Print/testui.c"
#undef main

int main(void){
    preview();sdConnected=1;
    for(int k=0;k<ALPHA_THEME_COUNT;k++){
        choose_theme(k);ui.screen=PRINT_STATUS;
        macro_defaults(&fixture);fixture.items[3].count=2;
        fixture.items[3].steps[1]=(MacroStep){MC_COOL};fixture.crc=macro_crc(&fixture);
        mac_mode=MAC_NONE;panel_calls=0;action=-1;
        ui_job((JobView){.seq=100});
        ui_readings((PrintView){.state=MON_LIVE,.temp=3000,.samples=1});
        click(115,20);assert(mac_mode==MAC_LIST);
        if(k==1)dump("macros.raw");else screen();
        click(122,69);assert(mac_index==0 && mac_mode==MAC_REVIEW);
        if(k==1)dump("home5.raw");else screen();
        click(64,206);assert(mac_mode==MAC_LIST && !panel_calls);
        click(255,22);assert(mac_page==4);click(120,110);
        assert(mac_mode==MAC_REVIEW && mac_index==5);
        if(k==1)dump("purge.raw");else screen();
        click(240,208);assert(!panel_calls);
        ms+=1200;fixture.revision++;fixture.crc=macro_crc(&fixture);
        click(240,208);assert(!panel_calls);
        click(64,206);click(120,204);assert(mac_index==3);
        ms+=20000;assert(tick_ui(ms,0,0,0));assert(mac_mode==MAC_NONE && !panel_calls);
        click(115,20);click(120,204);ms+=1050;
        if(k==1)dump("load.raw");else screen();
        click(238,208);assert(panel_calls==1 && mac_mode==MAC_ACTIVE);
        JobView j={.seq=101,.source=SOURCE_FILAMENT,.step=fixture.items[3].steps[0],
            .phase=JOB_RUNNING,.tool=TOOL_READY,.left=39};
        ui_job(j);ui_readings((PrintView){.state=MON_TEMP,.temp=20200,.target=20500,.samples=2});
        click(262,205);assert(action==-1);click(158,205);assert(action==JOB_FEED);
        j.phase=JOB_DONE;ui_job(j);assert(macro_next());
        click(178,211);assert(action==JOB_CLEAR && panel_calls==1 && mac_mode==MAC_REVIEW);
        ui_job((JobView){.seq=102});assert(mac_step==1);
        ui_readings((PrintView){.state=MON_LIVE,.temp=20000,.samples=3});
        click(232,206);assert(panel_calls==1);ms+=1100;click(232,206);assert(panel_calls==2);
        ui_job((JobView){.seq=103,.phase=JOB_CANCELLED,.source=SOURCE_MACRO});
        assert(mac_mode==MAC_NONE && !macro_next());
    }
    puts("PASS 50 themes, paging, direction, confirmation delay, stale sync, expiry and manual continuation");
    return 0;
}
