#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Reader is opaque. Zero it before every file. The same no_std parser
// runs for the integrity scan and for authenticated replay.
typedef struct {uint32_t line,commands,layers,markers,seconds,max_z,error,bytes,finish_z,filament;} PlaStats;
typedef struct {uint32_t opaque[64];} PlaReader;
typedef struct {PlaStats stats;char name[72];} PlanInfo;
bool card_plan_details(const char *id,PlanInfo *dest);
uint32_t plan_filament(void);
void plan_position(uint32_t *line,uint32_t *bytes,uint32_t *layer);
_Static_assert(sizeof(PlaStats)==40 && sizeof(PlaReader)==256,"Alpha PLA ABI");
extern size_t alpha_pla(PlaReader*,const uint8_t*,size_t,PlaStats*,char[84]);
static inline const char *pla_reason(unsigned code){
    static const char *const names[]={"PLA profile checked","Use Alpha Link PLA profile",
        "Unsupported G-code","Check start and end code","Move outside print area",
        "Extrusion outside limits","Check 0.20 mm layers","Invalid progress data",
        "Incomplete print file","Check heater settings","Command too long",
        "Check estimate (3h max)"};
    return code<sizeof(names)/sizeof(*names)?names[code]:"File check failed";
}
