#pragma once
// Only the lease holder writes the card. Keep independent alternating copies
// so a torn profile write cannot destroy the last good reading.
typedef struct {
    uint32_t magic,generation,gauge;
    uint16_t bounds[4];
    PlateMap map;
    uint32_t crc;
} PlateRecord;
// V1 files have no gauge metadata. Preserve them for rollback and never
// assume that a map captured with an unknown spacer used 0.20 mm paper.
static const char *const plate_paths[]={STORE "/P20A0.BIN",STORE "/P20A1.BIN",STORE "/P20B0.BIN",STORE "/P20B1.BIN"};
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
static void plate_mount(void){
    PlateBank b={0};
    for(unsigned i=0;i<4;i++){
        PlateRecord r;
        if(plate_read(i,&r) && r.generation>plate_generation[i/2]){
            plate_generation[i/2]=r.generation;
            b.saved[i/2]=r.map;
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
        if(!j.z || j.z>9800 || !plate_here(j,n))return false;
        b.draft.z[n]=j.z;b.draft.mask|=1u<<n;b.last.mask&=~(1u<<n);break;
    case J_CLEAR:b.last=(PlateMap){0};b.draft=(PlateMap){0};break;
    case J_SAVE:
        if(n>1 || b.active==n+1 || !plate_save(n,b.draft))return false;
        b.saved[n]=b.draft;break;
    case J_LOAD:
        if(n>1 || !plate_complete(&b.saved[n]))return false;
        b.draft=b.saved[n];b.last=(PlateMap){0};break;
    case J_ENABLE:
        if(n>1 || !plate_complete(&b.saved[n]))return false;
        b.active=n+1;break;
    case J_OFF:b.active=0;break;
    default:return false;
    }
    if(j.op==J_ENABLE || j.op==J_OFF)card_forget_check();
    portENTER_CRITICAL(&lock);
    plates=b;
    portEXIT_CRITICAL(&lock);
    return true;
}
