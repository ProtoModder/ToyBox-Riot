#pragma once
// A human must opt in for a fixed plate. No hardware plate sensor exists.
// Bind to the card, exact calibration generation and verified saved trim.
#if defined(ESP_PLATFORM) || defined(ALPHA_PIN_SIM)
#ifdef ESP_PLATFORM
#include "nvs.h"
#endif
typedef struct {uint32_t v,card_id,slot,generation,grid,trim_seq;int32_t trim;} PlatePin;
static PlatePin pin_of(const PlateBank *b,unsigned slot){
    if(!slot || slot>2)return (PlatePin){0};
    unsigned k=slot-1;
    return (PlatePin){1,card.cid.serial,slot,plate_generation[k],
        esp_rom_crc32_le(0,(const uint8_t*)&b->saved[k],sizeof(PlateMap)),trim_sequence[k],b->trim[k]};
}
static bool pin_save(const PlateBank *b,unsigned slot){
    nvs_handle_t h;
    if(nvs_open("alphaui",NVS_READWRITE,&h)!=ESP_OK)return false;
    PlatePin p=pin_of(b,slot);
    bool ok=nvs_set_blob(h,"plate_v1",&p,sizeof(p))==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    return ok;
}
static void plate_restore(bool clean){
    nvs_handle_t h;
    if(nvs_open("alphaui",NVS_READONLY,&h)!=ESP_OK)return;
    PlatePin p={0};size_t len=sizeof p;
    bool ok=nvs_get_blob(h,"plate_v1",&p,&len)==ESP_OK && len==sizeof p;
    nvs_close(h);
    if(!ok || !p.slot || p.slot>2)return;
    PlatePin expected=pin_of(&plates,p.slot);
    PlateMap test;
    if(!clean || memcmp(&p,&expected,sizeof p) || !plate_complete(&plates.saved[p.slot-1]) ||
       !plate_effective(&plates.saved[p.slot-1],plates.trim[p.slot-1],&test)){
        (void)pin_save(&plates,0);return;
    }
    plates.pinned=plates.active=p.slot;
}
#else
static bool pin_save(const PlateBank *b,unsigned slot){(void)b;(void)slot;return false;}
#endif
