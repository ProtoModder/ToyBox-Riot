#pragma once
#include "job.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

// Optional, bounded metadata only. This never authorizes a physical print.
typedef struct {char buf[144];unsigned used,rank;bool skip;} SliceLine;
static unsigned read_duration(const char *s,bool raw){
    unsigned total=0,prev=100000;
    while(*s && *s!=';'){
        if(*s==' '||*s=='\t'){s++;continue;}
        unsigned value=0;
        if(*s<'0'||*s>'9')return 0;
        while(*s>='0' && *s<='9'){
            if(value>360000)return 0;
            value=value*10+*s++-'0';
        }
        unsigned scale=raw?1:*s=='d'?86400:*s=='h'?3600:*s=='m'?60:*s=='s'?1:0;
        if(!scale || scale>=prev || value>(3599999-total)/scale)return 0;
        if(!raw)s++;
        total+=value*scale;prev=scale;
    }
    return total;
}
static void slice_line(SliceLine *st,JobView *v){
    char *s=st->buf;
    while(*s==' '||*s=='\t')s++;
    if(*s==';'){
        static const char *const keys[]={"TIME:","model printing time:","estimated printing time (normal mode) =","total estimated time:"};
        for(int i=3;i>=0;i--){
            if(st->rank>(unsigned)i)break;
            const char *p=strstr(s,keys[i]);
            if(!p)continue;
            unsigned t=read_duration(p+strlen(keys[i]),i==0);
            if(t){v->estimate=t;st->rank=i+1;break;}
        }
        return;
    }
    char *comment=strchr(s,';');if(comment)*comment=0;
    if(!strncmp(s,"M73 ",4)){v->markers++;return;}
    // Flag review points in conventional OrcaSlicer output. This is a lint
    // pass, not a motion interpreter, homing check or safety certificate.
    bool move=!strncmp(s,"G0 ",3)||!strncmp(s,"G1 ",3);
    bool accel=!strncmp(s,"M201 ",5),feed=!strncmp(s,"M203 ",5);
    if(!feed && !accel && (!move || !strstr(s," Z")))return;
    while((s=strchr(s,' '))){
        s++;
        if(!*s || !strchr("XYZE",*s))continue;
        char *end=NULL;
        float n=strtof(s+1,&end);
        if(end==s+1 || !isfinite(n))continue;
        if(move && *s=='Z' && n<=0)v->flags|=WARN_ZERO;
        float limit=*s=='Z'?(accel?100:10):*s=='E'?(accel?5000:100):(accel?1000:200);
        if((feed||accel) && n>limit)v->flags|=WARN_LIMITS;
    }
}
static void slice_feed(SliceLine *st,JobView *v,const unsigned char *p,unsigned count){
    for(unsigned i=0;i<count;i++){
        unsigned char c=p[i];
        if(c=='\n'||c=='\r'){
            st->buf[st->used]=0;
            if(!st->skip && st->used)slice_line(st,v);
            st->skip=false;st->used=0;
        }else if(!c || st->used+1>=sizeof(st->buf))st->skip=true;
        else if(!st->skip)st->buf[st->used++]=(char)c;
    }
}
