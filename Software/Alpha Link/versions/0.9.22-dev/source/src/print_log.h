#pragma once
// Accessed under the storage lease. One CRC-protected 512-byte sector per
// result. No clock on this board, so order is a monotonic sequence on SD.
// Never open this file for truncation or consume it as machine instructions.
#include <stddef.h>
#define PRINT_LOG STORE "/HISTORY.BIN"
enum { LOG_COUNT=32, LOG_MAGIC=0x314a4c41 };
typedef struct {
    uint32_t magic, number, phase, reason, layer, layers, elapsed, wall;
    uint32_t percent, filament, commands, size;
    char file[192];
    uint8_t zero[268];
    uint32_t checksum;
} PrintRecord;
_Static_assert(sizeof(PrintRecord)==512 && offsetof(PrintRecord,checksum)==508,"history v1");
extern size_t alpha_print_row(const PrintRecord*,char*,size_t);
static bool log_fault;
static uint32_t log_checksum(const PrintRecord *r){
    return esp_rom_crc32_le(0,(const uint8_t*)r,offsetof(PrintRecord,checksum));
}
static bool log_read(FIL *f,unsigned slot,PrintRecord *row){
    UINT n=0;
    return slot<LOG_COUNT && f_lseek(f,slot*512u)==FR_OK &&
        f_read(f,row,sizeof(*row),&n)==FR_OK && n==sizeof(*row);
}
static bool log_valid(const PrintRecord *r,unsigned slot){
    return r->magic==LOG_MAGIC && r->number && (r->number-1)%LOG_COUNT==slot &&
        r->checksum==log_checksum(r) && job_ended(r->phase);
}
// A missing sector, short last sector or damaged slot is never a result.
// Refuse to extend unexpected files or overwrite a foreign header.
static bool log_index(FIL *f,uint32_t *last){
    if(f_size(f)>LOG_COUNT*512u)return false;
    *last=0;
    PrintRecord r;
    for(unsigned i=0;i<f_size(f)/512u;i++){
        if(!log_read(f,i,&r))return false;
        if(log_valid(&r,i) && r.number>*last)*last=r.number;
    }
    return *last || !f_size(f);
}
#include "continuity.h"
static bool log_save(const JobView *job){
    PrintRecord r={.magic=LOG_MAGIC,.phase=job->phase,.reason=job->reason,
        .layer=job->layer,.layers=job->layers,.elapsed=job->elapsed,.wall=job->wall,
        .percent=job->percent,.filament=job->dynamic?job->filament:UINT32_MAX,
        .commands=job->done,.size=job->file_size};
    if(!card_filename(job->file_id,r.file))return false;
    FIL f;UINT n=0;
    if(f_open(&f,PRINT_LOG,FA_READ|FA_WRITE|FA_OPEN_ALWAYS)!=FR_OK)return false;
    uint32_t last;
    bool ok=log_index(&f,&last) && last<UINT32_MAX;
    if(ok){
        unsigned slot=last%LOG_COUNT;
        r.number=last+1;r.checksum=log_checksum(&r);
        ok=f_lseek(&f,slot*512u)==FR_OK &&
           f_write(&f,&r,sizeof(r),&n)==FR_OK && n==sizeof(r) && f_sync(&f)==FR_OK;
        if(ok){
            uint32_t check=r.checksum;
            ok=log_read(&f,slot,&r) && log_valid(&r,slot) && r.checksum==check;
        }
    }
    ok=f_close(&f)==FR_OK && ok;
    if(ok)journal_close(&r);
    return ok;
}
void card_record_print(const JobView *job){
    plate_offer(job);
    // Publish faults immediately. Never delay an emergency heater response
    // for card I/O. Only jobs that sent at least one command are recorded.
    if(job->source!=SOURCE_LOCAL || !job_ended(job->phase))return;
    const HeatCheck *off=&job->shutdown.off;
    if(job->reason==WHY_CUT || (job->shutdown.attempted &&
       (!off->sample || off->checks || off->target || off->drive))){
        log_fault=true;return;
    }
    if(!job->done){if(book.running.name[0])journal_close(NULL);return;}
    if(!log_save(job)){log_fault=true;journal_bad=true;}
    else refresh_space();
}
bool card_prints(PrintSink sink,void *context){
    FIL f;uint32_t last;
    int rc=f_open(&f,PRINT_LOG,FA_READ);
    if(rc==FR_NO_FILE)return sink(context,"{\"result\":{\"jobs\":[],\"write_error\":",log_fault?"true":"false") && journal_json(sink,context);
    if(rc!=FR_OK)return false;
    bool ok=log_index(&f,&last);
    if(ok)ok=sink(context,"{\"result\":{\"jobs\":[","");
    unsigned emitted=0;
    for(unsigned i=0;ok && i<last && i<LOG_COUNT;i++){
        unsigned slot=(last-1-i)%LOG_COUNT;
        PrintRecord row;char json[520];
        if(!log_read(&f,slot,&row)){ok=false;break;}
        if(!log_valid(&row,slot) || row.number!=last-i)continue;
        size_t n=alpha_print_row(&row,json,sizeof(json)-1);
        if(!n || n>=sizeof(json)){ok=false;break;}
        json[n]=0;
        ok=sink(context,emitted++?",":"",json);
    }
    return f_close(&f)==FR_OK && ok && sink(context,"],\"write_error\":",log_fault?"true":"false") && journal_json(sink,context);
}
