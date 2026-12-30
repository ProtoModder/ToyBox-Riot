#pragma once
#include <stdint.h>
#include <stdbool.h>
// Coordinates and contacts are in hundredths of a millimeter, rear row first.
typedef struct { int16_t z[9];uint16_t mask; } PlateMap;
typedef struct { PlateMap draft,saved[2];unsigned active; } PlateBank;
typedef struct { uint16_t x,y,z,op,arg,error; } Jog;
enum { J_HOME=1,J_LEFT,J_RIGHT,J_FRONT,J_BACK,J_UP,J_DOWN,J_POINT,J_APPROACH,
       J_MARK,J_CLEAR,J_SAVE,J_LOAD,J_ENABLE,J_OFF };
static inline unsigned plate_x(unsigned point){return 1000+2750*(point%3);}
static inline unsigned plate_y(unsigned point){return 7000-3000*(point/3);}
static inline bool plate_here(Jog p,unsigned i){return i<9 && p.x==plate_x(i) && p.y==plate_y(i);}
static inline bool plate_complete(const PlateMap *m){
    int low=150,high=0;
    if(m->mask!=511)return false;
    for(unsigned i=0;i<9;i++){
        int v=m->z[i];
        if(v<low)low=v;
        if(v>high)high=v;
    }
    return low>0 && high<=150 && high-low<=50;
}
uint32_t alpha_plate_gauge(void);
PlateBank plate_view(void);
bool plate_update(Jog j);
static inline bool jog_ready(bool referenced,Jog p,uint16_t left){return referenced && p.op && left>1;}
bool job_jog(uint32_t seq,uint32_t rev,unsigned op,unsigned arg,uint32_t *receipt);
