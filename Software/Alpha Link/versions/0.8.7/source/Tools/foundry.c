#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define PREVIEW
#undef min
#undef max
#include "../../v86diag/src/ui.c"
#include "../../v86diag/src/slice.h"
static int action=-1;
bool job_prepared(const char *id){return id && !strcmp(id,"0000000000000123");}
bool job_command(unsigned a,uint32_t seq,const char *id){
    assert(job.seq==seq && job_allowed(job.phase,a));
    if(a==JOB_OPEN)assert(id && id[0]);
    action=a;return true;
}
static uint32_t ms=600;
static void click(int x,int y){
 int ry=map.x0+(x*map.dx+318)/319,rx=map.y0+(y*map.dy+238)/239;
 tick_ui(ms,1,rx,ry);tick_ui(ms+12,1,rx,ry);tick_ui(ms+30,0,0,0);assert(tick_ui(ms+50,0,0,0));
 ms+=100;
}
static void dump(const char *name){
 FILE *fp=fopen(name,"wb");assert(fp);
 assert(fwrite((const void*)screen(),2,W*H,fp)==W*H);fclose(fp);
}

int main(void){
    preview();choose_theme(1);
    ui_readings((PrintView){.state=MON_LIVE,.temp=3229,.samples=1});
    screen();
    FILE *out=fopen("foundry.raw","wb");assert(out);
    for(int y=0;y<H;++y){
        for(int swapped=0;swapped<2;++swapped){
            for(int x=0;x<W;++x){
                uint16_t p=frame[y*W+x];
                if(swapped)p=(p&0x7e0)|((p&0x1f)<<11)|((p>>11)&0x1f);
                assert(fwrite(&p,2,1,out)==1);
            }
        }
    }
    fclose(out);
    return 0;
}
