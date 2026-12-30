#define main regular_ui
#include "../Print/testui.c"
#undef main

int main(void){
    preview();sdConnected=1;
    for(int k=0;k<ALPHA_THEME_COUNT;k++){
        assert(choose_theme(k));ui.screen=PRINT_STATUS;
        JobView active={.seq=100+k,.revision=4,.layer=1,.tuning=true,.source=SOURCE_LOCAL,
            .phase=JOB_RUNNING,.percent=1,.total=101204,.desired={100,210},.applied={100,210},.name="Cube.gcode"};
        ui_readings((PrintView){.state=MON_TEMP,.target=21000,.temp=20990,.drive=35,.samples=101+k});
        ui_job(active);action=-1;tune_count=0;screen();
        click(276,20);assert(tuning_open);
        click(137,60);click(137,109);click(65,209);screen();
        if(k==49)dump("tune.raw");
        assert(tuning_draft.after==1 && tuning_draft.rule==RULE_PAUSE);
        click(270,207);
        assert(!tuning_open && tune_count==1 && saved_tune.speed==95 && saved_tune.nozzle==209);
        click(276,20);click(137,60);click(39,22);assert(!tuning_open && tune_count==1);
        click(276,20);click(65,209);click(65,209);click(287,149);
        assert(tuning_draft.after==2 && tuning_draft.rule==RULE_FULL_SPEED);
        active.revision++;ui_job(active);assert(!tuning_open && tune_count==1);
        click(276,20);assert(tuning_open);
        active.phase=JOB_STOPPING;ui_job(active);
        assert(!tuning_open && action==-1);
        click(276,20);assert(!tuning_open);
    }
    puts("PASS 50 Tune screens, staged changes, explicit Apply, back, layer rules, stale and stopping jobs");
    return 0;
}
