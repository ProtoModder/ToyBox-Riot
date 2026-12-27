#define main regular_ui
#include "../Print/testui.c"
#undef main

static void temperature(int t){
    ui_readings((PrintView){.state=MON_LIVE,.temp=t,.samples=reading.samples+1});
}
int main(void){
    preview();sdConnected=1;
    for(int k=0;k<49;k++){
        ui.screen=PRINT_STATUS;choose_theme(k);action=-1;
        JobView v={.seq=100,.source=SOURCE_LOCAL,.phase=JOB_DONE,.can_present=true,.referenced=true,
            .name="Sample_Cube_PLA.gcode",.percent=100,.elapsed=4308,.total=101204};
        mac_mode=MAC_NONE;macro_defaults(&fixture);ui_job(v);
        temperature(3000);assert(!present_ready() && !present_prompt);
        if(k==1)dump("print-done.raw");else screen();
        click(234,208);assert(action==JOB_CLEAR && !present_prompt);action=-1;
        ui_job((JobView){.seq=101,.can_present=true,.referenced=true});
        click(115,20);assert(mac_mode==MAC_LIST && mac_page==0);
        click(255,20);click(255,20);assert(mac_page==8);
        temperature(4500);click(125,70);assert(!present_prompt && action==-1);
        temperature(4499);if(k==1)dump("print-macro.raw");else screen();
        click(128,70);assert(present_prompt && action==-1);
        if(k==1)dump("present-review.raw");else screen();
        click(234,210);assert(action==-1 && present_prompt);
        click(78,211);assert(!present_prompt && action==-1 && mac_page==8);
        click(145,68);ms+=20000;assert(tick_ui(ms,0,0,0));assert(!present_prompt && action==-1);
        click(145,68);ms+=1300;temperature(4600);assert(tick_ui(ms,0,0,0));assert(!present_prompt);
        temperature(3200);click(145,68);ms+=1100;click(232,210);assert(action==JOB_PRESENT);
        action=-1;
        v=(JobView){.seq=101,.source=SOURCE_PRESENT,.phase=JOB_RUNNING};
        ui_job(v);if(k==1)dump("present-z.raw");else screen();
        click(157,210);assert(action==-1);click(50,201);assert(action==JOB_CANCEL);action=-1;
        v.phase=JOB_ERROR;v.reason=WHY_LIMITS;
        for(int issue=LIMIT_UNREAD;issue<=LIMIT_CHANGED;issue++){
            v.limit_issue=issue;
            ui_job(v);if(k==1 && issue==LIMIT_DISABLED)dump("present-disabled.raw");else screen();
        }
        if(k==1)dump("present-rejected.raw");
        click(244,210);assert(action==JOB_CLEAR && !present_prompt);action=-1;
        v=(JobView){.seq=102,.source=SOURCE_SCAN,.phase=JOB_DONE};
        ui_job(v);click(244,210);assert(action==JOB_CLEAR && !present_prompt);
    }
    puts("PASS presentation UI across all 49 themes, cool gate, expiry, Stop, dismiss and error");
    return 0;
}
