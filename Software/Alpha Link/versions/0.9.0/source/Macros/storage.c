// Memory-backed FatFs shim. Exercise the production mount and save paths.
#include <assert.h>
#include <stdio.h>
#include "macros.h"
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
typedef struct {unsigned state,free;} CardStatus;
enum {SD_READY=1, RESERVE=2097152, FA_READ=1, FA_WRITE=2, FA_CREATE_ALWAYS=4, FR_OK=0, FR_EXIST=1};
typedef unsigned UINT;
typedef int FRESULT;
typedef int FIL;
static int writable=1, fault;
static struct {unsigned n; MacroBank data;} files[2];
static CardStatus media={SD_READY,8000000};
static CardStatus card_status(void){return media;}
static void refresh_space(void){}
static int f_mkdir(const char *path){assert(!strcmp(path,"0:/ALPHAMAC"));return FR_EXIST;}
static int f_open(FIL *f,const char *p,int flags){
    *f=!strcmp(p,"0:/ALPHAMAC/SET1.BIN");
    assert(*f || !strcmp(p,"0:/ALPHAMAC/SET0.BIN"));
    if(flags==FA_READ)return files[*f].n?0:1;
    assert(flags==(FA_WRITE|FA_CREATE_ALWAYS));files[*f].n=0;return 0;
}
static unsigned f_size(FIL *f){return files[*f].n;}
static int f_close(FIL *f){return 0;}
static int f_read(FIL *f,void *buf,UINT len,UINT *n){
    assert(len==files[*f].n);memcpy(buf,&files[*f].data,len);*n=len;return 0;
}
static int f_write(FIL *f,const void *buf,UINT len,UINT *n){
    *n=files[*f].n=fault==1?len/2:len;
    memcpy(&files[*f].data,buf,*n);
    if(fault==2)files[*f].data.crc++;
    return 0;
}
static int f_sync(FIL *f){return 0;}
#include "macro_store.h"
int main(void){
    MacroBank b,orig;
    macro_mount();macro_snapshot(&orig);assert(!orig.revision && macro_valid(&orig));
    FILE *out=fopen("defaults.alm","wb");assert(out && fwrite(&orig,1,400,out)==400);fclose(out);
    for(int i=0;i<3200;i++){
        b=orig;((unsigned char *)&b)[i/8]^=1<<(i%8);
        assert(!macro_valid(&b));
    }
    b=orig;b.items[0].steps[0].op=99;b.crc=macro_crc(&b);assert(macro_save(&b,orig.crc)==422);
    b=orig;b.items[1].count=2;b.items[1].steps[1].op=MC_COOL;
    b.crc=macro_crc(&b);assert(!macro_valid(&b));
    b=orig;b.items[3].steps[0].mm=6;b.crc=macro_crc(&b);assert(!macro_valid(&b));
    b=orig;b.items[3].steps[0].mm=1;b.crc=macro_crc(&b);
    writable=0;assert(macro_save(&b,orig.crc)==503);writable=1;
    media.free=RESERVE;assert(macro_save(&b,orig.crc)==507);media.free=8000000;
    assert(macro_save(&b,orig.crc+1)==409);
    assert(!macro_save(&b,orig.crc));assert(mac_slot==0 && b.revision==1);
    assert(macro_save(&orig,orig.crc)==409);
    for(fault=1;fault<=2;fault++){
        MacroBank tmp=b;assert(macro_save(&tmp,b.crc)==502);
        macro_mount();assert(macro_matches(b.revision,b.crc));
    }
    fault=0;b.items[3].steps[0].mm=4;b.crc=macro_crc(&b);
    assert(!macro_save(&b,active_mac.crc));macro_mount();
    assert(mac_slot==1 && active_mac.revision==2 && active_mac.items[3].steps[0].mm==4);
    files[1].data.crc++;macro_mount();
    assert(active_mac.revision==1 && active_mac.items[3].steps[0].mm==1);
    files[0].n=9;macro_mount();assert(macro_matches(0,orig.crc));
    puts("PASS CRC 3200 single-bit flips, invalid ops, ordering, read-only, capacity, conflicts, short writes and recovery");
    return 0;
}
