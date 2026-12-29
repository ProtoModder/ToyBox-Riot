// Native integration test. Files are local copies. No network or serial APIs.
// Compile the real SD scan, Rust parser, integrity reader, job state machine,
// UART command sender and presentation worker with fake I/O.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include "native_job.h"
#include "monitor.h"

typedef int portMUX_TYPE;
typedef void *TaskHandle_t;
typedef void httpd_req_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)0)
#define portEXIT_CRITICAL(x) ((void)0)
#define pdMS_TO_TICKS(n) (n)
#define vTaskDelay(n) ((void)0)
#define xTaskNotifyGive(a) ((void)0)
#define ulTaskNotifyTake(a,b) ((void)0)
#define pdPASS 1
#define xTaskCreate(...) 1
static int64_t us=5000000;
static int64_t esp_timer_get_time(void){return us;}
static bool lease;
bool take_store(void){if(lease)return false;lease=true;return true;}
void release_store(void){assert(lease);lease=false;}
bool macro_matches(uint32_t revision,uint32_t crc){return false;}
#include "../src/job.c"

int card_receive(void *t,uint8_t *p,size_t n){abort();}
int card_append(void *t,const uint8_t *p,size_t n){abort();}
#define STORE "."
enum {FR_OK, FA_READ, FA_WRITE, FA_CREATE_ALWAYS=4, FA_OPEN_ALWAYS=8, FR_NO_FILE=9};
typedef struct {FILE *f;unsigned size;} FIL;
static int f_open(FIL *f,const char *s,int flags){
    f->f=fopen(s,flags==FA_READ?"rb":flags&FA_OPEN_ALWAYS?"r+b":"wb");
    if(!f->f && (flags&FA_OPEN_ALWAYS))f->f=fopen(s,"w+b");
    if(!f->f)return FR_NO_FILE;
    fseek(f->f,0,SEEK_END);f->size=ftell(f->f);rewind(f->f);return 0;
}
static unsigned f_size(FIL *f){return f->size;}
static int f_read(FIL *f,void *b,unsigned n,UINT *got){
    *got=(UINT)fread(b,1,n,f->f);return ferror(f->f);
}
static int f_write(FIL *f,const void *b,unsigned n,UINT *got){
    *got=(UINT)fwrite(b,1,n,f->f);return ferror(f->f);
}
static int f_lseek(FIL *f,unsigned where){return fseek(f->f,where,SEEK_SET);}
static int f_sync(FIL *f){return fflush(f->f);}
static int f_close(FIL *f){return fclose(f->f);}
typedef BCRYPT_HASH_HANDLE mbedtls_sha256_context;
static BCRYPT_ALG_HANDLE algo;
static void mbedtls_sha256_init(mbedtls_sha256_context *h){*h=NULL;}
static int mbedtls_sha256_starts(mbedtls_sha256_context *h,int mode){return BCryptCreateHash(algo,h,NULL,0,NULL,0,0);}
static int mbedtls_sha256_update(mbedtls_sha256_context *h,const uint8_t *p,size_t n){return BCryptHashData(*h,(PUCHAR)p,(ULONG)n,0);}
static int mbedtls_sha256_finish(mbedtls_sha256_context *h,uint8_t *hash){return BCryptFinishHash(*h,hash,32,0);}
static void mbedtls_sha256_free(mbedtls_sha256_context *h){BCryptDestroyHash(*h);}
static int mbedtls_sha256(const uint8_t *p,unsigned n,uint8_t *out,int mode){
    return BCryptHash(algo,NULL,0,(PUCHAR)p,n,out,32);
}
typedef struct {uint32_t magic,seq;Entry item;uint8_t sha[32];uint32_t crc;} Record;
static Record jobs[1];
static CardStatus status={.state=SD_READY,.count=1};
static void refresh_space(void){}
CardStatus card_status(void){return status;}
static bool read_record(uint32_t seq,Record *r){*r=jobs[0];return seq==r->seq;}
static void paths(uint32_t seq,char *path,char *idx){strcpy(path,"print.gcode");}
#include "../src/checked_sd.h"
#include "../src/sd_plan.h"
bool card_filename(const char *id,char out[192]){
    if(memcmp(id,jobs[0].item.name,16))return false;
    memcpy(out,jobs[0].item.name,192);return true;
}
static uint32_t esp_rom_crc32_le(uint32_t c,const uint8_t *src,size_t len){
    c=~c;
    for(size_t i=0;i<len;i++){
        c^=src[i];
        for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);
    }
    return ~c;
}
#include "../src/print_log.h"
static bool save_log(void *ctx,const char *prefix,const char *data){
    return fputs(prefix,(FILE*)ctx)>=0 && fputs(data,(FILE*)ctx)>=0;
}

static int port,event_fault;
static uint32_t samples;
static const char *rx="";
static char limits[128],pos[160];
static int target,hotend=2400,moves,full_home,xy,off,checked_z,drained,tuned;
static bool relative,paused,resumed,requested,stop,fail_limits,shift,miss_finish,timeout_pause;
static unsigned pause_layer;
static bool reset_tune,restored,zeroed_e;
static double x,y,z,e,high;
static void wait_ms(int n){us+=n*1000;}
static void publish(PrintView v){assert(v.temp>=500 && v.temp<22000);}
static void save_home(HomeTrace *t){assert((current.source==SOURCE_LOCAL || current.source==SOURCE_MACRO) && t->acknowledged);}
static bool idle(void){return !*rx;}
static bool clean(void){return true;}
static void uart_wait_tx_done(int p,int timeout){}
#define OK "ok P15 B31\r\n"
#define OPEN "Reporting endstop status\r\nx_max: open\r\ny_max: open\r\nz_min: open\r\n" OK
#define HOME "Reporting endstop status\r\nx_max: TRIGGERED\r\ny_max: TRIGGERED\r\nz_min: open\r\n" OK
static void report(void){
    snprintf(pos,sizeof pos,"X:%.2f Y:%.2f Z:%.2f E:%.2f Count X:%d Y:%d Z:%d\r\n" OK,
        x,y,z,e,(int)round(x*7529/80),(int)round(y*7529/80),(int)round(z*400));
    rx=pos;
}
static void axis(const char *line,char a,double *value){
    const char *p=strchr(line,a);
    if(p)*value=(relative?*value:0)+strtod(p+1,NULL);
}
static unsigned pwm,fan_high;
static int uart_write_bytes(int p,const char *buf,unsigned len){
    char line[96];assert(lease && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;us+=33000;
    if(current.source==SOURCE_LOCAL || current.source==SOURCE_MACRO){
        if(!strcmp(line,"M211\n"))rx=fail_limits?"Soft endstops: OFF\r\n" OK:limits;
        else if(!strcmp(line,"M114\n")){
            if(miss_finish && off)z+=1;
            if(shift && resumed){z+=1;shift=false;}
            report();
        }
        else if(!strncmp(line,"M106 S",6)){
            char *end=NULL;
            pwm=(unsigned)strtoul(line+6,&end,10);
            assert(current.dynamic && pwm<=255 && !strcmp(end,"\n"));
            if(pwm>fan_high)fan_high=pwm;
        }
        else if(!strcmp(line,"G28\n")){assert(!target && !full_home);x=y=80;z=0;full_home++;report();
            if(e==50.52){
                assert(!strcmp(pos,"X:80.00 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7529 Z:0\r\n" OK));
                rx="echo:busy: processing\r\nX:80.00 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7529 Z:0\r\n" OK;
            }}
        else if(!strcmp(line,"M104 S210\n")){if(tuned){assert(reset_tune && target==20700 && current.layer==pause_layer+1);restored=true;}
            else assert(full_home && z==5);
            target=hotend=21000;}
        else if(!strcmp(line,"M104 S207\n")){assert(target==21000);target=hotend=20700;tuned++;}
        else if(!strcmp(line,"M104 S0\n")){target=0;off++;}
        else if(!strcmp(line,"G92 E0\n")){e=0;zeroed_e=true;report();}
        else if(!strcmp(line,"G91\n")){assert(!current.dynamic);relative=true;}
        else if(!strcmp(line,"G90\n"))relative=false;
        else if(!strncmp(line,"G1 ",3)){
            assert(full_home==1 && strstr(line," F"));
            if(strchr(line,'E'))assert(zeroed_e && target && hotend>=20500 && hotend<22000);
            axis(line,'X',&x);axis(line,'Y',&y);axis(line,'Z',&z);axis(line,'E',&e);
            if(z>high)high=z;
            assert(x>=0 && x<=80 && y>=0 && y<=80 && z>0 && z<=86);
            if(current.tuning && pause_layer && !requested && !relative){
                Tune t={75,207,(uint16_t)pause_layer,reset_tune?RULE_RESET_TUNE:RULE_PAUSE};
                assert(job_tune(current.seq,current.revision,t));
                assert(!job_tune(current.seq,current.revision,(Tune){75,207,(uint16_t)current.layers,RULE_PAUSE}));
                requested=true;
            }
        }else assert(!strcmp(line,"M400\n") || !strcmp(line,"G21\n") || !strcmp(line,"M82\n"));
    }else{
        assert(current.source==SOURCE_PRESENT && !target && hotend>=500 && hotend<HOTEND_TRIP_CENTI_C);
        if(!strcmp(line,"M211\n"))rx=limits;
        else if(!strcmp(line,"M114\n")){assert(drained);report();checked_z=(int)z;}
        else if(!strcmp(line,"M119\n")){assert(checked_z==z);rx=xy?HOME:OPEN;}
        else if(!strcmp(line,"G21\n") || !strcmp(line,"G90\n"))assert(checked_z==z);
        else if(!strcmp(line,"M400\n"))drained=1;
        else if(!strncmp(line,"G1 Z",4)){
            double was=z;axis(line,'Z',&z);
            assert(!xy && drained && checked_z==was && z>was && z-was<=5 && z<=90);
            moves++;drained=0;
        }else if(!strcmp(line,"G28 X Y\n")){
            assert(!xy && drained && z==90 && checked_z==90);
            xy++;x=y=80;drained=0;report();
        }else assert(0);
    }
    return len;
}
static int uart_read_bytes(int p,uint8_t *c,int n,int ms){
    if(*rx){*c=(uint8_t)*rx++;return 1;}
    us+=ms*1000;return 0;
}
static int query(unsigned code,int32_t *h){
    if(code==27 || code==115)return 1;
    assert(code==105);h[0]=hotend;h[1]=target;h[2]=target?31:0;us+=40000;
    if(current.phase==JOB_PAUSED){
        if(timeout_pause){paused=true;return 1;}
        assert(!paused && current.layer==pause_layer+1);paused=true;
        assert(job_control(current.seq,current.revision,stop?JOB_CANCEL:JOB_RESUME));
        resumed=!stop;
    }
    return 1;
}
static int query_until(unsigned code,int32_t *h,int64_t end){return query(code,h);}
#include "../src/stream.h"
#include "../src/tools_run.h"
static void flip(const char *file,int offset){
    FILE *f=fopen(file,"r+b");assert(f);
    fseek(f,offset,SEEK_SET);int c=fgetc(f);assert(c>=0);
    fseek(f,offset,SEEK_SET);fputc(c^1,f);fclose(f);
}
int main(int argc,char **argv){
    _set_error_mode(_OUT_TO_STDERR);
    assert(argc==4);
    const char *mode=argv[1],*id="0123456789abcdef";
    FILE *f=fopen("M211.reply","rb");assert(f);
    assert(fread(limits,1,sizeof limits,f)==87);fclose(f);
    assert(!BCryptOpenAlgorithmProvider(&algo,BCRYPT_SHA256_ALGORITHM,NULL,0));
    f=fopen("print.gcode","rb");assert(f);
    fseek(f,0,SEEK_END);unsigned size=ftell(f);rewind(f);
    uint8_t *data=malloc(size);assert(fread(data,1,size,f)==size);fclose(f);
    Record *r=&jobs[0];r->seq=1;r->item.size=size;
    snprintf(r->item.name,sizeof r->item.name,"%s_%s",id,argv[3]);
    assert(!mbedtls_sha256(data,size,r->sha,0));free(data);
    bool legacy=card_is_plan(id);
    assert(legacy || !job_prepared(id));
    assert(!job_control(0,0,JOB_START));
    if(!legacy){
        assert(take_store());
        JobView v=current=(JobView){.seq=1,.phase=JOB_RUNNING,.source=SOURCE_SCAN};
        if(!strcmp(mode,"scan-bad"))r->sha[0]^=1;
        bool ok=card_scan(id,&v);
        release_store();current=(JobView){.seq=2};
        if(!strcmp(mode,"scan-bad")||!strcmp(mode,"reject")){
            assert(!ok && !job_prepared(id) && !full_home && !target);
            printf("PASS blocked %s line %u reason %u\n",mode,v.plan_line,v.check_error);return 0;
        }
        assert(ok && job_prepared(id) && v.layers==atoi(argv[2]) && !full_home && !target);
        assert(!job_prepared("0123456789abcdee"));
        if(!strcmp(mode,"first"))flip("print.gcode",50);
        if(!strcmp(mode,"changed"))flip("print.gcode",size/2);
        if(!strcmp(mode,"table"))flip(CHECK_PATH,0);
        if(!strcmp(mode,"late-table"))flip(CHECK_PATH,4096);
        if(!strcmp(mode,"record"))r->sha[0]^=1;
        if(!strcmp(mode,"reset")){
            clear_check();assert(!job_prepared(id));puts("PASS reboot");return 0;
        }
    }
    fail_limits=!strcmp(mode,"limits");
    stop=!strcmp(mode,"cancel");
    shift=!strcmp(mode,"drift");miss_finish=!strcmp(mode,"finish");timeout_pause=!strcmp(mode,"timeout");
    reset_tune=!strcmp(mode,"restore");
    if(reset_tune || stop || shift || timeout_pause || !strcmp(mode,"tune"))pause_layer=atoi(argv[2])-1;
    JobView j;char key[17];
    if(!legacy && !strcmp(mode,"normal")){
        current.source=SOURCE_SCAN;current.phase=JOB_DONE;current.layers=atoi(argv[2]);
        memcpy(current.file_id,id,17);
        assert(!job_command(JOB_START,current.seq-1,id));
        assert(!job_control(current.seq,current.revision,JOB_START));
        current.file_id[1]='e';assert(!job_command(JOB_START,current.seq,id));
        memcpy(current.file_id,id,17);
        current.phase=JOB_ERROR;assert(!job_command(JOB_START,current.seq,id));
        current.phase=JOB_DONE;
    }
    assert(job_command(JOB_START,current.seq,id) && job_request(&j,key));
    assert(!strcmp(j.name,argv[3]));
    bool warm=!strcmp(mode,"warm");
    if(warm)hotend=21000;
    // A cancel can leave the logical E coordinate above the original cube's range.
    if(!legacy)e=50.52;
    assert(home_report("X:80.00 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7529 Z:0\r\n"));
    assert(home_report("X:80.00 Y:80.00 Z:0.00 E:-1.00 Count X:7529 Y:7529 Z:0\r\n"));
    assert(home_report("X:80.00 Y:80.00 Z:0.00 E:1000.00 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.01 E:50.52 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:79.99 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7528 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.00 E:50.5 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.00 E:050.52 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.00 E:4294967296.00 Count X:7529 Y:7529 Z:0\r\n"));
    assert(!home_report("X:80.00 Y:80.00 Z:0.00 E:50.52 Count X:7529 Y:7529 Z:0\r\nok\r\n"));
    run_local(j,key);
    assert(!pwm);printf("fan peak %u final %u\n",fan_high,pwm);
    fprintf(stderr,"%s: phase=%u reason=%u line=%u commands=%u/%u markers=%u/%u layers=%u/%u shutdown=%d\n",
        mode,current.phase,current.reason,current.plan_line,current.done,current.total,
        current.markers,current.expected_markers,current.layer,current.layers,off);
    assert(!lease && !target);
    f=fopen("results.json","wb");assert(f && card_prints(save_log,f));fclose(f);
    assert(!log_fault);
    if(fail_limits || !strcmp(mode,"first") || !strcmp(mode,"record") || !strcmp(mode,"table")){
        assert(current.phase==JOB_ERROR && !full_home && !off && !current.can_present);
        puts("PASS held before home and heat");return 0;
    }
    if(!strcmp(mode,"changed") || !strcmp(mode,"late-table")){
        assert(current.phase==JOB_ERROR && current.reason==WHY_FILE && off==1 && !current.can_present);
        assert(!job_prepared(id));puts("PASS SD tampering stopped with heater off");return 0;
    }
    if(miss_finish || !strcmp(mode,"drift") || timeout_pause){
        assert(current.phase==JOB_ERROR && !current.can_present && off==1 && !relative);
        assert(current.reason==(timeout_pause?WHY_TIMEOUT:WHY_POSITION));
        puts("PASS pause or finish fault prevents continuation with heat off");return 0;
    }
    if(reset_tune)assert(requested && tuned==1 && restored && !paused && current.applied.speed==100 && current.applied.nozzle==210);
    else if(pause_layer)assert(requested && paused && resumed==!stop && tuned==1);
    if(stop){
        assert(current.phase==JOB_CANCELLED && !current.can_present && off==1);
        puts("PASS cancel with heater off");return 0;
    }
    assert(current.phase==JOB_DONE && current.can_present && current.layer==atoi(argv[2]));
    if(!legacy)assert(current.filament>0 && current.filament==checked.stats.filament);
    assert(current.done==current.total && current.bytes==size && !current.reason && !relative);
    assert(full_home==1 && off==1 && z>=high && z<=86 && e==0);
    double finish=z;
    assert(job_command(JOB_CLEAR,current.seq,NULL));
    for(int i=0;i<285;i++){us+=1000000;hotend=warm?9000:2400;job_check_present(true);}
    assert(job_snapshot().present_left==15);
    uint32_t receipt=0;
    assert(job_bridge(current.seq,current.revision,(BridgeCommand){.code=12},NULL,hotend,&receipt));
    assert(job_request(&j,key));
    run_tool(j);
    assert(current.phase==JOB_DONE && !lease && xy==1 && z==90 && full_home==1 && moves>0);
    for(int i=0;i<300;i++){us+=1000000;job_check_present(true);}
    assert(job_motor_claim());job_motor_result(true,true);
    assert(job_snapshot().motor_state==MOTOR_OFF && !job_snapshot().can_present);
    printf("PASS %s %s complete, lift %.1f, %d presentation steps, XY home, idle release\n",argv[3],mode,finish,moves);
    if(warm){
        assert(job_command(JOB_CLEAR,current.seq,NULL));
        assert(!job_bridge(current.seq,current.revision,(BridgeCommand){.code=MC_HOME},NULL,22000,&receipt));
        assert(!heater_off((int32_t[]){21000,0,1}) && !heater_off((int32_t[]){9000,21000,0}));
        assert(!heater_off((int32_t[]){22000,0,0}) && !heater_off((int32_t[]){499,0,0}));
        full_home=0;
        assert(job_bridge(current.seq,current.revision,(BridgeCommand){.code=MC_HOME},NULL,hotend,&receipt));
        assert(job_request(&j,key));
        run_tool(j);
        assert(current.phase==JOB_DONE && !lease && full_home==1 && z==5 && !target && off==1);
        puts("PASS restart at 210 C, Present and bridge Home at 90 C, heater and trip guards");
    }
    clear_check();return 0;
}
