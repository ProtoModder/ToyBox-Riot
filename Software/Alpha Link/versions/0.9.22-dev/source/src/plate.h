#pragma once
#include <stdint.h>
#include <stdbool.h>
// Coordinates and contacts are in hundredths of a millimeter, rear row first.
typedef struct { int16_t z[9];uint16_t mask; } PlateMap;
typedef struct { PlateMap draft,saved[2],last;unsigned active;int16_t trim[2],offer_trim;uint8_t offer_slot,pinned; } PlateBank;
typedef struct { uint16_t x,y,z,op,arg,error; } Jog;
enum { J_HOME=1,J_LEFT,J_RIGHT,J_FRONT,J_BACK,J_UP,J_DOWN,J_POINT,J_APPROACH,
       J_MARK,J_CLEAR,J_SAVE,J_LOAD,J_ENABLE,J_OFF,J_CLOSER,J_FARTHER,J_ZERO,J_RECENTER,J_GUIDE,J_ADVANCE,J_LEAVE,J_LOWER,J_SET_A,J_SET_B,J_PIN };
// No moves, profile writes, trim changes or other operations here.
static inline bool cached_profile_op(unsigned op){
    return op==J_LOAD || op==J_ENABLE || op==J_OFF;
}
// Progress is one-based. The plate itself remains rear-row first.
enum { GUIDE_DONE=10 };
static inline bool guiding(unsigned step){return step>=1 && step<GUIDE_DONE;}
static inline unsigned guide_point(unsigned step){
    static const uint8_t order[9]={4,0,1,2,5,8,7,6,3};
    return guiding(step)?order[step-1]:9;
}
static inline unsigned plate_x(unsigned point){return 1000+2750*(point%3);}
static inline unsigned plate_y(unsigned point){return 7000-3000*(point/3);}
static inline bool plate_here(Jog p,unsigned i){return i<9 && p.x==plate_x(i) && p.y==plate_y(i);}
// A travel coordinate, assisted approach, or coarse step is never a reading.
// Only the last successful fine jog at this XY can arm a capture.
static inline bool plate_measured(unsigned i,Jog p){
    return i<9 && plate_here(p,i) && p.z && p.z<=9800 && !p.error &&
        (p.op==J_UP || p.op==J_DOWN) && (p.arg==1 || p.arg==5 || p.arg==10);
}
static inline bool guide_measured(unsigned step,Jog p){
    return guiding(step) && plate_measured(guide_point(step),p);
}
static inline int plate_at(Jog p){
    for(unsigned i=0;i<9;i++)if(plate_here(p,i))return (int)i;
    return -1;
}
static inline bool plate_complete(const PlateMap *m){
    if(m->mask!=511)return false;
    for(unsigned i=0;i<9;i++)if(m->z[i]<=0 || m->z[i]>9800)return false;
    return true;
}
uint32_t alpha_plate_gauge(void);
// Apply one signed print offset to a copy. Paper readings, jog and
// recheck always stay in their original machine coordinates.
static inline bool plate_effective(const PlateMap *raw,int trim,PlateMap *result){
    if(!plate_complete(raw) || trim<=-9800 || trim>=9800)return false;
    *result=*raw;
    for(unsigned i=0;i<9;i++){
        int effective=raw->z[i]+trim;
        if(effective<=0 || effective>9800)return false;
        result->z[i]=(int16_t)effective;
    }
    return true;
}
// Use only a known point for assisted descent. An enabled map is independent
// of the editable draft. A negative print trim must never lower the guard.
static inline unsigned plate_near(const PlateBank *b,int i){
    if(i<0 || i>=9 || b->active>2)return 0;
    int z=(b->draft.mask&(1u<<i))?b->draft.z[i]:0;
    if(b->active){
        unsigned slot=b->active-1;
        if(!plate_complete(&b->saved[slot]))return 0;
        int h=b->saved[slot].z[i]+(b->trim[slot]>0?b->trim[slot]:0);
        if(h>z)z=h;
    }
    if(z<=0)return 0;
    return z<10?20:(unsigned)z+10;
}
// Coarse manual steps and lateral travel also respect known high contacts.
// Away from the grid use the highest known point, never an extrapolation.
static inline unsigned plate_floor(const PlateBank *b,int i){
    unsigned floor=100;
    for(int k=0;k<9;k++)if(i<0 || i==k){
        unsigned z=plate_near(b,k);
        if(z>floor)floor=z;
    }
    return floor;
}
static inline bool plate_manual_center(Jog p){
    return (p.op==J_UP || p.op==J_DOWN) && p.arg>0 && p.arg<100 &&
        plate_here(p,4) && p.z && !p.error;
}
static inline bool plate_center_value(const PlateBank *b,Jog p,unsigned slot,int *value){
    if(slot>1 || b->active!=slot+1 || !plate_here(p,4) || !p.z ||
       !(b->last.mask&16) || b->last.z[4]!=p.z)return false;
    *value=(int)p.z-b->saved[slot].z[4];
    PlateMap check;
    return plate_effective(&b->saved[slot],*value,&check);
}
PlateBank plate_view(void);
bool plate_update(Jog j);
// Present can retain a time window after a print with no verified Jog pose.
static inline bool jog_unhomed(Jog p,uint16_t left){return !p.op || !left;}
static inline bool jog_ready(bool referenced,Jog p,uint16_t left){return referenced && p.op && left>1;}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned arg,uint32_t *receipt);
