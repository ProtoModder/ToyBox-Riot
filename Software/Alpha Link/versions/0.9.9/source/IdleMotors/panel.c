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
int main(void){
    preview();
    for(int k=0;k<ALPHA_THEME_COUNT;k++){
        choose_theme(k);ui.screen=PRINT_STATUS;sdConnected=1;action=-1;
        live(2310,0,0,0);
        JobView v={.seq=1,.motor_state=MOTOR_COUNTING,.motor_left=299};
        ui_job(v);capture("idle-count.raw",k);
        click(152,160);assert(!tools_prompt && action==-1);
        v.motor_left=1;assert(ui_job(v));capture("idle-last.raw",k);
        v.motor_left=0;v.motor_state=MOTOR_RELEASING;ui_job(v);
        click(44,201);assert(action==-1 && !tools_prompt);
        v.motor_state=MOTOR_UNCERTAIN;ui_job(v);capture("idle-unknown.raw",k);
        v.motor_state=MOTOR_OFF;ui_job(v);capture("idle-off.raw",k);
        v=(JobView){.seq=4,.motor_state=MOTOR_COUNTING,.motor_left=224,.source=SOURCE_LOCAL,
           .phase=JOB_DONE,.percent=100,.elapsed=4020,.total=101204,.name="Sample_Cube_PLA.gcode"};
        ui_job(v);capture("idle-print.raw",k);
        v.motor_state=MOTOR_OFF;v.motor_left=0;ui_job(v);capture("idle-print-off.raw",k);
        v.motor_state=MOTOR_UNCERTAIN;ui_job(v);capture("idle-print-unknown.raw",k);
        v.motor_state=MOTOR_COUNTING;v.motor_left=299;v.source=SOURCE_PRESENT;v.seq++;
        ui_job(v);capture("idle-present.raw",k);
        click(155,210);assert(action==JOB_CLEAR);
    }
    puts("PASS motor timer, release and unknown states across 50 themes, no extra confirmation or blocked result");
    return 0;
}
