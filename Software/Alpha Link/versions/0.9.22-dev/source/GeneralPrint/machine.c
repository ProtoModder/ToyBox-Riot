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
static unsigned jog_signals;
void monitor_wake_jog(void){jog_signals++;}
#include "../src/store_gate.h"
#define lease ((store_owners & STORE_JOB)!=0)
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
#include "../src/plate_store.h"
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
static void save_home(HomeTrace *t){assert((current.source==SOURCE_LOCAL || current.source==SOURCE_MACRO || current.source==SOURCE_JOG) && t->acknowledged);}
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
static bool paper_path;
static int z_case,z_sent,z_acks,z_moves;
static FILE *z_trace;
static const int z_edits[]={-1,-5,-10,10,5,1,5};
static unsigned paper_hits;
static unsigned offFault,offWrites,offSamples;
enum { LOW_OK, LOW_LIMITS, LOW_MODE_ACK, LOW_STEP_ACK, LOW_CLAMP, LOW_DRIFT, LOW_STOP, LOW_BAD_POSE, LOW_RESTORE_ACK };
static bool slip_after_xy;
static int lowerFault,lowerRestore,lowerDrain,lowerSteps,lowerMode;
static int uart_write_bytes(int p,const char *buf,unsigned len){
    assert(current.source!=SOURCE_JOG || !cached_profile_op(current.jog.op));
    char line[96];assert(lease && idle() && len<sizeof line);
    memcpy(line,buf,len);line[len]=0;rx=OK;us+=33000;
    if(current.off_only){
        offWrites++;
        if(offWrites==2){
            assert(offFault && !strcmp(line,"\nM104 S0\n"));rx="";return len;
        }
        assert(offWrites==1 && !strcmp(line,"M104 S0\n"));
        if(offFault==1){rx="";return 0;}
        if(offFault!=2)target=0;
        return len;
    }
    if(current.source==SOURCE_JOG){
        assert(!target || !strcmp(line,"M400\n"));
        if(!strcmp(line,"M211\n"))rx=lowerFault==LOW_LIMITS?"Soft endstops: OFF\r\n" OK:limits;
        else if(!strcmp(line,"M114\n")){
            assert(lowerSteps==lowerDrain);
            report();
            if(lowerFault==LOW_BAD_POSE)rx="X:0.00 Y:0.00\r\n" OK;
        }
        else if(!strcmp(line,"G91\n")){
            assert(current.jog.op==J_LOWER && !relative);
            relative=true;lowerMode++;
            if(lowerFault==LOW_MODE_ACK)rx="";
            if(lowerFault==LOW_STOP)current.phase=JOB_STOPPING;
        }
        else if(!strcmp(line,"G90\n")){
            if(relative)lowerRestore++;
            relative=false;
            if(lowerFault==LOW_RESTORE_ACK)rx="";
        }
        else if(!strcmp(line,"M400\n") && lowerSteps>lowerDrain){assert(!relative);lowerDrain++;}
        else if(!strcmp(line,"M119\n"))rx=HOME;
        else if(!strcmp(line,"G28\n")){x=y=80;z=0;full_home++;report();}
        else if(!strncmp(line,"G1 ",3)){
            if(current.jog.op==J_LOWER){
                assert(relative && !strcmp(line,"G1 Z1 F60\n"));
                lowerSteps++;
                if(lowerFault==LOW_STEP_ACK)rx="";
                if(lowerFault==LOW_CLAMP)return len;
                if(lowerFault==LOW_DRIFT)x+=1;
            }
            if(strchr(line,'X')||strchr(line,'Y'))assert(z>=5);
            assert(!strchr(line,'E') && strstr(line," F"));
            axis(line,'X',&x);axis(line,'Y',&y);axis(line,'Z',&z);moves++;
            if(slip_after_xy && strchr(line,'X')){x+=1;slip_after_xy=false;}
            assert(x>=0 && x<=80 && y>=0 && y<=80 && z>=0 && z<=98);
        }else assert(!strcmp(line,"M400\n") || !strcmp(line,"G21\n") || !strcmp(line,"M82\n") || !strcmp(line,"G90\n"));
    }else if(current.source==SOURCE_LOCAL || current.source==SOURCE_MACRO){
        if(!strcmp(line,"M211\n"))rx=fail_limits?"Soft endstops: OFF\r\n" OK:limits;
        else if(current.source==SOURCE_MACRO && !strcmp(line,"M119\n"))rx=HOME;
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
            else assert(full_home && fabs(z-(5+(plates.active?(plates.saved[0].z[2]+plates.trim[0]-10)/100.:0)))<0.00001);
            target=hotend=21000;}
        else if(!strcmp(line,"M104 S207\n")){assert(target==21000);target=hotend=20700;tuned++;}
        else if(!strcmp(line,"M104 S0\n")){target=0;off++;}
        else if(!strcmp(line,"G92 E0\n")){e=0;zeroed_e=true;report();}
        else if(!strcmp(line,"G91\n")){assert(!current.dynamic);relative=true;}
        else if(!strcmp(line,"G90\n"))relative=false;
        else if(!strncmp(line,"G1 ",3)){
            assert(full_home==1 && strstr(line," F"));
            if(strchr(line,'E'))assert(zeroed_e && target && hotend>=20500 && hotend<22000);
            double before_z=z;
            axis(line,'X',&x);axis(line,'Y',&y);axis(line,'Z',&z);axis(line,'E',&e);
            if(z_trace){
                bool trim=current.z_want!=current.z_applied && !strncmp(line,"G1 Z",4) && strstr(line," F60\n");
                if(trim){
                    assert(target && current.tuning && current.phase==JOB_RUNNING);
                    assert(z_acks<z_sent && fabs((z-before_z)*100-z_edits[z_acks])<0.0001);
                    z_acks++;
                }else{
                    fprintf(z_trace,"%d %.5f %.5f %.5f %.5f %s",current.z_applied,x,y,z,e,strstr(line," F")+2);
                    z_moves++;
                    if(z_case==2 && z_sent<7 && z_moves>30+z_sent*45 && live_z_ready(&current)){
                        uint32_t rev=current.revision;
                        assert(!job_z(current.seq-1,rev,-1) && !job_z(current.seq,rev,11));
                        assert(job_z(current.seq,rev,z_edits[z_sent++]));
                        assert(!job_z(current.seq,rev,1) && !job_z(current.seq,rev+1,1));
                    }
                }
            }
            if(paper_path && z<0.5){
                for(unsigned i=0;i<9;i++){
                    if(fabs(x*100-plate_x(i))>0.001 || fabs(y*100-plate_y(i))>0.001)continue;
                    int reading=plates.saved[0].z[i];
                    assert(fabs(z*100-reading-10)<0.001);
                    printf("Grid %u  XY %.2f %.2f  measured %.2f  correction %+.2f  UART Z %.2f\n",
                        i+1,x,y,reading/100.,(reading-10)/100.,z);
                    paper_hits|=1u<<i;
                }
            }
            if(z>high)high=z;
            assert(x>=0 && x<=80 && y>=0 && y<=80 && z>0 && z<=90);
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
    if(current.off_only){
        assert(code==105);offSamples++;
        if(offFault==3)return 0;
        if(offFault==4)us+=1000000;
        if(offFault==5 || (offFault==6 && offSamples==1)){
            us+=40000;h[0]=hotend;h[1]=0;h[2]=9;return 1;
        }
    }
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
#define ALPHA_NATIVE_JOURNAL 1
#include "../src/stream.h"
#include "../src/tools_run.h"
static void flip(const char *file,int offset){
    FILE *f=fopen(file,"r+b");assert(f);
    fseek(f,offset,SEEK_SET);int c=fgetc(f);assert(c>=0);
    fseek(f,offset,SEEK_SET);fputc(c^1,f);fclose(f);
}
static void one_jog(unsigned op,unsigned n){
    JobView j;char id[17];
    uint32_t seq=current.seq;
    unsigned count=jog_signals;
    assert(job_jog(seq,0,op,n,NULL));
    assert(!job_jog(seq,0,op,n,NULL));
    assert(jog_signals==count+1);
    assert(job_request(&j,id));
    run_tool(j);
    assert(!lease && !job_jog(seq,0,op,n,NULL) && current.phase==JOB_IDLE);
    if(current.jog.error)printf("error %u on %u %u\\n",current.jog.error,op,n);
    assert(!current.jog.error);
}
static void blocked_approach(unsigned n){
    unsigned was=moves;JobView j;char id[17];
    assert(job_jog(current.seq,0,J_APPROACH,n,NULL) && job_request(&j,id));
    run_tool(j);
    assert(current.jog.error==WHY_INVALID && moves==was && !current.referenced);
}
static void manual_first_contact(void){
    assert(current.jog.z==500);
    for(int k=0;k<4;k++)one_jog(J_UP,100);
    for(int k=0;k<5;k++)one_jog(J_UP,10);
}
static void check_lower(int fault,int steps,int error){
    int was=lowerSteps,home=full_home;
    JobView j;char id[17];
    uint32_t seq=current.seq;
    lowerFault=fault;
    assert(job_jog(seq,0,J_LOWER,100,NULL));
    assert(!job_jog(seq,0,J_LOWER,100,NULL));
    assert(job_request(&j,id) && !j.reason);
    run_tool(j);
    assert(current.phase==JOB_IDLE && !lease && lowerSteps==was+steps && home==full_home);
    assert(!current.referenced && !current.can_present && !current.guide && !present_until);
    assert(!job_snapshot().present_left && !current.jog.z && !relative);
    assert(lowerMode==lowerRestore && lowerSteps==lowerDrain);
    assert(current.jog.error==error);
    assert(!job_jog(seq,0,J_LOWER,100,NULL));
    assert(!job_jog(current.seq,0,J_POINT,4,NULL));
    lowerFault=LOW_OK;
}
static void test_lower(void){
    assert(!job_jog(0,0,J_DOWN,100,NULL) && !job_jog(0,0,J_UP,100,NULL));
    assert(!job_jog(0,0,J_LOWER,10,NULL) && !job_jog(0,0,J_LOWER,500,NULL));
    assert(!job_jog(0,1,J_LOWER,100,NULL) && !job_jog(0,0,J_GUIDE,0,NULL));
    assert(!job_jog(0,0,J_LEFT,100,NULL));
    motor_state=MOTOR_RELEASING;assert(!job_jog(0,0,J_LOWER,100,NULL));motor_state=MOTOR_NONE;
    current.phase=JOB_RUNNING;assert(!job_jog(0,0,J_LOWER,100,NULL));current.phase=JOB_IDLE;
    plates.active=1;plates.trim[0]=-4;plates.draft.mask=16;plates.draft.z[4]=28;
    PlateBank old=plates;
    status.state=0;
    check_lower(LOW_OK,1,0);
    assert(z==1 && !x && !y && motor_state==MOTOR_COUNTING);
    status.state=SD_READY;
    // A dismissed completed print may be eligible for Present without a Jog pose.
    current.jog=(Jog){0};current.referenced=current.can_present=true;
    present_until=us+10000000;
    JobView v=job_snapshot();
    assert(v.present_left && jog_unhomed(v.jog,v.present_left));
    x=20;y=41;e=-4.5;z=17.25;
    check_lower(LOW_OK,1,0);
    assert(!current.can_present);
    assert(x==20 && y==41 && e==-4.5 && z==18.25);
    z=97;check_lower(LOW_OK,1,0);assert(z==98);
    check_lower(LOW_OK,0,WHY_INVALID);
    z=97.01;check_lower(LOW_OK,0,WHY_INVALID);
    z=5;check_lower(LOW_LIMITS,0,WHY_LIMITS);
    check_lower(LOW_BAD_POSE,0,WHY_POSITION);
    check_lower(LOW_MODE_ACK,0,WHY_RESPONSE);
    check_lower(LOW_STEP_ACK,1,WHY_RESPONSE);
    check_lower(LOW_RESTORE_ACK,1,WHY_RESPONSE);
    check_lower(LOW_CLAMP,1,WHY_POSITION);
    check_lower(LOW_DRIFT,1,WHY_POSITION);
    check_lower(LOW_STOP,0,WHY_POSITION);
    assert(!memcmp(&old,&plates,sizeof old));
    // An active heater target must fail before any new mode or move.
    int was=lowerMode;JobView j;char id[17];
    BridgeCommand cmd={.code=13,.slot=J_LOWER,.step=100};
    assert(job_bridge(current.seq,0,cmd,NULL,hotend,NULL) && job_request(&j,id));
    target=20000;run_tool(j);target=0;
    assert(current.jog.error==WHY_COLD && was==lowerMode && !lease);
    one_jog(J_HOME,0);
    job_check_present(true);
    assert(current.referenced && !job_jog(current.seq,0,J_LOWER,100,NULL));
    one_jog(J_DOWN,500);assert(z==10 && full_home==1);
    us=present_until+1;job_check_present(true);
    check_lower(LOW_OK,1,0);assert(z==11 && full_home==1);
    puts("PASS unhomed bed down: exact single relative Z+1, busy, expiry, limits, heater interlock, lost acks, cancellation, clamp, drift, unchanged mesh, verified Home");
}
static void test_cached_profiles(void){
    assert(!store_busy());
    plates.saved[0]=(PlateMap){.mask=511,.z={130,160,150,130,140,150,120,120,130}};
    plates.saved[1]=plates.saved[0];plates.saved[1].z[4]=163;
    plates.trim[0]=-5;
    assert(take_transfer(false));
    assert(!job_jog(0,0,J_LOAD,0,NULL) && !job_jog(0,0,J_ENABLE,0,NULL));
    release_transfer();
    assert(take_transfer(true));
    assert(!job_jog(0,0,J_HOME,0,NULL) && !job_jog(0,0,J_LOWER,100,NULL));
    assert(!job_jog(0,0,J_SAVE,0,NULL) && !job_jog(0,0,J_CLOSER,1,NULL));
    assert(!job_jog(0,0,J_GUIDE,1,NULL) && !job_jog(0,0,J_CLEAR,0,NULL));
    one_jog(J_LOAD,0);
    assert(store_busy() && !plates.active && plates.draft.mask==511 && plates.draft.z[4]==140);
    checked.file.seq=11;
    one_jog(J_ENABLE,0);
    assert(store_busy() && plates.active==1 && !checked.file.seq && plates.trim[0]==-5);
    one_jog(J_LOAD,1);
    assert(plates.draft.z[4]==163 && plates.active==1);
    one_jog(J_ENABLE,1);assert(plates.active==2);
    one_jog(J_OFF,0);
    assert(!plates.active && store_busy() && !take_store() && !take_transfer(true));
    assert(job_jog(current.seq,0,J_ENABLE,0,NULL));
    assert(!take_cached_profile() && !take_store());
    release_transfer(); // Leave the profile owner intact when HTTP finishes first.
    assert(store_busy() && !take_store() && !take_transfer(false) && !take_transfer(true));
    JobView j;char id[17];assert(job_request(&j,id));run_tool(j);
    assert(plates.active==1 && !store_busy() && !moves && !target && !full_home);
    assert(take_store() && !take_cached_profile() && !take_transfer(true));release_store();
    current.phase=JOB_RUNNING;assert(!job_jog(current.seq,0,J_LOAD,1,NULL) && !store_busy());
    puts("PASS A/B Load, Enable and Off during SD download, both release orders, invalidate scan, no motion or tool UART, exclusive writes and active print guard");
}
static void test_jog(void){
    hotend=3200;
    for(int i=0;i<4;i++){
        assert(strstr(plate_paths[i],"P10") && strstr(trim_paths[i],"P10Z"));
    }
    assert(!job_jog(0,0,J_DOWN,100,NULL));
    assert(!job_jog(0,0,J_LEFT,10,NULL));
    assert(!job_jog(0,0,J_APPROACH,1,NULL) && !jog_signals);
    one_jog(J_HOME,0);
    assert(x==80 && y==80 && z==5);
    assert(!job_jog(current.seq,0,J_APPROACH,2,NULL));
    assert(!plate_near(&plates,-1));
    one_jog(J_POINT,4);assert(z==5);
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_UP,100);assert(z==4 && !job_jog(current.seq,0,J_MARK,4,NULL));
    assert(!job_bridge(current.seq,0,(BridgeCommand){.code=13,.slot=J_MARK,.step=4},NULL,hotend,NULL));
    assert(!plates.draft.mask && !plates.last.mask && !lease);
    puts("PASS direct and Bridge capture rejected at Z5 and after a coarse step to Z4");
    blocked_approach(1); // no measured point
    one_jog(J_HOME,0);one_jog(J_POINT,4);blocked_approach(0);
    one_jog(J_HOME,0);one_jog(J_POINT,4);manual_first_contact();
    assert(z==0.5);
    for(int i=0;i<3;i++)one_jog(J_UP,10);
    assert(!plates.draft.mask && plates.last.z[4]==20 && plates.last.mask==16);
    one_jog(J_POINT,0);assert(z==5 && x==10 && y==70);
    one_jog(J_POINT,4);assert(z==5 && plates.last.z[4]==20 && plates.draft.mask==0);
    manual_first_contact();
    for(int i=0;i<3;i++)one_jog(J_UP,10);
    one_jog(J_MARK,4);
    assert(plates.draft.z[4]==20 && !plates.last.mask);
    one_jog(J_POINT,1);manual_first_contact();
    for(int i=0;i<3;i++)one_jog(J_UP,10);
    one_jog(J_DOWN,1);one_jog(J_DOWN,1);one_jog(J_MARK,1);
    one_jog(J_POINT,4);assert(z==0.30 && plates.draft.z[4]==20 && plates.draft.z[1]==22);
    assert(plate_near(&plates,4)==30 && plate_near(&plates,1)==32);
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_DOWN,100);one_jog(J_APPROACH,1);assert(z==0.30);
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_UP,10);one_jog(J_UP,1);
    assert(plates.last.z[4]==19 && plates.draft.z[4]==20 && plates.draft.mask==18);
    one_jog(J_POINT,1);assert(z==0.32);one_jog(J_POINT,4);
    assert(plates.last.z[4]==19 && plates.draft.z[4]==20 && z==0.30);
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    // Even a stale last-Z value equal to today's coordinate cannot arm a mark.
    plates.last.z[4]=30;
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_DOWN,500);one_jog(J_POINT,1);
    assert(z==5.30 && !job_jog(current.seq,0,J_MARK,1,NULL));
    one_jog(J_HOME,0);
    JobView fail;char fail_id[17];unsigned prior=moves;
    slip_after_xy=true;
    assert(job_jog(current.seq,0,J_POINT,4,NULL) && job_request(&fail,fail_id));
    run_tool(fail);
    assert(current.jog.error==WHY_POSITION && !current.referenced && moves==prior+1 && z==5);
    assert(plates.draft.z[4]==20 && !job_jog(current.seq,0,J_MARK,4,NULL));
    puts("PASS old reading, extra clearance and failed XY cannot arm a mark or cause an unverified descent");
    one_jog(J_CLEAR,0);assert(!plates.last.mask && !plates.draft.mask);
    PlateBank trial={0};trial.draft.mask=16;trial.draft.z[4]=14;
    assert(plate_near(&trial,4)==24 && !plate_near(&trial,3));
    trial.draft.z[4]=110;assert(plate_floor(&trial,-1)==120);
    trial.draft.z[4]=1;assert(plate_near(&trial,4)==20);
    puts("PASS Mid move away and back, manual first contact, separate last 0.19 and set 0.20, revisit 0.30 and no implicit mark");
    one_jog(J_HOME,0);
    one_jog(J_FRONT,100);assert(y==79);
    one_jog(J_BACK,100);assert(y==80);
    one_jog(J_LEFT,1000);assert(x==70);
    one_jog(J_RIGHT,500);assert(x==75);
    one_jog(J_DOWN,100);assert(z==6);
    one_jog(J_UP,100);assert(z==5);
    for(int i=0;i<9;i++){
        one_jog(J_POINT,i);assert(z==5 && x*100==plate_x(i) && y*100==plate_y(i));
        manual_first_contact();
        for(int k=0;k<3;k++)one_jog(J_UP,10);
        if(i==0){one_jog(J_UP,5);one_jog(J_UP,1);}
        if(i==1){one_jog(J_DOWN,1);one_jog(J_DOWN,1);}
        if(i==4)one_jog(J_DOWN,1);
        one_jog(J_MARK,i);
    }
    assert(plates.draft.mask==511 && plates.draft.z[4]==21);
    one_jog(J_SAVE,0);one_jog(J_SAVE,1);
    one_jog(J_ENABLE,0);assert(plates.active==1);
    PlateMap raw=plates.saved[0],effective;
    unsigned old_moves=moves;
    one_jog(J_CLOSER,10);assert(plates.trim[0]==-10 && !plates.trim[1]);
    assert(!memcmp(&raw,&plates.saved[0],sizeof raw));
    assert(plate_effective(&raw,plates.trim[0],&effective));
    for(int k=0;k<9;k++)assert(effective.z[k]==raw.z[k]-10);
    assert(!plate_effective(&raw,-14,&effective));
    one_jog(J_FARTHER,5);assert(plates.trim[0]==-5);
    plate_mount();assert(plates.trim[0]==-5 && !plates.active);
    flip(trim_paths[0],7);plate_mount();assert(plates.trim[0]==-10);
    one_jog(J_ENABLE,0);one_jog(J_ZERO,0);plate_mount();assert(!plates.trim[0] && !plates.active);
    assert(moves==old_moves);
    puts("PASS saved offset, fresh mount, torn record recovery, zero and unchanged points");
    PlateMap savedA=plates.saved[0];
    one_jog(J_ENABLE,0);one_jog(J_SET_A,9795);
    assert(plates.trim[0]==-5 && !plates.trim[1] && moves==old_moves);
    JobView offer={.source=SOURCE_LOCAL,.dynamic=true,.phase=JOB_DONE,.done=50,
        .mesh_profile=1,.z_saved=-5,.z_applied=-4,.z_want=-8};
    plate_offer(&offer);
    assert(plates.offer_slot==1 && plates.offer_trim==-9 && plates.trim[0]==-5);
    assert(!plate_update((Jog){.op=J_SET_B,.arg=9791}));
    assert(!plate_update((Jog){.op=J_SET_A,.arg=9786}));
    assert(plates.trim[0]==-5);
    one_jog(J_SET_A,9791);assert(!plates.offer_slot && plates.trim[0]==-9);
    plate_mount();
    assert(plates.trim[0]==-9 && !memcmp(&plates.saved[0],&savedA,sizeof savedA));
    one_jog(J_ENABLE,0);one_jog(J_SET_A,9800);
    assert(!plates.trim[0] && moves==old_moves);
    puts("PASS absolute offset, applied-only Live Z, unchanged mesh, wrong slot, bounds, reboot and no motion");
    one_jog(J_OFF,0);
    one_jog(J_CLEAR,0);assert(!plates.draft.mask);
    memset(&plates,0,sizeof plates);memset(plate_generation,0,sizeof plate_generation);
    plate_mount();assert(!plates.active && plates.saved[0].mask==511);
    one_jog(J_LOAD,1);
    assert(plates.draft.z[0]==14 && plates.draft.z[1]==22);
    assert(alpha_plate_gauge()==10);
    assert(!plate_update((Jog){.x=1000,.y=7000,.z=0,.op=J_MARK,.arg=0}));
    // A valid CRC with an unknown gauge must never be interpreted as paper.
    PlateRecord mismatched;
    assert(plate_read(3,&mismatched) && mismatched.gauge==10);
    mismatched.gauge=20;mismatched.crc=plate_crc(&mismatched);
    FILE *alien=fopen(plate_paths[3],"wb");assert(alien);
    assert(fwrite(&mismatched,1,sizeof mismatched,alien)==sizeof mismatched && !fclose(alien));
    assert(!plate_read(3,&mismatched));
    puts("PASS 0.14 and 0.22 mm captured, saved and reloaded, wrong gauge rejected");
    PlateMap bad=plates.draft;
    bad.mask=255;assert(!plate_save(0,bad));
    bad.mask=511;bad.z[0]=0;assert(!plate_save(0,bad));
    bad.mask=511;bad.z[0]=9801;assert(!plate_save(0,bad));
    bad.z[0]=9800;assert(plate_complete(&bad));
    bad.z[0]=24;assert(plate_save(0,bad));
    flip(plate_paths[0],17);
    memset(&plates,0,sizeof plates);memset(plate_generation,0,sizeof plate_generation);
    plate_mount();assert(!plates.active && plates.saved[0].z[0]==14 && !plates.saved[1].mask);
    parser=(PlaReader){0};assert(alpha_grid(&parser,plates.saved[0].z));
    dynamic=true;
    char line[84]="G1 X20 Z0.20500 F1200";
    assert(slow_xy(line,75) && strstr(line,"F1200")); // no planar flag on fresh context
    const char *s="; total layer number: 1\n; EXECUTABLE_BLOCK_START\n; ALPHA_LINK_PLA_V1\nM140 S0\nG21\nG90\nM82\nG28\nG1 Z5 F300\nM400\nM104 S210\nM109 S210\nG92 E0\n;LAYER_CHANGE\n;Z:0.2\nG1 X32.5 Y40 F1200\nG1 Z0.2\nG1 X37.5 E0.1 F1200\n";
    PlaStats stats={0};
    size_t offset=0;
    while(offset<strlen(s)){
        size_t used=alpha_pla(&parser,(const uint8_t*)s+offset,strlen(s)-offset,&stats,line);
        assert(!stats.error && (used || line[0]));offset+=used;
    }
    assert(plan_planar() && strstr(line,"Z0.31000") && strstr(line,"F1200"));
    assert(slow_xy(line,75) && strstr(line,"F900"));
    dynamic=false;
    puts("PASS damaged profile recovery, incomplete mesh, physical travel bounds, corrected planar Tune");

    one_jog(J_LOAD,0);assert(plates.draft.z[4]==21);
    one_jog(J_POINT,4);
    assert(current.jog.z==31);
    one_jog(J_DOWN,100);one_jog(J_DOWN,100);
    one_jog(J_UP,10);one_jog(J_UP,1);
    assert(plates.last.z[4]==220 && plates.draft.z[4]==21);
    one_jog(J_MARK,4);assert(plates.draft.z[4]==220);
    one_jog(J_POINT,1);one_jog(J_POINT,4);assert(plate_near(&plates,4)==230);
    assert(current.jog.z==230);
    one_jog(J_SAVE,0);
    memset(&plates,0,sizeof plates);memset(plate_generation,0,sizeof plate_generation);
    plate_mount();
    assert(!plates.active && !plate_near(&plates,4));
    one_jog(J_ENABLE,0);
    assert(!plates.draft.mask && plate_near(&plates,4)==230);
    one_jog(J_POINT,4);assert(current.jog.z==230);
    assert(!job_jog(current.seq,0,J_RECENTER,0,NULL));
    one_jog(J_POINT,4);blocked_approach(0);
    one_jog(J_HOME,0);one_jog(J_LEFT,500);blocked_approach(0); // off grid
    one_jog(J_HOME,0);one_jog(J_LOAD,0);
    assert(plates.draft.z[4]==220 && plates.draft.z[0]==14);
    one_jog(J_POINT,4);blocked_approach(0);
    one_jog(J_HOME,0);one_jog(J_POINT,4);
    PlateMap raw_center=plates.saved[0],draft_center=plates.draft;
    one_jog(J_CLOSER,10);assert(plates.trim[0]==-10 && plate_near(&plates,4)==230);
    assert(current.jog.z==230);one_jog(J_UP,5);
    assert(current.jog.z==225);
    int proposed=0;
    assert(plate_center_value(&plates,current.jog,0,&proposed) && proposed==5);
    assert(!plate_center_value(&plates,current.jog,1,&proposed));
    unsigned prior_moves=moves;
    one_jog(J_RECENTER,0);
    assert(moves==prior_moves && plates.trim[0]==5 && plate_near(&plates,4)==235);
    assert(!memcmp(&plates.saved[0],&raw_center,sizeof raw_center));
    assert(!memcmp(&plates.draft,&draft_center,sizeof draft_center));
    assert(!job_jog(current.seq,0,J_RECENTER,0,NULL));
    one_jog(J_UP,1);us+=61000000;job_check_present(true);
    assert(!job_jog(current.seq,0,J_RECENTER,0,NULL));
    plate_mount();assert(plates.trim[0]==5 && !plates.active && !plates.draft.mask);
    one_jog(J_HOME,0);one_jog(J_LOAD,0);
    puts("PASS guard empty, off-grid, fixed Z1, enable without load, center replaces trim, unchanged grid and expiry");
    one_jog(J_ENABLE,0);assert(plates.active==1);
    parser=(PlaReader){0};assert(alpha_grid(&parser,plates.saved[0].z));
    one_jog(J_OFF,0);
    puts("PASS Z2.20 last, record, revisit Z2.30, SD save/reload, enable and Rust accept with 2.06 mm spread");
    x+=1;unsigned was=moves;
    JobView v;char id[17];assert(job_jog(current.seq,0,J_DOWN,100,NULL) && job_request(&v,id));
    run_tool(v);assert(current.jog.error==WHY_POSITION && !current.referenced && moves==was);
    one_jog(J_HOME,0);us+=61000000;job_check_present(true);
    assert(!job_jog(current.seq,0,J_DOWN,100,NULL));
    puts("PASS jog, clearance, 9 measurements, save/reload, pose mismatch, expiry, replay guard");
    one_jog(J_CLEAR,0);
    PlateBank original=plates;
    assert(!job_jog(current.seq,0,J_GUIDE,0,NULL));
    one_jog(J_GUIDE,1);assert(current.guide==1 && plate_at(current.jog)==4 && z==5);
    assert(!job_jog(current.seq,0,J_GUIDE,1,NULL));
    assert(!job_jog(current.seq,0,J_ADVANCE,4,NULL));
    one_jog(J_UP,100);
    assert(z==4 && !job_jog(current.seq,0,J_ADVANCE,4,NULL));
    assert(!job_jog(current.seq,0,J_MARK,4,NULL) && !plates.draft.mask);
    one_jog(J_UP,10);
    assert(!job_jog(current.seq,0,J_ADVANCE,1,NULL));
    assert(!job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_ADVANCE,4);
    assert(current.guide==2 && plates.draft.z[4]==390 && plate_at(current.jog)==0 && z==5);
    unsigned beforeExit=moves;
    assert(job_jog(current.seq,0,J_LEAVE,0,NULL) && !current.guide && !lease);
    assert(plates.draft.mask==16 && moves==beforeExit && z==5);
    one_jog(J_POINT,4);assert(z==4 && !job_jog(current.seq,0,J_MARK,4,NULL));one_jog(J_UP,10);
    beforeExit=moves;one_jog(J_MARK,4);
    assert(moves==beforeExit && plates.draft.z[4]==390 && !current.guide && plate_at(current.jog)==4);
    assert(!job_jog(current.seq,0,J_ADVANCE,4,NULL));
    one_jog(J_GUIDE,0);
    const unsigned tour[]={4,0,1,2,5,8,7,6,3};
    for(unsigned i=0;i<9;i++){
        int pt=tour[i];
        assert(current.guide==i+1 && plate_at(current.jog)==pt && z==(i?5:4));
        assert(!job_jog(current.seq,0,J_ADVANCE,pt,NULL));
        if(i)one_jog(J_UP,100);
        assert(!job_jog(current.seq,0,J_ADVANCE,pt,NULL));
        one_jog(J_UP,10);
        assert(guide_measured(current.guide,current.jog));
        unsigned countMoves=moves;
        if(i==3){
            uint32_t receipt=0;
            assert(job_bridge(current.seq,0,(BridgeCommand){.code=13,.slot=J_ADVANCE,.step=pt},NULL,hotend,&receipt));
            assert(job_request(&v,id) && receipt==v.seq);run_tool(v);
        }else one_jog(J_ADVANCE,pt);
        assert(moves==countMoves+(i==8?1:2) && z==5 && plates.draft.z[pt]==390);
        assert(!job_jog(current.seq,0,J_ADVANCE,pt,NULL));
    }
    assert(current.guide==GUIDE_DONE && plate_complete(&plates.draft) && !plates.active);
    assert(!memcmp(original.saved,plates.saved,sizeof plates.saved) && !memcmp(original.trim,plates.trim,sizeof plates.trim));
    one_jog(J_POINT,3);assert(z==4 && !job_jog(current.seq,0,J_MARK,3,NULL));
    one_jog(J_UP,1);one_jog(J_MARK,3);
    assert(!current.guide && plate_at(current.jog)==3 && plates.draft.z[3]==399 && plates.draft.z[4]==390);
    one_jog(J_GUIDE,0);one_jog(J_UP,10);us+=61000000;job_check_present(true);
    assert(!job_snapshot().guide && !job_jog(current.seq,0,J_ADVANCE,4,NULL));
    one_jog(J_GUIDE,1);one_jog(J_UP,5);x+=1;was=moves;
    assert(job_jog(current.seq,0,J_ADVANCE,4,NULL) && job_request(&v,id));run_tool(v);
    assert(current.jog.error==WHY_POSITION && !current.guide && moves==was && plates.draft.z[4]==390);
    // Realistic uneven grid and a large negative print trim. Only use the raw
    // readings for positioning. Auto-approach all nine and finish at clearance.
    plates.draft=(PlateMap){.mask=511,.z={130,160,150,130,140,150,120,120,130}};
    plates.active=1;plates.saved[0]=plates.draft;plates.trim[0]=-95;
    PlateBank beforeTour=plates;
    one_jog(J_GUIDE,1);
    for(unsigned i=0;i<9;i++){
        int pt=tour[i];
        assert(current.guide==i+1 && plate_at(current.jog)==pt);
        assert(current.jog.z==beforeTour.draft.z[pt]+10);
        assert(!job_jog(current.seq,0,J_ADVANCE,pt,NULL));
        one_jog(J_UP,10);one_jog(J_ADVANCE,pt);
    }
    assert(z==5 && current.guide==GUIDE_DONE && !memcmp(&plates.draft,&beforeTour.draft,sizeof plates.draft));
    assert(plates.trim[0]==-95 && !memcmp(&plates.saved,&beforeTour.saved,sizeof plates.saved));
    one_jog(J_POINT,4);assert(current.jog.z==150);
    one_jog(J_POINT,7);assert(current.jog.z==130);
    one_jog(J_POINT,4);assert(current.jog.z==150 && !job_jog(current.seq,0,J_MARK,4,NULL));
    one_jog(J_UP,10);one_jog(J_UP,1);one_jog(J_MARK,4);
    assert(plates.draft.z[4]==139 && !job_jog(current.seq,0,J_MARK,4,NULL));
    assert(plates.saved[0].z[4]==140 && plates.trim[0]==-95);
    plates.trim[0]=20;
    one_jog(J_POINT,4);assert(current.jog.z==170);
    one_jog(J_LEFT,100);assert(z==5);
    puts("PASS uneven A, nine assisted approaches, negative trim isolated, final lift, edit once, positive trim and free XY");
    puts("PASS guided Home, center first, exit, nine verified lifts, single-tap advance, Bridge, last lift only, independent edits, expiry and mismatch");

}
static void test_idle_off(void){
    uint32_t ticket=0;JobView j;char id[17];
    BridgeCommand cmd={.code=14};
    current=(JobView){.phase=JOB_RUNNING,.source=SOURCE_LOCAL};
    assert(!job_heater_off(0,0,false,NULL) && !lease);
    for(offFault=0;offFault<=6;offFault++){
        current=(JobView){.seq=++counter,.revision=3};
        int32_t heat[3]={17500,20500,31};
        target=heat[1];hotend=heat[0];offWrites=offSamples=0;
        assert(!job_heater_off(current.seq,2,false,NULL) && !lease);
        assert(job_bridge(current.seq,3,cmd,NULL,hotend,&ticket));
        assert(!job_heater_off(current.seq,0,false,NULL));
        assert(job_request(&j,id) && j.seq==ticket && j.off_only);
        assert(controller_ready(&j,1,0,heat));
        assert(!controller_ready(&j,2,0,heat) && !controller_ready(&j,1,1,heat));
        JobView fake=j;fake.step.op=MC_HOME;
        assert(!controller_ready(&fake,1,0,heat));
        fake=j;fake.off_only=false;assert(!controller_ready(&fake,1,0,heat));
        heat[0]=HOTEND_TRIP_CENTI_C;assert(!controller_ready(&j,1,0,heat));
        run_tool(j);
        assert(!lease && !moves && !full_home && !current.can_present && current.shutdown.attempted);
        if(offFault==0 || offFault==6){
            assert(offWrites==1 && !target && current.phase==JOB_DONE && !current.reason);
            assert(current.shutdown.off.sample && !current.shutdown.off.checks && !current.shutdown.off.drive);
            assert(offSamples==(offFault==6?3:1));
        }else assert(offWrites==2 && current.phase==JOB_ERROR && current.reason==WHY_CUT);
    }
    current=(JobView){.seq=++counter};
    assert(job_heater_off(current.seq,0,false,NULL));us+=3600000;
    assert(job_request(&j,id) && j.reason==WHY_TIMEOUT);
    assert(!controller_ready(&j,1,0,(int32_t[3]){8000,19000,25}));
    j.phase=JOB_ERROR;job_close(j);
    puts("PASS idle heater-off only, no motion, stale / active / hot / busy blocked, ACK, target, stale sample, drive and recovery");
}
int main(int argc,char **argv){
    _set_error_mode(_OUT_TO_STDERR);
    assert(argc==4);
    journal_mount();
    const char *mode=argv[1],*id="0123456789abcdef";
    FILE *f=fopen("M211.reply","rb");assert(f);
    assert(fread(limits,1,sizeof limits,f)==87);fclose(f);
    assert(!BCryptOpenAlgorithmProvider(&algo,BCRYPT_SHA256_ALGORITHM,NULL,0));
    if(!strcmp(mode,"profiles")){test_cached_profiles();return 0;}
    if(!strcmp(mode,"unhomed")){test_lower();return 0;}
    if(!strcmp(mode,"jog")){test_jog();return 0;}
    if(!strcmp(mode,"idle-off")){test_idle_off();return 0;}
    if(!strncmp(mode,"live-",5) || !strncmp(mode,"base-",5)){
        z_case=mode[0]=='l'?2:1;mode+=5;
        z_trace=fopen(z_case==2?"live.txt":"base.txt","wb");assert(z_trace);
        assert(!job_z(current.seq,current.revision,1));
    }
    paper_path=!strcmp(mode,"mesh-paper");
    bool mesh_case=!strncmp(mode,"mesh-",5);
    if(mesh_case){
        plates.saved[0]=(PlateMap){.z={14,22,19,21,20,18,16,24,17},.mask=511};
        if(!paper_path)plates.saved[0]=(PlateMap){.z={200,200,210,220,180,220,200,200,210},.mask=511};
        if(z_case){
            for(int k=0;k<9;k++)plates.saved[0].z[k]-=10;
            plates.trim[0]=-10;
        }
        plates.active=1;mode+=5;
    }
    f=fopen("print.gcode","rb");assert(f);
    fseek(f,0,SEEK_END);unsigned size=ftell(f);rewind(f);
    uint8_t *data=malloc(size);assert(fread(data,1,size,f)==size);fclose(f);
    Record *r=&jobs[0];r->seq=1;r->item.size=size;
    snprintf(r->item.name,sizeof r->item.name,"%s_%s",id,argv[3]);
    assert(!mbedtls_sha256(data,size,r->sha,0));free(data);
    bool legacy=card_is_plan(id);
    BridgeCommand inspect={.code=15,.slot=0x01234567,.step=0x89abcdef};
    BridgeCommand approve=inspect,dismiss=inspect;approve.code=16;dismiss.code=17;
    uint32_t ack=0;
    assert(!job_bridge(current.seq,0,approve,NULL,hotend,&ack));
    assert(legacy || !job_prepared(id));
    assert(!job_control(0,0,JOB_START));
    if(!legacy){
        if(paper_path){
            reader=(TaskHandle_t)1;
            assert(job_bridge(current.seq,0,inspect,NULL,hotend,&ack));
            assert(current.source==SOURCE_SCAN && current.bridge && ack==current.seq);
            assert(!job_bridge(current.seq,0,approve,NULL,hotend,&ack));
        }else current=(JobView){.seq=1,.phase=JOB_RUNNING,.source=SOURCE_SCAN};
        assert(take_store());
        JobView v=current;
        if(!strcmp(mode,"scan-bad"))r->sha[0]^=1;
        bool ok=card_scan(id,&v);
        if(paper_path){
            assert(ok && !full_home && !moves && !target);
            v.phase=JOB_DONE;job_finish(v);
            assert(!job_bridge(current.seq,current.revision,approve,NULL,hotend,&ack));
        }
        release_store();if(!paper_path)current=(JobView){.seq=2};
        if(!strcmp(mode,"scan-bad")||!strcmp(mode,"reject")){
            assert(!ok && !job_prepared(id) && !full_home && !target);
            printf("PASS blocked %s line %u reason %u\n",mode,v.plan_line,v.check_error);return 0;
        }
        assert(ok && job_prepared(id) && v.layers==atoi(argv[2]) && !full_home && !target);
        assert(!job_prepared("0123456789abcdee"));
        if(mesh_case){
            assert(checked.active==1);
            if(paper_path){
                PlanInfo pi={0};assert(card_plan_details(id,&pi));
                assert(pi.zmin==-23); // smallest 0.14 + 0.20 layer - 0.10 sheet = 0.24
            }
            if(!z_case && strcmp(argv[3],"High.gcode"))assert(checked.edges==!paper_path);
            if(!strcmp(mode,"invalidate")){
                assert(plate_update((Jog){.op=J_OFF}));
                assert(!job_prepared(id) && !job_command(JOB_START,current.seq,id));
                assert(!target && !moves && !full_home);puts("PASS switching invalidates checked plan");return 0;
            }
        }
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
    if(reset_tune || stop || shift || timeout_pause || !strcmp(mode,"tune"))pause_layer=mesh_case && strcmp(argv[3],"High.gcode")?1:atoi(argv[2])-1;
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
    if(paper_path){
        uint32_t seq=current.seq,rev=current.revision;
        assert(current.phase==JOB_DONE && job_review_ready(seq) && !full_home && !target);
        assert(!job_bridge(seq,rev+1,approve,NULL,hotend,&ack));
        assert(!job_bridge(seq+1,rev,approve,NULL,hotend,&ack));
        BridgeCommand wrong=approve;wrong.step--;
        assert(!job_bridge(seq,rev,wrong,NULL,hotend,&ack));
        assert(!job_bridge(seq,rev,approve,NULL,22000,&ack));
        us+=120000001;
        assert(!job_review_ready(seq) && !job_bridge(seq,rev,approve,NULL,hotend,&ack));
        assert(job_bridge(seq,rev,dismiss,NULL,hotend,&ack));
        assert(job_bridge(current.seq,current.revision,inspect,NULL,hotend,&ack));
        JobView fresh=current;assert(take_store() && card_scan(id,&fresh));
        fresh.phase=JOB_DONE;job_finish(fresh);release_store();
        assert(!job_bridge(seq,rev,approve,NULL,hotend,&ack));
        seq=current.seq;rev=current.revision;
        assert(!full_home && !target && !moves && job_review_ready(seq));
        assert(job_bridge(seq,rev,approve,NULL,hotend,&ack));
        assert(!job_bridge(seq,rev,approve,NULL,hotend,&ack));
        assert(!job_bridge(current.seq,current.revision,dismiss,NULL,hotend,&ack));
        assert(job_request(&j,key) && j.bridge && ack==j.seq && !strcmp(key,id));
        puts("PASS Bridge review, wrong file, stale, expired, rescan, exact file, one decision, no implicit start");
    }else assert(job_command(JOB_START,current.seq,id) && job_request(&j,key));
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
    if(z_trace){
        assert(fclose(z_trace)==0);
        assert(!job_z(current.seq,current.revision,1));
        if(z_case==2 && current.phase==JOB_DONE){
            assert(z_sent==7 && z_acks==7 && current.z_applied==5);
            puts("PASS 7 live Z taps, stale request, pending lock, controller acknowledgements and positive lift");
        }
    }
    if(paper_path){assert(paper_hits==511);puts("PASS all nine coordinates through actual file check, replay and simulated UART");}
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
    assert(full_home==1 && off==1 && z>=high && z<=90 && e==0);
    double finish=z;
    if(paper_path)assert(job_bridge(current.seq,current.revision,dismiss,NULL,hotend,&ack));
    else assert(job_command(JOB_CLEAR,current.seq,NULL));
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
        assert(job_command(JOB_CLEAR,current.seq,NULL));
        assert(current.jog.op==J_HOME && current.jog.z==500 && current.referenced);
        one_jog(J_FRONT,100);assert(y==79);
        puts("PASS verified ordinary Home survives dismissal for Jog");
        puts("PASS restart at 210 C, Present and bridge Home at 90 C, heater and trip guards");
    }
    clear_check();return 0;
}
