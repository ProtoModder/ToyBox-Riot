// FAT16 store on the approved LCD card. The display reads RAM snapshots,
// and all file mutation runs on the single transfer worker after mounting.
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdatomic.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include "card.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_rom_crc.h"
#include "sdmmc_cmd.h"
#include "driver/gpio.h"
#include "driver/sdmmc_host.h"
#include "ff.h"
#include "diskio_impl.h"
#include "diskio_sdmmc.h"
#include "mbedtls/sha256.h"
#define STORE "0:/ALPHAJOB"
#define MARK "ALPHA LINK REVIEW STORE 1\r\n"
#define RESERVE (2u*1024*1024)
#define LIMIT (110u*1024*1024)
#define MAGIC 0x374b4c41u
static sdmmc_card_t card;
static FATFS fs;
static atomic_bool writable;
static uint32_t next_id;
static portMUX_TYPE lock=portMUX_INITIALIZER_UNLOCKED;
static CardStatus status;
typedef struct {uint32_t magic,seq;Entry item;uint8_t sha[32];uint32_t crc;} Record;
typedef struct {char name[168],checksum[65];uint8_t ignored;} Form;
_Static_assert(sizeof(Record)==248 && sizeof(Form)==234 && FF_MAX_SS==512,"wire and FAT sector");
static Record jobs[MAX_JOBS];
extern unsigned alpha_form(void*,const char*,size_t,uint8_t*,Form*);
static uint32_t crc(const Record *r){
    return esp_rom_crc32_le(0,(const uint8_t*)r,offsetof(Record,crc));
}
static void paths(uint32_t seq,char *g,char *idx){
    snprintf(g,36,STORE "/%08" PRIX32 ".GCO",seq);
    snprintf(idx,36,STORE "/%08" PRIX32 ".IDX",seq);
}
CardStatus card_status(void){
    portENTER_CRITICAL(&lock);
    CardStatus s=status;
    portEXIT_CRITICAL(&lock);
    return s;
}
static void set_state(unsigned mode){
    portENTER_CRITICAL(&lock);
    status.state=mode;
    status.generation++;
    if(mode!=SD_READY)status.limit=0;
    portEXIT_CRITICAL(&lock);
}
static void refresh_space(void){
    DWORD clusters=0;FATFS *info=NULL;
    if(f_getfree("0:",&clusters,&info)!=FR_OK || info!=&fs || clusters>30464){
        writable=false;set_state(SD_FAULT);return;
    }
    uint32_t bytes=clusters*4096u;
    uint32_t avail=bytes>RESERVE?bytes-RESERVE:0;
    portENTER_CRITICAL(&lock);
    status.free=bytes;
    status.limit=status.count>=MAX_JOBS?0:(avail<LIMIT?avail:LIMIT);
    portEXIT_CRITICAL(&lock);
}
#include "macro_store.h"
static bool find_job(const char *name,Record *out){
    bool ok=false;
    portENTER_CRITICAL(&lock);
    for(int i=0;i<status.count;i++)if(!strcmp(jobs[i].item.name,name)){
        *out=jobs[i];ok=true;break;
    }
    portEXIT_CRITICAL(&lock);
    return ok;
}
bool card_lookup(const char *name,Entry *out){
    Record r;
    if(!find_job(name,&r))return false;
    *out=r.item;return true;
}
bool card_filename(const char *id,char out[192]){
    bool found=false;
    portENTER_CRITICAL(&lock);
    for(unsigned i=0;i<status.count;i++){
        if(memcmp(jobs[i].item.name,id,16))continue;
        memcpy(out,jobs[i].item.name,192);found=true;break;
    }
    portEXIT_CRITICAL(&lock);
    return found;
}
bool card_entry(unsigned i,Entry *out){
    portENTER_CRITICAL(&lock);
    bool ok=i<status.count;
    if(ok)*out=jobs[status.count-1-i].item;
    portEXIT_CRITICAL(&lock);
    return ok;
}
void card_page(Catalog *d,unsigned page,const char *id){
    memset(d,0,offsetof(Catalog,tiledata));
    memcpy(d->magic,"AL03",4);
    d->total=card_status().count;
    if(page*3>=d->total)page=d->total?(d->total-1)/3:0;
    d->index=page;
    bool detail=false;
    if(*id){
        for(unsigned i=0;i<d->total;i++){
            Entry e;if(!card_entry(i,&e))break;
            if(!memcmp(e.name,id,16)){detail=true;page=i;break;}
        }
    }
    d->detail=detail;
    for(unsigned k=0;k<(detail?1:3);k++){
        Entry e;if(!card_entry(detail?page:page*3+k,&e))break;
        Item *it=&d->row[k];
        memcpy(it->id,e.name,16);
        snprintf(it->name,sizeof(it->name),"%.71s",e.name+17);
        snprintf(it->duration,sizeof(it->duration),"%" PRIu32 " KiB",(e.size+1023)/1024);
        if(e.layers)snprintf(it->layers,sizeof(it->layers),"%" PRIu32,e.layers);
        memcpy(it->filament,"SD card",8);
    }
}
static int lastcmd = -1;
static esp_err_t guarded_io(int slot,sdmmc_command_t *c) {
    if(!c || slot!=1)return ESP_ERR_INVALID_ARG;
    // Skip the IDF driver's non-applicable SDIO reset entirely.
    if(c->opcode==52){return ESP_ERR_TIMEOUT;}
    // The provisioning tool is separate. Field firmware can never write
    // the MBR, boot sector or reserved sectors, and issues no erase commands.
    if(c->opcode==24 || c->opcode==25){
        unsigned sector=c->arg/512;
        if(!writable||!c->data||!c->datalen||c->datalen%512||c->arg%512||
           sector<2056||sector>=245760||c->datalen/512>245760-sector||
           (c->flags & SCF_CMD_READ))return ESP_ERR_NOT_SUPPORTED;
        return sdmmc_host_do_transaction(slot,c);
    }
    bool allowed=false;
    switch(c->opcode) {
        case 0: case 2: case 3: case 5: case 7: case 8: case 9: case 12:
        case 13: case 16: case 17: case 18: case 41: case 51: case 55: allowed=true;break;
        case 6: allowed=lastcmd==55 && c->arg==0 && c->datalen==0;break; // ACMD6 one data line only
    }
    if(!allowed || ((c->data||c->datalen) && !(c->flags & SCF_CMD_READ))) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    lastcmd=c->opcode;
    return sdmmc_host_do_transaction(slot,c);
}

static bool read_record(uint32_t id,Record *r){
    char g[36],idx[36];paths(id,g,idx);
    FIL f;UINT n=0;FILINFO file;
    if(f_open(&f,idx,FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(*r)&&f_read(&f,r,sizeof(*r),&n)==FR_OK && n==sizeof(*r);
    if(f_close(&f)!=FR_OK||!ok||r->magic!=MAGIC||r->seq!=id||r->crc!=crc(r))return false;
    char *s=r->item.name;
    if(!memchr(s,0,sizeof(r->item.name))||strlen(s)<20||s[16]!='_'||!r->item.size||r->item.size>LIMIT)return false;
    for(int i=0;s[i];i++){
        if(i<16 && !isxdigit((unsigned char)s[i]))return false;
        if(!isalnum((unsigned char)s[i])&&!strchr("._-",s[i]))return false;
    }
    return f_stat(g,&file)==FR_OK && !(file.fattrib&AM_DIR) && file.fsize==r->item.size;
}
static bool load_index(void){
    FF_DIR dir;FILINFO item;
    if(f_opendir(&dir,STORE)!=FR_OK)return false;
    bool ok=true;
    for(;;){
        if(f_readdir(&dir,&item)!=FR_OK){ok=false;break;}
        char *s=item.fname;
        if(!*s)break;
        if(strlen(s)!=12||s[8]!='.'||item.fattrib&AM_DIR)continue;
        char *end=NULL;
        uint32_t id=strtoul(s,&end,16);
        if(end!=s+8||!id||id>=0xfffffffeu)continue;
        if(next_id<=id)next_id=id+1;
        if(strcmp(s+9,"IDX"))continue;
        Record r;if(!read_record(id,&r))continue;
        if(status.count>=MAX_JOBS){ok=false;break;}
        unsigned j=status.count;
        while(j&&jobs[j-1].seq>id){jobs[j]=jobs[j-1];j--;}
        jobs[j]=r;status.count++;
    }
    return f_closedir(&dir)==FR_OK&&ok;
}
static bool mount_known(void){
    sdmmc_host_t h=SDMMC_HOST_DEFAULT();
    h.slot=1;h.flags=SDMMC_HOST_FLAG_1BIT|SDMMC_HOST_FLAG_DEINIT_ARG;
    h.max_freq_khz=20000;h.do_transaction=guarded_io;
    sdmmc_slot_config_t s=SDMMC_SLOT_CONFIG_DEFAULT();s.width=1;
    s.flags=SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    gpio_pullup_en(GPIO_NUM_13);
    if(sdmmc_host_init()!=ESP_OK||sdmmc_host_init_slot(1,&s)!=ESP_OK||sdmmc_card_init(&h,&card)!=ESP_OK)return false;
    if(!card.is_mem||card.is_mmc||card.is_sdio||card.log_bus_width||card.csd.sector_size!=512||
        card.csd.capacity!=245760||card.csd.csd_ver!=0||card.ocr&(1UL<<30)||card.cid.mfg_id!=3||
        card.cid.oem_id!=0x5344||memcmp(card.cid.name,"SS04G",5))return false;
    uint8_t sec[512] __attribute__((aligned(16)));
    if(sdmmc_read_sectors(&card,sec,0,1)!=ESP_OK||memcmp(sec+440,"7PLA",4)||sec[450]!=6||sec[510]!=85||sec[511]!=170)return false;
    if(sdmmc_read_sectors(&card,sec,2048,1)!=ESP_OK||memcmp(sec+39,"7PLA",4)||memcmp(sec+54,"FAT16   ",8))return false;
    ff_diskio_register_sdmmc(0,&card);
    if(f_mount(&fs,"0:",1)!=FR_OK||fs.fs_type!=FS_FAT16||fs.csize!=8||fs.volbase!=2048||fs.database!=2328||fs.n_fats!=2)return false;
    FIL f;UINT n=0;
    if(f_open(&f,"0:/ALPHA.OK",FA_READ)!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(MARK)-1 && f_read(&f,sec,sizeof(MARK)-1,&n)==FR_OK && n==sizeof(MARK)-1 && !memcmp(sec,MARK,n);
    if(f_close(&f)!=FR_OK||!ok)return false;
    next_id=1;
    return load_index();
}
static void journal_mount(void);
static bool journal_clean_boot(void);
#include "plate_store.h"
void card_init(void){
    if(!mount_known()){set_state(SD_OFF);return;}
    plate_mount();
    writable=true;
    journal_mount();
#ifdef ESP_PLATFORM
    plate_restore(journal_clean_boot());
#endif
    set_state(SD_READY);
    refresh_space();
}


// One upload worker. The index record is the commit point and is created
// only after the plain G-code file was closed, reopened and hashed again.
typedef struct {
    httpd_req_t *req; FIL file; mbedtls_sha256_context hash;
    size_t remaining,total,limit; int64_t end;
} Transfer;
int card_receive(Transfer *t,uint8_t *p,size_t cap){
    if(!t->remaining)return 0;
    if(esp_timer_get_time()>=t->end)return -1;
    int n=httpd_req_recv(t->req,(char*)p,t->remaining<cap?t->remaining:cap);
    if(n<=0)return -1;
    t->remaining-=n;
    return n;
}
int card_append(Transfer *t,const uint8_t *p,size_t n){
    if(n>t->limit-t->total)return 507;
    UINT done;
    if(f_write(&t->file,p,n,&done)!=FR_OK||done!=n)return 507;
    if(mbedtls_sha256_update(&t->hash,p,n))return 502;
    t->total+=n;
    return 0;
}
static bool verify_file(const char *path,const Record *r,uint8_t *b){
    FIL f;uint8_t digest[32];
    if(f_open(&f,path,FA_READ)!=FR_OK)return false;
    mbedtls_sha256_context h;mbedtls_sha256_init(&h);
    bool ok=f_size(&f)==r->item.size && !mbedtls_sha256_starts(&h,0);
    size_t sent=0;
    while(ok&&sent<r->item.size){
        UINT got;
        ok=f_read(&f,b,4096,&got)==FR_OK&&got>0&&!mbedtls_sha256_update(&h,b,got);
        if(ok)sent+=got;
        if(!(sent%131072))vTaskDelay(1);
    }
    ok=ok&&sent==r->item.size&&!mbedtls_sha256_finish(&h,digest)&&!memcmp(digest,r->sha,32);
    mbedtls_sha256_free(&h);
    return f_close(&f)==FR_OK&&ok;
}
unsigned card_upload(httpd_req_t *req,const char *mime,Entry *entry,uint8_t *scratch){
    CardStatus s=card_status();
    if(!writable||s.state!=SD_READY)return 503;
    if(!s.limit||next_id>=0xfffffffeu||req->content_len>s.limit+65536u)return 507;
    Record rec={.magic=MAGIC,.seq=next_id++};
    char path[36],idx[36];paths(rec.seq,path,idx);
    Transfer t={.req=req,.remaining=req->content_len,.limit=s.limit,.end=esp_timer_get_time()+900000000LL};
    if(f_open(&t.file,path,FA_WRITE|FA_CREATE_NEW)!=FR_OK){refresh_space();return 507;}
    Form form={0};
    mbedtls_sha256_init(&t.hash);
    unsigned err=mbedtls_sha256_starts(&t.hash,0)?502:alpha_form(&t,mime,strlen(mime),scratch,&form);
    if(!err && (t.remaining||!t.total||!form.name[0]))err=400;
    if(!err && mbedtls_sha256_finish(&t.hash,rec.sha))err=502;
    mbedtls_sha256_free(&t.hash);
    if(!err&&f_sync(&t.file)!=FR_OK)err=507;
    if(f_close(&t.file)!=FR_OK)err=507;
    if(!err&&form.checksum[0]){
        const char *hex="0123456789abcdef";
        for(int i=0;i<32;i++)
            if(hex[rec.sha[i]>>4]!=form.checksum[2*i]||hex[rec.sha[i]&15]!=form.checksum[2*i+1])err=422;
    }
    rec.item.size=t.total;
    // A random suffix prevents stale IDs from matching after a reboot and deletion.
    snprintf(rec.item.name,sizeof(rec.item.name),"%08" PRIx32 "%08" PRIx32 "_%.167s",rec.seq,esp_random(),form.name);
    rec.crc=crc(&rec);
    if(!err&&!verify_file(path,&rec,scratch))err=502;
    bool created=false;
    if(!err){
        if(f_open(&t.file,idx,FA_WRITE|FA_CREATE_NEW)!=FR_OK)err=507;
        else{
            created=true;
            UINT n;
            if(f_write(&t.file,&rec,sizeof(rec),&n)!=FR_OK||n!=sizeof(rec)||f_sync(&t.file)!=FR_OK)err=507;
            if(f_close(&t.file)!=FR_OK)err=507;
            Record check;
            if(!err&&(!read_record(rec.seq,&check)||memcmp(&check,&rec,sizeof(check))))err=502;
        }
    }
    if(err){
        if(created)f_unlink(idx);
        f_unlink(path);
        refresh_space();
        return err;
    }
    portENTER_CRITICAL(&lock);
    jobs[status.count++]=rec;status.generation++;
    portEXIT_CRITICAL(&lock);
    *entry=rec.item;
    refresh_space();
    return 0;
}
unsigned card_download(httpd_req_t *r,const char *name,uint8_t *scratch){
    Record rec;
    if(!find_job(name,&rec))return 404;
    char path[36],idx[36];paths(rec.seq,path,idx);
    FIL file;
    if(f_open(&file,path,FA_READ)!=FR_OK)return 503;
    if(f_size(&file)!=rec.item.size){f_close(&file);return 502;}
    httpd_resp_set_type(r,"application/octet-stream");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"Content-Disposition","attachment");
    httpd_resp_set_hdr(r,"Connection","close");
    size_t sent=0;
    while(sent<rec.item.size){
        UINT n;
        if(f_read(&file,scratch,4096,&n)!=FR_OK||!n||httpd_resp_send_chunk(r,(const char*)scratch,n)!=ESP_OK)break;
        sent+=n;
    }
    f_close(&file);
    if(sent==rec.item.size)httpd_resp_send_chunk(r,NULL,0);
    return 0;
}
#include "checked_sd.h"
unsigned card_remove(const char *name){
    // Canonical file ID is required. Client input never becomes a disk path.
    Record rec;if(!find_job(name,&rec))return 404;
    char path[36],idx[36];paths(rec.seq,path,idx);
    Record check;
    if(!read_record(rec.seq,&check)||memcmp(&check,&rec,sizeof(rec)))return 502;
    if(f_unlink(idx)!=FR_OK)return 502;
    if(rec.seq==checked.file.seq)clear_check();
    portENTER_CRITICAL(&lock);
    for(int i=0;i<status.count;i++)if(jobs[i].seq==rec.seq){
        status.count--;
        memmove(jobs+i,jobs+i+1,(status.count-i)*sizeof(Record));
        status.generation++;
        break;
    }
    portEXIT_CRITICAL(&lock);
    bool ok=f_unlink(path)==FR_OK;
    refresh_space();
    return ok?0:502;
}

#include "sd_plan.h"
#include "print_log.h"
