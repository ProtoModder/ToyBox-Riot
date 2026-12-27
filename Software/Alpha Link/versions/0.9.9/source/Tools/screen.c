// Test the actual resistive touch state machine and render from device code.
#define main standard_ui
#include "../Print/testui.c"
#undef main

static void capture(const char *file,int theme){
    if(theme==1)dump(file);
    else screen();
}
static void live(int t,int target,int drive,int seconds){
    ui_readings((PrintView){.state=MON_LIVE,.temp=t,.target=target,.drive=drive,
        .seconds=seconds,.samples=reading.samples+1});
}
static void hot(int t){
    ui_readings((PrintView){.state=MON_TEMP,.temp=t,.target=20500,.drive=67,.samples=reading.samples+1});
}
int main(void){
    preview();
    for(int k=0;k<ALPHA_THEME_COUNT;k++){
        choose_theme(k);
        ui.screen=INFO;sdConnected=1;sdFree=112;ui.saved=1;
        capture("colors.raw",k);
        assert(frame[23*W+217]==0xf800 && frame[23*W+249]==0x07e0 && frame[23*W+281]==0x001f);
        ui.screen=PRINT_STATUS;ui_job((JobView){.seq=1});
        action=-1;
        live(3300,0,0,0);capture("idle.raw",k);
        click(57,205);assert(tools_prompt==JOB_RELEASE);
        capture("release.raw",k);
        click(240,210);assert(action==-1);
        ms+=1050;click(240,210);assert(action==JOB_RELEASE);action=-1;
        live(3300,0,82,0);click(56,193);assert(!tools_prompt);
        live(3300,0,0,4);click(160,193);assert(!tools_prompt);
        live(3300,20500,0,0);click(160,140);assert(!tools_prompt);
        live(20501,0,0,0);click(160,140);assert(!tools_prompt);
        live(3300,0,0,0);click(264,200);click(160,204);
        assert(!tools_prompt && action==-1);
        click(160,140);assert(tools_prompt==JOB_PREHEAT);
        click(70,202);assert(!tools_prompt && action==-1);
        click(160,140);assert(tools_prompt==JOB_PREHEAT);
        ms+=20500;assert(tick_ui(ms,0,0,0));assert(!tools_prompt && action==-1);
        click(160,140);capture("confirm.raw",k);
        ms+=1050;click(240,211);assert(action==JOB_PREHEAT);action=-1;
        JobView j={.seq=2,.source=SOURCE_FILAMENT,.phase=JOB_HEATING};
        ui_job(j);hot(14830);capture("heating.raw",k);
        click(160,201);click(262,201);click(25,18);click(280,18);
        assert(action==-1&&page()==PRINT_STATUS);
        click(51,211);assert(action==JOB_CANCEL);action=-1;
        // Holding the key while crossing the thermal threshold is not a tap.
        tick_ui(ms,1,3350,2100);tick_ui(ms+30,1,3350,2100);
        j.phase=JOB_RUNNING;j.tool=TOOL_READY;j.left=53;
        hot(20540);ui_job(j);tick_ui(ms+40,0,0,0);tick_ui(ms+70,0,0,0);ms+=100;
        assert(action==-1);
        capture("ready.raw",k);
        j.tool_mm=2;ui_job(j);capture("partial.raw",k);
        j.tool_mm=0;ui_job(j);
        click(160,204);assert(action==JOB_FEED);action=-1;
        j.tool=TOOL_MOVING;ui_job(j);click(265,204);assert(action==-1);
        capture("moving.raw",k);
        j.tool=TOOL_READY;ui_job(j);
        click(265,204);assert(action==JOB_RETRACT);action=-1;
        hot(19999);click(160,204);assert(action==-1);
        hot(20000);click(160,204);assert(action==JOB_FEED);action=-1;
        hot(21000);click(265,204);assert(action==JOB_RETRACT);action=-1;
        hot(21001);click(265,204);assert(action==-1);
        hot(20500);reading.target=20000;click(160,204);assert(action==-1);
        reading.target=21000;click(265,204);assert(action==-1);
        ui_readings((PrintView){.state=MON_LOST});click(160,204);assert(action==-1);
        click(50,208);assert(action==JOB_CANCEL);action=-1;
        j.phase=JOB_STOPPING;ui_job(j);click(266,204);assert(action==-1);
        j.phase=JOB_DONE;ui_job(j);live(19800,0,0,0);capture("done.raw",k);
        click(170,210);assert(action==JOB_CLEAR);action=-1;
        j.phase=JOB_ERROR;j.reason=WHY_CUT;ui_job(j);capture("fault.raw",k);
    }
    puts("PASS all 50 themes, release, back, preheat, expiry, cold/held/busy/stale taps, 205 C target, 200-210 C gating, stop, shutdown, fault");
    return 0;
}
