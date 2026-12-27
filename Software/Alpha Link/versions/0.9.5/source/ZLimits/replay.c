// The same wire fixture is replayed through the real UART parser on both paths.
// Run in a host-only directory containing M211.reply.
#define REPLAY_LIMITS
#define main original_tests
#ifdef COLD_TEST
  #include "../TestPresent/run.c"
#else
  #include "../Present/run.c"
#endif
#undef main

static char raw[128],bad[128];
static void invalid(const char *wire,int stage,unsigned issue){
    us=5000000;rx="";lease=false;
    first_reply=stage==1?wire:raw;
    second_reply=stage==2?wire:raw;
    limits=absolute=checked=xy=0;
#ifdef COLD_TEST
    current=(JobView){.seq=++counter};
    z=-1;xyz=placed=reset=drained=0;fault=Pass;
#else
    assert(stage==1);
    z=35;moves=drains=after=0;fault=Good;
    finish(SOURCE_LOCAL,JOB_DONE,1);
#endif
    assert(request() && lease);
    JobView j;char id[17];
    assert(job_request(&j,id));run_tool(j);
    assert(!lease && current.phase==JOB_ERROR && current.reason==WHY_LIMITS);
    assert(current.limit_issue==issue && limits==stage && !xy);
#ifdef COLD_TEST
    if(stage==1)assert(!xyz && !placed && z==-1);
    else assert(placed && z==35 && checked==35);
#else
    assert(!moves && z==35);
#endif
}
int main(void){
    FILE *fp=fopen("M211.reply","rb");assert(fp);
    assert(fread(raw,1,sizeof(raw),fp)==87 && feof(fp));fclose(fp);
    assert((unsigned char)raw[20]==0xB3 && !strcmp(raw+75,OK));
    first_reply=second_reply=raw;
#ifdef COLD_TEST
    simulate(Pass);
    for(stop_at=5;stop_at<=90;stop_at+=5)simulate(CancelLift);
    invalid(BOUNDS,2,LIMIT_CHANGED);
#else
    simulate(Good);
    for(stopAt=1;stopAt<=11;stopAt++)simulate(Stopped);
#endif
    strcpy(bad,raw);bad[20]=(char)0xb5;
    invalid(bad,1,LIMIT_DISABLED);
#ifdef COLD_TEST
    invalid(bad,2,LIMIT_DISABLED);
#endif
    bad[20]=(char)0xb4;invalid(bad,1,LIMIT_UNREAD);
    strcpy(bad,raw);strstr(bad,"Z98")[1]='8';invalid(bad,1,LIMIT_GEOMETRY);
    strcpy(bad,raw);strstr(bad,"Y80")[1]='9';invalid(bad,1,LIMIT_GEOMETRY);
    strcpy(bad,raw);bad[75]=0;invalid(bad,1,LIMIT_UNREAD);
    strcpy(bad,raw);bad[75]='b';invalid(bad,1,LIMIT_UNREAD);
    strcpy(bad,raw);strcpy(bad+75,"Error: stopped\r\n" OK);invalid(bad,1,LIMIT_GEOMETRY);
    strcpy(bad,raw);bad[75]=0;
    JobView check={0};
    assert(present_bounds(&check,bad) && check.limit_profile==LIMIT_ALPHA98);
    for(int i=0;i<75;i++)for(int bit=0;bit<8;bit++){
        bad[i]^=1<<bit;
        JobView v={0};assert(!present_bounds(&v,bad));
        bad[i]^=1<<bit;
    }
    for(int i=0;i<75;i++){
        char save=bad[i];bad[i]=0;JobView v={0};assert(!present_bounds(&v,bad));bad[i]=save;
    }
    for(int height=0;height<=255;height++){
        snprintf(bad,sizeof bad,"echo:Soft endstops: ON  Min: X0 Y0 Z0  Max: X80 Y80 Z%d\r\n",height);
        JobView v={0};assert(present_bounds(&v,bad)==(height==90 || height==98));
    }
#ifdef COLD_TEST
    puts("PASS Test Present captured M211 twice, 18 stops, 600 corruptions, 75 truncations, 256 heights and changed limits");
#else
    puts("PASS Present Print captured M211, 11 stops, 600 corruptions, 75 truncations, 256 heights and disabled endstops");
#endif
    return 0;
}
