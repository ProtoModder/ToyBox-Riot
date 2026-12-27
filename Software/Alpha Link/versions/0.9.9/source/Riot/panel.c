// Offline simulator. The touchscreen's normal job and macro callbacks are stubs.
#define main standard_ui
#include "../Print/testui.c"
#undef main

int main(void){
    preview();sdConnected=1;sdFree=118;catalog.total=4;
    assert(choose_theme(THEME_RIOT));
    assert(!choose_theme(ALPHA_THEME_COUNT) && !choose_theme(-1) && themeId==THEME_RIOT);
    ui_readings((PrintView){.state=MON_LIVE,.temp=2340,.samples=1});
    assert(page()==PRINT_STATUS);
    dump("idle49.raw");
    click(28,22);assert(page()==HOME);
    dump("panel49.raw");
    artwork();
    FILE *f=fopen("motif49.raw","wb");assert(f);
    for(int y=0;y<56;y++)assert(fwrite(frame+y*W,2,160,f)==160);
    fclose(f);
    const int pages[]={FILES,NETWORK,INFO,TOUCH};
    for(int i=0;i<4;i++){
        ui.screen=HOME;click(76+(i%2)*155,120+(i/2)*75);
        assert(page()==pages[i]);screen();
    }
    ui.screen=HOME;click(170,64);assert(page()==PRINT_STATUS);
    JobView active={.seq=1,.source=SOURCE_LOCAL,.phase=JOB_RUNNING,.percent=42,
        .elapsed=742,.left=1024,.total=20640,.name="Sample_Cube_PLA.gcode"};
    ui_job(active);
    for(int i=0;i<60;i++){
        int wave=(i%16)<8?i%16:16-i%16;
        ui_readings((PrintView){.state=MON_TEMP,.temp=20370+wave*33,.target=20500,.drive=42,
            .seconds=742,.samples=2+i});
    }
    dump("print49.raw");
    click(24,20);assert(page()==PRINT_STATUS && action==-1);
    active.phase=JOB_ERROR;active.reason=WHY_CUT;ui_job(active);
    dump("warning49.raw");assert(frame[140*W+85]==amber);
    assert(action==-1 && !panel_calls);
    puts("PASS ToyBox-Riot menu, all four tiles, live display, local job lock and warning");
    return 0;
}
