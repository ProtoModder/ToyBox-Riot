#pragma once
#include "slice.h"
// Reading and hashing share the card's transfer reservation with upload,
// download and delete. Only the hash scratch file is written. No UART.
static uint8_t block[4096];
bool card_scan(const char *id,JobView *v){
    clear_check();
    static FIL file;
    Record rec;
    CardStatus cs=card_status();
    if(cs.state!=SD_READY || !id[0])return false;
    unsigned i=0;
    while(i<cs.count && memcmp(jobs[i].item.name,id,16))i++;
    if(i==cs.count || !read_record(jobs[i].seq,&rec) || memcmp(&rec,jobs+i,sizeof(rec)))return false;
    char path[36],idx[36];paths(rec.seq,path,idx);
    snprintf(v->name,sizeof(v->name),"%.71s",rec.item.name+17);
    v->total=rec.item.size;
    if(f_open(&file,path,FA_READ)!=FR_OK)return false;
    SliceLine line={0};
    bool legacy=card_is_plan(id);
    if(!legacy && !check_begin(&rec)){f_close(&file);return false;}
    PlaStats stats={0};
    char command[84];
    mbedtls_sha256_context h;mbedtls_sha256_init(&h);
    bool ok=f_size(&file)==v->total && !mbedtls_sha256_starts(&h,0);
    uint8_t digest[32];
    while(ok && v->done<v->total){
        if(!job_scan_wait(v)){ok=false;break;}
        UINT n=0;
        ok=f_read(&file,block,sizeof(block),&n)==FR_OK && n &&
            n==(v->total-v->done>CHUNK?CHUNK:v->total-v->done) &&
            !mbedtls_sha256_update(&h,block,n);
        if(!ok)break;
        if(legacy)slice_feed(&line,v,block,n);
        if(!legacy && !stats.error){
            if(!check_chunk(block,n,v->done+n==v->total)){ok=false;break;}
            size_t off=0;
            while(off<n && !stats.error){
                size_t used=alpha_pla(&parser,block+off,n-off,&stats,command);
                if(!used && !command[0]){if(!stats.error)stats.error=2;break;}
                off+=used;
            }
        }
        v->done+=n;
        // Yield after every two blocks so the display and control task stay responsive.
        if(!(v->done%8192))vTaskDelay(1);
    }
    slice_feed(&line,v,(const unsigned char*)"\n",1);
    ok=ok && v->done==v->total && job_scan_wait(v) && !mbedtls_sha256_finish(&h,digest) &&
       !memcmp(digest,rec.sha,sizeof(digest));
    mbedtls_sha256_free(&h);
    if(f_close(&file)!=FR_OK || !ok){clear_check();return false;}
    if(!legacy){
        if(!stats.error)alpha_pla(&parser,NULL,0,&stats,command);
        v->check_error=stats.error;v->plan_line=stats.line;
        if(stats.error){clear_check();v->reason=WHY_UNSUPPORTED;return false;}
        if(!check_commit(&rec,stats)){clear_check();return false;}
        refresh_space();
        v->layers=stats.layers;v->estimate=stats.seconds;
        v->markers=stats.markers;
    }
    return true;
}

// The archived cube retains its independent fixture path. Its record name,
// size and upload hash must match. Each 4 KiB block is authenticated again
// before even its first byte can enter the command reader.
#include "plan.h"
static FIL active_file;
static unsigned at,have,index_block;
static bool opened;
static uint32_t plan_id(const char *id){
    uint32_t seq=0;
    portENTER_CRITICAL(&lock);
    if(status.state==SD_READY)for(unsigned i=0;i<status.count;i++){
        const Record *r=jobs+i;
        if(r->item.size==PLAN_BYTES&&!memcmp(r->item.name,id,16)&&
           !strcmp(r->item.name+17,"Sample_Cube_PLA.gcode")&&!memcmp(r->sha,plan_digest,32)){
            seq=r->seq;break;
        }
    }
    portEXIT_CRITICAL(&lock);
    return seq;
}
bool card_is_plan(const char *id){return plan_id(id)!=0;}
static int fill_block(void){
    unsigned size=dynamic?checked.file.item.size:PLAN_BYTES;
    if(index_block>=(size+CHUNK-1)/CHUNK)return 0;
    unsigned n=size-index_block*CHUNK;
    if(n>4096)n=4096;
    uint8_t hash[32];UINT got=0;
    if(f_read(&active_file,block,n,&got)!=FR_OK||got!=n||
       mbedtls_sha256(block,n,hash,0)||
       (dynamic?!check_leaf(index_block,hash):memcmp(hash,block_digest[index_block],32)!=0))return -1;
    index_block++;at=0;have=n;return 1;
}
bool plan_close(void){
    if(!opened)return true;
    opened=false;at=have=index_block=0;
    bool closed=table_close();
    dynamic=false;
    return f_close(&active_file)==FR_OK && closed;
}
bool plan_open(const char *id){
    uint32_t seq=plan_id(id);Record r;
    if(opened)return false;
    dynamic=!seq;
    if(dynamic){
        if(!open_table(id,&r))return false;
    }else if(!read_record(seq,&r) || memcmp(r.item.name,id,16) ||
       memcmp(r.sha,plan_digest,32) || r.item.size!=PLAN_BYTES)return false;
    char path[36],idx[36];paths(r.seq,path,idx);
    if(f_open(&active_file,path,FA_READ)!=FR_OK){table_close();return false;}
    opened=true;at=have=index_block=0;
    if(f_size(&active_file)!=r.item.size || fill_block()!=1){plan_close();return false;}
    return true;
}
bool plan_planar(void){return dynamic && alpha_planar(&parser);}
uint32_t plan_filament(void){return replay.filament;}
void plan_position(uint32_t *line,uint32_t *bytes,uint32_t *layer){
    *line=replay.line;*bytes=replay.bytes;*layer=replay.layers;
}
int plan_line(char *line,unsigned cap){
    unsigned n=0;
    if(!opened || cap<84)return -1;
    while(dynamic){
        if(at==have){
            int r=fill_block();
            if(r<0)return -1;
            if(!r){
                alpha_pla(&parser,NULL,0,&replay,line);
                return memcmp(&replay,&checked.stats,sizeof(replay))?-1:0;
            }
        }
        size_t used=alpha_pla(&parser,block+at,have-at,&replay,line);
        if((!used && !line[0]) || replay.error)return -1;
        at+=used;
        if(line[0])return 1;
        // Bound time before the UART owner can poll cancellation and heat
        // even across megabytes of comments and thumbnail data.
        line[0]=';';line[1]=0;return 1;
    }
    for(;;){
        if(at==have){
            int r=fill_block();
            if(r!=1)return n?-1:r;
        }
        int c=block[at++];
        if(c=='\n'){line[n]=0;return n?1:-1;}
        if(c<32 || c>126 || n+1>=cap)return -1;
        line[n++]=(char)c;
    }
}
