#pragma once
#include <stdint.h>
#include <stdbool.h>
// Coordinates and contacts are in hundredths of a millimeter, rear row first.
typedef struct { int16_t z[9];uint16_t mask; } PlateMap;
typedef struct { PlateMap draft,saved[2],last;unsigned active;int16_t trim[2]; } PlateBank;
typedef struct { uint16_t x,y,z,op,arg,error; } Jog;
enum { J_HOME=1,J_LEFT,J_RIGHT,J_FRONT,J_BACK,J_UP,J_DOWN,J_POINT,J_APPROACH,
       J_MARK,J_CLEAR,J_SAVE,J_LOAD,J_ENABLE,J_OFF,J_CLOSER,J_FARTHER,J_ZERO };
static inline unsigned plate_x(unsigned point){return 1000+2750*(point%3);}
static inline unsigned plate_y(unsigned point){return 7000-3000*(point/3);}
static inline bool plate_here(Jog p,unsigned i){return i<9 && p.x==plate_x(i) && p.y==plate_y(i);}
static inline int plate_at(Jog p){
    for(unsigned i=0;i<9;i++)if(plate_here(p,i))return (int)i;
    return -1;
}
// A deliberate, Z-only move. Travel and homing never descend to a contact.
// Re-check from 0.10 mm above the recorded height. Unmarked points use
// Z0.50 or higher if a previous contact already needs more clearance.
static inline unsigned plate_near(const PlateBank *bank,int i){
    if(i<0 || i>=9)return 0;
    if(bank->draft.mask&(1u<<i)){
        unsigned z=(unsigned)bank->draft.z[i]+10;
        return z<20?20:z;
    }
    unsigned z=50;
    for(unsigned k=0;k<9;k++)if(bank->draft.mask&(1u<<k)){
        unsigned floor=(unsigned)bank->draft.z[k]+10;
        if(floor>z)z=floor;
    }
    return z;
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
PlateBank plate_view(void);
bool plate_update(Jog j);
static inline bool jog_ready(bool referenced,Jog p,uint16_t left){return referenced && p.op && left>1;}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned arg,uint32_t *receipt);
