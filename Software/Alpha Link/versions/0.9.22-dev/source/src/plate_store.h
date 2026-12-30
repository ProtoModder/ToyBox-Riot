#pragma once
// Only the lease holder writes the card. Keep independent alternating copies
// so a torn profile write cannot destroy the last good reading.
typedef struct {
    uint32_t magic,generation,gauge;
    uint16_t bounds[4];
    PlateMap map;
    uint32_t crc;
} PlateRecord;
// P10 is a new calibration bank, including independent trim generations.
// Do not import the folded-paper P20 bank or untagged legacy records.
static const char *const plate_paths[]={STORE "/P10A0.BIN",STORE "/P10A1.BIN",STORE "/P10B0.BIN",STORE "/P10B1.BIN"};
static PlateBank plates;
static uint32_t plate_generation[2];
static const uint16_t plate_rect[]={1000,1000,6500,7000};
static uint32_t plate_crc(const PlateRecord *r){
    return esp_rom_crc32_le(0,(const uint8_t*)r,offsetof(PlateRecord,crc));
}
PlateBank plate_view(void){
    portENTER_CRITICAL(&lock);
    PlateBank b=plates;
    portEXIT_CRITICAL(&lock);
    return b;
}
static bool plate_read(unsigned i,PlateRecord *r){
    FIL f;UINT n=0;
    if(f_open(&f,plate_paths[i],FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(*r) && f_read(&f,r,sizeof(*r),&n)==FR_OK && n==sizeof(*r);
    return f_close(&f)==FR_OK && ok && r->magic==0x324d4c41u+i/2 &&
        r->gauge==alpha_plate_gauge() && r->generation && (r->generation&1)==(i&1) && r->crc==plate_crc(r) &&
        !memcmp(r->bounds,plate_rect,sizeof(plate_rect)) && plate_complete(&r->map);
}
// Sidecar records leave both original measurement files untouched.
// A new measurement generation always starts with zero print offset.
typedef struct {
    uint32_t magic,profile,sequence;
    int32_t trim;
    uint32_t crc;
} TrimRecord;
static const char *const trim_paths[]={STORE "/P10ZA0.BIN",STORE "/P10ZA1.BIN",STORE "/P10ZB0.BIN",STORE "/P10ZB1.BIN"};
static uint32_t trim_sequence[2];
static uint32_t trim_crc(const TrimRecord *r){
    return esp_rom_crc32_le(0,(const uint8_t*)r,offsetof(TrimRecord,crc));
}
static bool trim_read(unsigned i,TrimRecord *r){
    FIL f;UINT n=0;
    if(f_open(&f,trim_paths[i],FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(*r) && f_read(&f,r,sizeof(*r),&n)==FR_OK && n==sizeof(*r);
    return f_close(&f)==FR_OK && ok && r->magic==0x31545a41u+i/2 &&
        r->profile && r->profile==plate_generation[i/2] && r->sequence &&
        (r->sequence&1)==(i&1) && r->crc==trim_crc(r);
}
static bool trim_save(unsigned slot,int value){
    uint32_t seq=trim_sequence[slot]+1;
    if(!seq || !plate_generation[slot])return false;
    unsigned i=slot*2+(seq&1);
    TrimRecord r={.magic=0x31545a41u+slot,.profile=plate_generation[slot],.sequence=seq,.trim=value},verify;
    r.crc=trim_crc(&r);
    FIL f;UINT n=0;
    if(f_open(&f,trim_paths[i],FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)return false;
    bool ok=f_write(&f,&r,sizeof(r),&n)==FR_OK && n==sizeof(r) && f_sync(&f)==FR_OK;
    if(f_close(&f)!=FR_OK || !ok || !trim_read(i,&verify) || memcmp(&r,&verify,sizeof(r)))return false;
    trim_sequence[slot]=seq;
    return true;
}
static void plate_mount(void){
    memset(plate_generation,0,sizeof plate_generation);
    memset(trim_sequence,0,sizeof trim_sequence);
    PlateBank b={0};
    for(unsigned i=0;i<4;i++){
        PlateRecord r;
        if(plate_read(i,&r) && r.generation>plate_generation[i/2]){
            plate_generation[i/2]=r.generation;
            b.saved[i/2]=r.map;
        }
    }
    for(unsigned i=0;i<4;i++){
        unsigned slot=i/2;
        TrimRecord r;PlateMap test;
        if(trim_read(i,&r) && r.sequence>trim_sequence[slot] &&
           plate_effective(&b.saved[slot],r.trim,&test)){
            trim_sequence[slot]=r.sequence;
            b.trim[slot]=(int16_t)r.trim;
        }
    }
    portENTER_CRITICAL(&lock);
    plates=b; // Boot never auto-enables a potentially stale plate.
    portEXIT_CRITICAL(&lock);
}
static bool plate_save(unsigned slot,PlateMap map){
    uint32_t generation=plate_generation[slot]+1;
    if(!generation || !plate_complete(&map))return false;
    unsigned i=slot*2+(generation&1);
    PlateRecord r={.magic=0x324d4c41u+slot,.generation=generation,.gauge=alpha_plate_gauge(),.map=map},verify;
    memcpy(r.bounds,plate_rect,sizeof(plate_rect));
    r.crc=plate_crc(&r);
    FIL f;UINT n=0;
    if(f_open(&f,plate_paths[i],FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)return false;
    bool ok=f_write(&f,&r,sizeof(r),&n)==FR_OK && n==sizeof(r) && f_sync(&f)==FR_OK;
    if(f_close(&f)!=FR_OK || !ok || !plate_read(i,&verify) || memcmp(&r,&verify,sizeof(r)))return false;
    plate_generation[slot]=generation;
    return true;
}
// Only applied Live Z can be offered. The suggestion is RAM-only and
// tied to this profile. A separate explicit save writes the absolute total.
static void plate_offer(const JobView *job){
    PlateBank b=plate_view();
    int total=(int)job->z_saved+job->z_applied;
    PlateMap test;
    bool usable=job->source==SOURCE_LOCAL && job->dynamic && job->done &&
        (job->phase==JOB_DONE || job->phase==JOB_CANCELLED) && !job->reason && !job->first_fault &&
        job->z_applied && b.active && b.active<=2 && b.active==job->mesh_profile &&
        b.trim[b.active-1]==job->z_saved && plate_effective(&b.saved[b.active-1],total,&test);
    portENTER_CRITICAL(&lock);
    plates.offer_slot=usable?b.active:0;
    plates.offer_trim=usable?total:0;
    portEXIT_CRITICAL(&lock);
}
#include "plate_pin.h"
bool plate_update(Jog j){
    PlateBank b=plate_view();
    unsigned n=j.arg;
    switch(j.op){
    // A completed fine move is useful for comparison only. It cannot
    // populate a printable map, change a slot or satisfy a missing mark.
    case J_UP:case J_DOWN:{
        int i=plate_at(j);
        if(i<0 || j.arg>=100 || j.z>9800)return false;
        b.last.z[i]=j.z;b.last.mask|=1u<<i;break;
    }
    case J_MARK:
        if(n>=9 || !j.z || j.z>9800 || !plate_here(j,n) ||
           !(b.last.mask&(1u<<n)) || b.last.z[n]!=j.z)return false;
        b.draft.z[n]=j.z;b.draft.mask|=1u<<n;b.last.mask&=~(1u<<n);break;
    case J_CLEAR:b.last=(PlateMap){0};b.draft=(PlateMap){0};break;
    case J_SAVE:
        if(n>1 || b.active==n+1 || !plate_save(n,b.draft))return false;
        b.saved[n]=b.draft;b.trim[n]=0;trim_sequence[n]=0;break;
    case J_LOAD:
        if(n>1 || !plate_complete(&b.saved[n]))return false;
        b.draft=b.saved[n];b.last=(PlateMap){0};break;
    case J_PIN:
        if(n>2 || (n && (b.active!=n || !plate_complete(&b.saved[n-1]))) || !pin_save(&b,n))return false;
        b.pinned=n;break;
    case J_ENABLE:
        if(n>1 || !plate_complete(&b.saved[n]))return false;
        b.active=n+1;break;
    case J_OFF:b.active=0;break;
    case J_RECENTER:{
        int value;
        if(!plate_center_value(&b,j,n,&value))return false;
        if(value!=b.trim[n] && !trim_save(n,value))return false;
        b.trim[n]=(int16_t)value;
        break;
    }
    case J_SET_A:case J_SET_B:
    case J_CLOSER:case J_FARTHER:case J_ZERO:{
        bool exact=j.op==J_SET_A || j.op==J_SET_B;
        if(exact && (b.active!=j.op-J_SET_A+1 || !n || n>=19600))return false;
        if(!b.active || b.active>2 || (!exact && (j.op==J_ZERO?n!=0:n!=1 && n!=5 && n!=10)))return false;
        unsigned slot=b.active-1;
        int value=exact?(int)n-9800:j.op==J_ZERO?0:b.trim[slot]+(j.op==J_CLOSER?-(int)n:(int)n);
        PlateMap test;
        if(!plate_effective(&b.saved[slot],value,&test))return false;
        if(value==b.trim[slot])return true;
        if(!trim_save(slot,value))return false;
        b.trim[slot]=(int16_t)value;
        break;
    }
    default:return false;
    }
    if(b.pinned && b.pinned!=b.active){
        if(!pin_save(&b,0))return false;
        b.pinned=0;
    }else if(b.pinned && (j.op==J_RECENTER || (j.op>=J_CLOSER && j.op<=J_ZERO) || j.op==J_SET_A || j.op==J_SET_B)){
        if(!pin_save(&b,b.active))b.pinned=0;
    }
    if(j.op>=J_SAVE && j.op!=J_LOAD){b.offer_slot=0;b.offer_trim=0;}
    if(j.op>=J_ENABLE)card_forget_check();
    portENTER_CRITICAL(&lock);
    plates=b;
    portEXIT_CRITICAL(&lock);
    return true;
}
