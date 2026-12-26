#define main regular_tools
#include "../Tools/control.c"
#undef main

static JobView execute(unsigned op,enum Scenario scenario){
    sim=scenario;us=1000000;answer="";current=(JobView){.seq=counter};
    homes=parks=nheat=noff=nbad=ntap=nread=nrecheck=nmoves=nfeed=nretract=nrelease=nreset=0;
    temp=3500;hotwire=false;assert(!lease);
    macro_defaults(&selected);
    MacroStep *s=selected.items[op-1].steps;
    if(s->mm)s->mm=3;
    if(s->seconds)s->seconds=10;
    selected.crc=macro_crc(&selected);
    MacroBank stale=selected;
    stale.revision++;stale.crc=macro_crc(&stale);
    assert(!job_macro(counter,&stale,op-1,0) && !lease);
    assert(!job_macro(counter+1,&selected,op-1,0) && !lease);
    assert(!job_macro(counter,&selected,op-1,1) && !lease);
    lease=true;assert(!job_macro(counter,&selected,op-1,0));lease=false;
    assert(job_macro(counter,&selected,op-1,0) && lease);
    assert(!job_macro(counter,&selected,op-1,0));
    assert(!job_command(JOB_START,counter,"0000000000000000"));
    JobView j;char id[17];
    assert(job_request(&j,id) && !id[0] && !j.reason && j.step.op==op);
    run_tool(j);
    assert(job_ended(current.phase) && !lease && !hotwire);
    assert(!job_request(&j,id));
    return current;
}
int main(void){
    for(unsigned op=MC_HOME;op<=MC_COOL;op++){
        JobView j=execute(op,op==MC_RELEASE?Release:Jog);
        assert(j.phase==JOB_DONE && !j.reason);
        assert(homes==(op==MC_HOME || op==MC_PARK) && parks==(op==MC_PARK));
        assert(nrelease==(op==MC_RELEASE));
        assert(nheat==macro_heat(op) && noff==(nheat || op==MC_COOL));
        assert(nfeed==((op==MC_LOAD || op==MC_PURGE)?3:0) && nretract==(op==MC_UNLOAD?3:0));
        if(nheat)assert(us>=10000000 && us<15000000 && j.shutdown.attempted);
    }
    assert(execute(MC_LOAD,NoTap).phase==JOB_DONE && !nmoves);
    assert(execute(MC_LOAD,ColdDrop).tool_mm==2 && nmoves==2);
    assert(execute(MC_PURGE,TripDuringTap).reason==WHY_HOT && nmoves==2 && noff);
    assert(execute(MC_PREHEAT,StuckDrive).reason==WHY_CUT && nbad);
    assert(execute(MC_PREHEAT,StopWarm).phase==JOB_CANCELLED && noff);
    assert(execute(MC_HOME,HotEntry).reason==WHY_COLD && !homes);
    assert(execute(MC_HOME,Conflict).reason==WHY_COLD && !homes);
    wrong_home=true;assert(execute(MC_PARK,Jog).reason==WHY_HOME && !parks);
    wrong_home=false;stop_home=true;
    assert(execute(MC_PARK,Jog).phase==JOB_CANCELLED && !parks);
    puts("PASS eight macro actions, direction, lease, stale review, timeout, stop, thermal, home rejection");
}
