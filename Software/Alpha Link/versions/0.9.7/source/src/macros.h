#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ALM1 is a fixed-size little-endian data record. No command strings, paths,
// branches, repeats, pins or actuator limits can be supplied by the caller.
enum { MACRO_SLOTS=8, MACRO_STEPS=6, MACRO_MAGIC=0x314d4c41, MACRO_BYTES=400 };
enum MacroOp { MC_NONE, MC_HOME, MC_RELEASE, MC_PREHEAT, MC_LOAD, MC_UNLOAD,
               MC_PURGE, MC_PARK, MC_COOL };
typedef struct { uint8_t op, mm, seconds, reserved; } MacroStep;
typedef struct {
    char name[20];
    uint8_t count, reserved[3];
    MacroStep steps[MACRO_STEPS];
} Macro;
typedef struct {
    uint32_t magic, revision, count;
    Macro items[MACRO_SLOTS];
    uint32_t crc;
} MacroBank;
_Static_assert(sizeof(MacroBank)==MACRO_BYTES && offsetof(MacroBank,crc)==396,"ALM1 layout");

static inline bool macro_heat(unsigned op){return op>=MC_PREHEAT && op<=MC_PURGE;}
static inline bool macro_step_valid(MacroStep s){
    if(s.reserved || s.op<MC_HOME || s.op>MC_COOL)return false;
    if(!macro_heat(s.op))return !s.seconds && !s.mm;
    return s.seconds>=10 && s.seconds<=60 &&
        (s.op==MC_PREHEAT ? !s.mm : s.mm>=1 && s.mm<=5);
}
static inline bool macro_direction(unsigned op,bool forward){
    return !op || (forward ? op==MC_LOAD || op==MC_PURGE : op==MC_UNLOAD);
}
static inline uint32_t macro_crc(const MacroBank *b){
    const uint8_t *p=(const uint8_t*)b;
    uint32_t c=UINT32_MAX;
    for(unsigned i=0;i<offsetof(MacroBank,crc);i++){
        c^=p[i];
        for(unsigned k=0;k<8;k++)c=(c>>1)^((c&1u)?0xedb88320u:0);
    }
    return ~c;
}
static inline bool macro_zeros(const void *p,size_t n){
    const uint8_t *s=p;
    for(size_t i=0;i<n;i++)if(s[i])return false;
    return true;
}
static inline bool macro_label(const char *name){
    for(unsigned i=0;i<20;i++){
        char c=name[i];
        if(!c)return i && name[i-1]!=' ' && macro_zeros(name+i,20-i);
        bool alnum=(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9');
        if(!alnum && (!i || (c!=' ' && c!='-' && c!='_')))return false;
    }
    return false;
}
static inline bool macro_valid(const MacroBank *b){
    if(b->magic!=MACRO_MAGIC || b->count>MACRO_SLOTS || b->crc!=macro_crc(b))return false;
    for(unsigned i=0;i<MACRO_SLOTS;i++){
        const Macro *m=&b->items[i];
        if(i>=b->count){if(!macro_zeros(m,sizeof(*m)))return false;continue;}
        if(!m->count || m->count>MACRO_STEPS || !macro_label(m->name) ||
           !macro_zeros(m->reserved,3))return false;
        for(unsigned k=0;k<i;k++)if(!strcmp(m->name,b->items[k].name))return false;
        for(unsigned j=0;j<MACRO_STEPS;j++){
            MacroStep s=m->steps[j];
            if(j>=m->count){if(!macro_zeros(&s,sizeof(s)))return false;continue;}
            if(!macro_step_valid(s))return false;
            // Free axes are terminal. Never home after a heating/filament step.
            if(s.op==MC_RELEASE && j+1!=m->count)return false;
            if((s.op==MC_HOME || s.op==MC_PARK) && j)return false;
        }
    }
    return true;
}
static inline void macro_defaults(MacroBank *b){
    static const MacroBank builtins={.magic=MACRO_MAGIC,.count=8,.items={
        {"Home all",1,{0},{{MC_HOME,0,0,0}}},
        {"Motors off",1,{0},{{MC_RELEASE,0,0,0}}},
        {"Preheat PLA",1,{0},{{MC_PREHEAT,0,60,0}}},
        {"Load filament",1,{0},{{MC_LOAD,5,60,0}}},
        {"Unload filament",1,{0},{{MC_UNLOAD,5,60,0}}},
        {"Purge nozzle",1,{0},{{MC_PURGE,2,30,0}}},
        {"Park head",1,{0},{{MC_PARK,0,0,0}}},
        {"Cooldown",1,{0},{{MC_COOL,0,0,0}}}
    }};
    *b=builtins;b->crc=macro_crc(b);
}
void macro_snapshot(MacroBank *out);
void macro_mount(void);
unsigned macro_save(MacroBank *expected,uint32_t base_crc);
bool macro_matches(uint32_t revision,uint32_t crc);
