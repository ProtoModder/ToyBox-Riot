// Included once by card.c. Mount is read-only. Updates run only inside the
// existing transfer lease, in a separate directory on the approved card.
#include "macros.h"
#define MAC_DIR "0:/ALPHAMAC"
static const char *const mac_files[]={MAC_DIR "/SET0.BIN",MAC_DIR "/SET1.BIN"};
static portMUX_TYPE mac_lock=portMUX_INITIALIZER_UNLOCKED;
static MacroBank active_mac;
static int mac_slot=-1;

void macro_snapshot(MacroBank *out){
    portENTER_CRITICAL(&mac_lock);
    *out=active_mac;
    portEXIT_CRITICAL(&mac_lock);
}
bool macro_matches(uint32_t revision,uint32_t crc){
    portENTER_CRITICAL(&mac_lock);
    bool ok=active_mac.revision==revision && active_mac.crc==crc;
    portEXIT_CRITICAL(&mac_lock);
    return ok;
}
static void macro_publish(const MacroBank *b,int slot){
    portENTER_CRITICAL(&mac_lock);
    active_mac=*b;mac_slot=slot;
    portEXIT_CRITICAL(&mac_lock);
}
static bool mac_read(unsigned slot,MacroBank *b){
    FIL f;
    UINT n=0;
    if(f_open(&f,mac_files[slot],FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(*b) &&
        f_read(&f,b,sizeof(*b),&n)==FR_OK && n==sizeof(*b);
    return f_close(&f)==FR_OK && ok && b->revision && macro_valid(b);
}
void macro_mount(void){
    MacroBank chosen,candidate;
    int best=-1;
    macro_defaults(&chosen);
    if(card_status().state==SD_READY){
        for(int i=0;i<2;i++){
            if(mac_read(i,&candidate) && candidate.revision>chosen.revision){
                best=i;chosen=candidate;
            }
        }
    }
    macro_publish(&chosen,best);
}
unsigned macro_save(MacroBank *b,uint32_t base_crc){
    if(!macro_valid(b))return 422;
    if(!macro_matches(b->revision,base_crc) || b->revision==UINT32_MAX)return 409;
    CardStatus cs=card_status();
    if(cs.state!=SD_READY || !writable)return 503;
    if(cs.free<RESERVE+3*4096u)return 507;
    // Reject media changes and never overwrite the last verified slot.
    MacroBank check;
    if(mac_slot>=0 && (!mac_read(mac_slot,&check) ||
       memcmp(&check,&active_mac,sizeof(check))))return 409;
    int slot=mac_slot==0?1:0;
    if(mac_read(slot,&check) && check.revision>active_mac.revision)return 409;
    FRESULT mk=f_mkdir(MAC_DIR);
    if(mk!=FR_OK && mk!=FR_EXIST)return 507;
    b->revision++;
    b->crc=macro_crc(b);
    FIL f;
    UINT n=0;
    if(f_open(&f,mac_files[slot],FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)return 507;
    bool ok=f_write(&f,b,sizeof(*b),&n)==FR_OK && n==sizeof(*b) && f_sync(&f)==FR_OK;
    if(f_close(&f)!=FR_OK)ok=false;
    refresh_space();
    if(!ok || !writable || !mac_read(slot,&check) || memcmp(b,&check,sizeof(*b)))return 502;
    macro_publish(&check,slot);
    return 0;
}
