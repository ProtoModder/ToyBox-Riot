// Panel state is deliberately volatile. A completed step offers a new review,
// never a queued command. Sync invalidates an open selection.
enum { MAC_NONE, MAC_LIST, MAC_REVIEW, MAC_ACTIVE };
static unsigned mac_page,mac_index,mac_step,mac_mode;
static uint32_t mac_seq;
static bool mac_press;
static MacroBank panel_bank;
static bool tools_available(void);
#include "present_screen.h"
static const char *macro_title(unsigned op){
    static const char *const title[]={"Tools","Home all","Motors off","Preheat PLA",
        "Load filament","Unload filament","Purge nozzle","Park head","Cooldown"};
    return op<=MC_COOL?title[op]:title[0];
}
static bool macro_next(void){
    return mac_mode==MAC_ACTIVE && job.seq==mac_seq && job.phase==JOB_DONE &&
        mac_step+1<panel_bank.items[mac_index].count;
}
static bool macro_ready(MacroStep s){
    return tools_available() && (!macro_heat(s.op) || reading.temp<=TOOL_START_MAX) &&
        macro_matches(panel_bank.revision,panel_bank.crc);
}
static void macro_open(void){
    macro_snapshot(&panel_bank);
    mac_mode=macro_valid(&panel_bank)?MAC_LIST:MAC_NONE;
    mac_page=0;mac_press=false;present_prompt=present_press=false;
}
static void macro_review(uint32_t now){
    mac_mode=MAC_REVIEW;mac_press=false;confirm_until=now+20000;
}
static void macro_screen(void){
    box(0,0,320,240,0,ink);
    if(mac_mode==MAC_LIST){
        if(mac_page==8 && present_prompt){present_review();return;}
        box(8,4,66,35,9,tile);mid(41,27,"Back",0,ice);
        char page[]="Macros  1 / 3";page[8]+=(char)(mac_page/4);
        mid(146,28,page,0,white);
        box(218,4,94,35,9,blend(ink,ice,3));
        mid(256,27,mac_page==8?"Page 1":"Next",0,ice);chev(296,21,1,ice);
        if(mac_page==8){present_page();return;}
        for(unsigned i=0;i<4 && i+mac_page<panel_bank.count;i++){
            Macro *m=&panel_bank.items[mac_page+i];
            int y=46+48*(int)i;
            box(8,y,304,43,9,tile);
            trim_label(20,y+28,220,m->name,1,white);
            right(269,y+27,num(m->count),0,mint);chev(290,y+21,1,mint);
        }
        if(mac_page>=panel_bank.count)mid(160,132,"Add macros in the bridge",1,dim);
        return;
    }
    Macro *m=&panel_bank.items[mac_index];MacroStep s=m->steps[mac_step];
    char step[]="Step 1 / 1";step[5]+=(char)mac_step;step[9]+=(char)(m->count-1);
    trim_label(14,29,204,m->name,1,ice);right(305,27,step,0,dim);
    box(8,45,304,124,12,tile);
    mid(160,76,macro_title(s.op),2,white);
    if(macro_heat(s.op)){
        char spec[]=TOOL_TARGET_TEXT " C  /  00 sec";
        pair_digit(spec+sizeof(spec)-sizeof("00 sec"),s.seconds);
        mid(160,102,spec,1,amber);
        char tap[]="0 mm per tap";tap[0]+=(char)s.mm;
        if(s.mm){
            label(40,126,s.op==MC_UNLOAD?"Retract only":"Feed only",0,white);
            right(280,126,tap,0,white);
        }else mid(160,126,"Heat only. No extrusion.",0,white);
    }else{
        mid(160,109,s.op==MC_RELEASE?"Release all steppers":
           s.op==MC_COOL?"Turn off and verify heater":
           "Home XYZ, then lift 5 mm",1,white);
        mid(160,130,s.op==MC_RELEASE?"Axes will lose holding torque":
            s.op==MC_COOL?"No movement":"Clear the bed before homing",0,
            s.op==MC_HOME || s.op==MC_PARK?amber:dim);
    }
    bool ok=macro_ready(s);
    mid(160,156,!macro_matches(panel_bank.revision,panel_bank.crc)?"Macros changed. Reopen list.":
       !tools_available()?"Waiting for live idle printer":!ok?"Wait for nozzle to cool":
       macro_heat(s.op)?"Heater turns off at timeout":
       reading.temp>=4500?"Hot nozzle / Keep clear":"Confirm this step only",0,ok && reading.temp<4500?dim:amber);
    box(8,181,146,52,10,blend(ink,ice,3));mid(81,213,"Back",1,ice);
    box(165,181,147,52,10,ok?blend(ink,amber,3):tile);
    mid(238,213,ok?(macro_heat(s.op)?"Preheat":"Confirm"):"Locked",1,ok?amber:dim);
}
static void macro_tap(int x,int y,uint32_t now){
    if(mac_mode==MAC_LIST){
        if(mac_page==8 && present_prompt){present_tap(x,y,now);return;}
        if(y<42){
            if(x<80)mac_mode=MAC_NONE;
            else if(x>=218 && x<312 && y>=4 && y<39)mac_page=mac_page==8?0:mac_page+4;
        }else if(mac_page==8){
            if(x>=8 && x<312 && y>=46 && y<99 && present_ready()){
                mac_seq=job.seq;present_prompt=true;present_press=false;confirm_until=now+20000;
            }
        }else if(x>=8 && x<312 && y>=46 && y<233 && (y-46)%48<43){
            unsigned i=mac_page+(y-46)/48;
            if(i<panel_bank.count){mac_index=i;mac_step=0;macro_review(now);}
        }
    }else if(mac_mode==MAC_REVIEW && y>=181 && y<233){
        if(x>=8 && x<154){macro_open();return;}
        if(x>=165 && x<312 && mac_press && (int32_t)(confirm_until-now)>0 &&
           macro_ready(panel_bank.items[mac_index].steps[mac_step])){
            mac_press=false;
            if(job_macro(job.seq,&panel_bank,mac_index,mac_step)){
                mac_mode=MAC_ACTIVE;mac_seq=job.seq+1;
            }else macro_open();
        }
    }
}
