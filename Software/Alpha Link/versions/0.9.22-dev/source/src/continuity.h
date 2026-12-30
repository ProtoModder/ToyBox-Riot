#pragma once
// The SD lease owner calls these functions. Records are observations only.
// Never restore machine position, motion state, heater targets or a stream.
typedef struct {
    char name[192];
    uint8_t mesh;
    int16_t offset;
    uint32_t layer,layers,line,elapsed;
} RunMark;
typedef struct {
    uint32_t magic,seq,logged,first,success,failed,canceled,interrupted,longest;
    uint32_t unknown_filament;
    uint64_t seconds,extruded;
    RunMark running,previous;
    uint8_t reserved[28];
    uint32_t checksum;
} Journal;
_Static_assert(sizeof(Journal)==512 && offsetof(Journal,checksum)==508,"one sector per journal copy");
static Journal book;
static bool journal_bad,journal_loaded,journal_recovered;
static bool journal_clean_boot(void){return journal_loaded && !journal_bad && !journal_recovered;}
static const char *const journal_paths[]={STORE "/USAGE0.BIN",STORE "/USAGE1.BIN"};
static uint32_t journal_crc(const Journal *r){
    return esp_rom_crc32_le(0,(const uint8_t*)r,offsetof(Journal,checksum));
}
static bool journal_read(unsigned i,Journal *r,bool *present){
    FIL f;UINT n=0;
    int rc=f_open(&f,journal_paths[i],FA_READ);
    if(rc!=FR_NO_FILE)*present=true;
    if(rc!=FR_OK)return false;
    bool ok=f_size(&f)==sizeof(*r) && f_read(&f,r,sizeof(*r),&n)==FR_OK && n==sizeof(*r);
    return f_close(&f)==FR_OK && ok && r->magic==0x324a4c41 && r->seq && (r->seq&1)==i &&
        r->checksum==journal_crc(r) && 
        !r->running.name[191] && !r->previous.name[191];
}
static bool journal_write(void){
    if(journal_bad || !journal_loaded || book.seq==UINT32_MAX)return false;
    unsigned i=(++book.seq)&1;
    FIL f;UINT n=0;book.checksum=journal_crc(&book);
    bool ok=f_open(&f,journal_paths[i],FA_WRITE|FA_OPEN_ALWAYS)==FR_OK;
    if(ok){
        ok=f_size(&f)<=sizeof(book) && f_write(&f,&book,sizeof(book),&n)==FR_OK &&
           n==sizeof(book) && f_sync(&f)==FR_OK;
        ok=f_close(&f)==FR_OK && ok;
    }
    if(!ok)journal_bad=true;
    return ok;
}
static void count_result(const PrintRecord *r){
    if(!book.first)book.first=r->number;
    book.logged=r->number;
    book.seconds+=r->elapsed;
    if(r->phase==JOB_DONE){
        book.success++;
        if(r->elapsed>book.longest)book.longest=r->elapsed;
    }else if(r->phase==JOB_CANCELLED)book.canceled++;
    else book.failed++;
    if(r->filament!=UINT32_MAX)book.extruded+=r->filament;
    else book.unknown_filament++;
}
// Import the readable history tail once, then catch up if power was lost
// between the history commit and the journal commit.
static void journal_mount(void){
    journal_bad=false;journal_recovered=false;
    memset(&book,0,sizeof book);book.magic=0x324a4c41;
    bool seen=false; Journal readback;
    for(unsigned i=0;i<2;i++)
        if(journal_read(i,&readback,&seen) && readback.seq>book.seq)book=readback;
    journal_loaded=true;journal_bad=seen && !book.seq;
    if(journal_bad)return;
    FIL f;uint32_t last=0;int rc=f_open(&f,PRINT_LOG,FA_READ);
    if(rc==FR_OK){
        if(!log_index(&f,&last) || last<book.logged)journal_bad=true;
        uint32_t count=last>LOG_COUNT?LOG_COUNT:last;
        for(unsigned k=count;k && !journal_bad;k--){
            uint32_t num=last-k+1; unsigned slot=(num-1)%LOG_COUNT;
            if(num<=book.logged)continue;
            PrintRecord row;
            if(!log_read(&f,slot,&row) || !log_valid(&row,slot) || row.number!=num){
                journal_bad=true;break;
            }
            if(book.running.name[0] && !strncmp(book.running.name,row.file,sizeof row.file))
                memset(&book.running,0,sizeof book.running);
            count_result(&row);
        }
        if(f_close(&f)!=FR_OK)journal_bad=true;
    }else if(rc!=FR_NO_FILE || book.logged)journal_bad=true;
    if(book.running.name[0] && !journal_bad){
        journal_recovered=true;book.previous=book.running;book.interrupted++;
        memset(&book.running,0,sizeof book.running);
        journal_write();
    }
}
void card_checkpoint(const JobView *j,uint32_t completed){
    if(!journal_loaded || journal_bad || j->source!=SOURCE_LOCAL)return;
    RunMark *m=&book.running;
    if(!m->name[0]){
        if(!card_filename(j->file_id,m->name)){journal_bad=true;return;}
        m->layers=j->layers;m->mesh=j->mesh_profile;
    }
    if(strncmp(m->name,j->file_id,16))return;
    m->offset=(int16_t)(j->z_saved+j->z_applied);
    m->layer=completed;m->line=j->plan_line;m->elapsed=j->elapsed;
    (void)journal_write();
}
static void journal_close(const PrintRecord *row){
    if(journal_bad || !journal_loaded)return;
    if(row && row->number>book.logged)count_result(row);
    memset(&book.running,0,sizeof book.running);
    journal_write();
}
static bool journal_json(PrintSink sink,void *ctx){
    char json[768];
    const RunMark *m=&book.previous;
    // Card names are restricted by the upload parser. Still refuse unsafe
    // output if the storage format is ever changed.
    for(const unsigned char *s=(const unsigned char*)m->name;*s;s++)
        if(!isalnum(*s) && !strchr("_.-",*s))return false;
    int n=snprintf(json,sizeof json,
        ",\"usage\":{\"first\":%lu,\"last\":%lu,\"complete\":%lu,\"error\":%lu,\"canceled\":%lu,"
        "\"interrupted\":%lu,\"longest\":%lu,\"seconds\":%llu,\"filament_um\":%llu,\"unmeasured\":%lu,"
        "\"fault\":%s,\"previous\":{\"name\":\"%s\",\"completed\":%lu,\"layers\":%lu,"
        "\"next_line\":%lu,\"elapsed\":%lu,\"mesh\":%u,\"offset\":%d}}}}",
        (unsigned long)book.first,(unsigned long)book.logged,(unsigned long)book.success,
        (unsigned long)book.failed,(unsigned long)book.canceled,(unsigned long)book.interrupted,
        (unsigned long)book.longest,(unsigned long long)book.seconds,
        (unsigned long long)(book.extruded/100),(unsigned long)book.unknown_filament,
        journal_bad?"true":"false",m->name,(unsigned long)m->layer,(unsigned long)m->layers,
        (unsigned long)m->line,(unsigned long)m->elapsed,(unsigned)m->mesh,(int)m->offset);
    return n>0 && n<(int)sizeof json && sink(ctx,"",json);
}
