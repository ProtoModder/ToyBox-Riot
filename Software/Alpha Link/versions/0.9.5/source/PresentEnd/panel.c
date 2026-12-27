#define main regular_ui
#include "../Print/testui.c"
#undef main
int main(void){
    preview();sdConnected=1;macro_defaults(&fixture);
    for(int k=0;k<49;k++){
        ui.screen=PRINT_STATUS;choose_theme(k);action=-1;
        JobView v={.seq=100,.phase=JOB_DONE,.source=SOURCE_MACRO,.step={.op=MC_HOME},
            .can_present=true,.home_origin=true,.done=5,.percent=100};
        ui_job(v);ui_readings((PrintView){.state=MON_LIVE,.temp=2300,.samples=reading.samples+1});
        assert(present_ready());
        if(k==1)dump("home-present.raw");else screen();
        click(222,210);assert(present_prompt && action==-1);
        if(k==1)dump("home-confirm.raw");else screen();
        click(222,210);assert(action==-1);
        click(80,210);assert(!present_prompt && action==-1);
        click(222,210);ms+=1100;v.can_present=false;ui_job(v);
        assert(!present_prompt && !present_available() && action==-1);
        v.can_present=true;ui_job(v);click(222,210);ms+=1100;
        click(224,210);assert(action==JOB_PRESENT);
        action=-1;v.seq++;v.phase=JOB_STARTING;v.source=SOURCE_PRESENT;
        v.can_present=false;v.step=(MacroStep){0};ui_job(v);screen();
        assert(!present_prompt);
        v.phase=JOB_DONE;ui_job(v);click(218,205);assert(action==JOB_CLEAR);
        action=-1;v.source=SOURCE_MACRO;v.step.op=MC_HOME;v.can_present=true;
        v.done=0;ui_job(v);assert(!present_available());
        v.done=5;v.step.op=MC_PARK;ui_job(v);assert(!present_available());
    }
    puts("PASS 49 Home All completion and Present Print review screens, expiry, stale checks, no automatic motion");
    return 0;
}
