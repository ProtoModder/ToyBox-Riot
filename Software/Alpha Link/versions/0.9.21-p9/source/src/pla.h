#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Reader is opaque. Zero it before every file. The same no_std parser
// runs for the integrity scan and for authenticated replay.
typedef struct {uint32_t line,commands,layers,markers,seconds,max_z,first_step,last_step,fan_requested,error,bytes,finish_z,filament;} PlaStats;
typedef struct {uint32_t opaque[88];} PlaReader;
typedef struct {PlaStats stats;char name[72];unsigned active;bool edges;int16_t trim,zmin,zmax;} PlanInfo;
bool card_plan_details(const char *id,PlanInfo *dest);
uint32_t plan_filament(void);
extern bool alpha_grid(PlaReader*,const int16_t values[9]);
extern bool alpha_edges(const PlaReader*);
extern bool alpha_planar(const PlaReader*);
bool plan_planar(void);
void plan_position(uint32_t *line,uint32_t *bytes,uint32_t *layer);
_Static_assert(sizeof(PlaStats)==52 && sizeof(PlaReader)==352,"Alpha PLA ABI");
// A split continuation returns zero consumed bytes and a nonempty command.
extern size_t alpha_pla(PlaReader*,const uint8_t*,size_t,PlaStats*,char[84]);
static inline const char *pla_reason(unsigned code){
    static const char *const names[]={"PLA profile checked","Use Alpha Link PLA profile",
        "Unsupported G-code","Check start and end code","Move outside print area",
        "Extrusion outside limits","Check Z steps (0.05-0.40 mm)","Invalid progress data",
        "Incomplete print file","Check heater settings","Command too long",
        "Check estimate (3h max)","Move takes too long",
        "X outside 0 to 75 mm","Y outside 0 to 80 mm"};
    return code<sizeof(names)/sizeof(*names)?names[code]:"File check failed";
}
