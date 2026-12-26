// Drive the firmware's exact body parser against in-memory SD and fragmented reads.
#define main storage_cases
#include "storage.c"
#undef main
#include "job.h"
#include <stdlib.h>
enum {MON_LIVE=1, HTTP_POST=2, ESP_OK=0};
typedef struct {int state,seconds,temp,target,drive;} PrintView;
static PrintView mon={MON_LIVE,0,3000,0,0};
static JobView job;
static PrintView monitor_snapshot(void){return mon;}
static JobView job_snapshot(void){return job;}
static int64_t now;
static int64_t esp_timer_get_time(void){return now;}
typedef struct {
    unsigned method,content_len,used,truncate;
    const char *base;
    MacroBank body,reply;
} httpd_req_t;
static int httpd_req_get_hdr_value_len(httpd_req_t *r,const char *k){return (int)strlen(r->base);}
static int httpd_req_get_hdr_value_str(httpd_req_t *r,const char *k,char *out,unsigned cap){
    const char *v=!strcmp(k,"X-Alpha-Base")?r->base:"application/octet-stream";
    if(strlen(v)>=cap)return 1;strcpy(out,v);return 0;
}
static int httpd_req_recv(httpd_req_t *r,char *p,unsigned n){
    if(r->truncate && r->used>=r->truncate)return 0;
    if(n>17)n=17;
    memcpy(p,(char*)&r->body+r->used,n);r->used+=n;return n;
}
static void headers(httpd_req_t *r,int code){assert(code==200);}
static void httpd_resp_set_type(httpd_req_t *r,const char *type){assert(!strcmp(type,"application/octet-stream"));}
static void httpd_resp_send(httpd_req_t *r,const char *buf,unsigned n){
    assert(n==sizeof(r->reply));memcpy(&r->reply,buf,n);
}
#include "macro_http.h"

int main(void){
    macro_mount();
    httpd_req_t r={0};
    assert(macro_transfer(&r)==0 && r.reply.crc==0x5524b77d);
    r.method=HTTP_POST;r.content_len=400;r.base="5524b77d";r.body=r.reply;
    r.body.items[3].steps[0].mm=3;r.body.crc=macro_crc(&r.body);
    job.phase=JOB_RUNNING;assert(macro_transfer(&r)==409 && !r.used);
    job.phase=JOB_IDLE;mon.target=20500;assert(macro_transfer(&r)==409 && !r.used);
    mon.target=0;mon.drive=12;assert(macro_transfer(&r)==409 && !r.used);
    mon.drive=0;r.truncate=100;assert(macro_transfer(&r)==400 && !active_mac.revision);
    r.truncate=0;r.used=0;r.body.crc++;assert(macro_transfer(&r)==422 && !active_mac.revision);
    r.body.crc--;r.used=0;assert(macro_transfer(&r)==0 && macro_valid(&r.reply) && r.reply.revision==1);
    assert(r.reply.items[3].steps[0].mm==3 && !memcmp(&r.reply,&active_mac,sizeof(active_mac)));
    r.used=0;assert(macro_transfer(&r)==409);
    macro_mount();assert(active_mac.revision==1 && active_mac.items[3].steps[0].mm==3);
    puts("PASS actual ESP transfer handler, fragmented requests, heat, job, CRC, readback and conflicts");
    return 0;
}
