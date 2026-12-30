// Rust handles public API policy. The single worker owns all file transfers.
#include "moon.h"
#include <stddef.h>
#include "monitor.h"
#include "home_json.h"
#include "card.h"
#include "local_key.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "plan_layers.h"
#include "lwip/sockets.h"

enum { API_INFO=1, STATUS, ROOTS, UPLOAD, LIST, METADATA, DOWNLOAD, REMOVE, HOMING, MACROS,
       PRINTER_INFO,OBJECTS,QUERY,TUNE_VIEW,ADJUST,PAUSE_JOB,RESUME_JOB,CANCEL_JOB,THUMB,PLAN_META,
       WS_QUERY,WS_NOTIFY,CONSOLE,ACTION,PRINT_LOG_LIST,PLATE_VIEW };
typedef struct {
    uint32_t boot,seq,revision,layer,layers,bytes,size,enabled,speed,nozzle,rule,after;
    uint32_t applied_speed,applied_nozzle,total_seconds;
    uint32_t filament;
    char filename[192];
    int32_t z_want,z_applied,z_low,z_high,z_saved,z_ready;
    uint32_t mesh_profile;
    int32_t mesh_trim;
} Live;
_Static_assert(sizeof(Live)==288 && offsetof(Live,mesh_profile)==280,"Rust live ABI");
static uint32_t boot_id;
static void ws_poll(void);
typedef struct {
    uint32_t uptime_ms,age_ms,store,screen,theme,files,adc;
    uint32_t heap,low,largest,dma,ui_stack,link_stack,http_stack,upload_stack;
    uint32_t draw_us,draw_max_us,frames,upload_busy;
    uint32_t source,valid,motion_age_ms;
    uint32_t baseline_heap,baseline_largest,baseline_dma,connects;
    uint32_t sd,free,limit,entries;
    PrintView monitor;
    uint32_t job_phase,job_kind,progress,elapsed,remaining;
    uint32_t reason,first_fault,plan_line,acked;
    Shutdown shutdown;
    uint32_t motor_state,motor_left,websockets,present_left;
    uint32_t check_error,scan_layers,scan_seconds,file_seconds,file_filament;
    uint32_t file_z,file_first,file_step,file_fan,pause_left;
} Snapshot;

_Static_assert(sizeof(Snapshot)==368 && offsetof(Snapshot,motor_state)==312 && sizeof(Shutdown)==128 && sizeof(PrintView)==28 && sizeof(Entry)==204,"Rust ABI");
_Static_assert(offsetof(Snapshot,monitor)+offsetof(PrintView,drive)==132 &&
               offsetof(Snapshot,shutdown)+offsetof(Shutdown,off)==224 &&
               offsetof(Snapshot,shutdown)+offsetof(Shutdown,intermediate)==284,"Rust offsets");
extern uint32_t alpha_route(uint32_t post,const char *uri,size_t len,uint32_t auth,uint32_t length);
extern size_t alpha_render(uint32_t op,const Snapshot *s,const Entry *e,char *dst,size_t cap);

static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static Snapshot stats;
static int64_t last_good;
static bool prev_online;
static atomic_bool ws_connected;
#include "store_gate.h"
static QueueHandle_t inbox;
static httpd_handle_t server;
#define RAM (MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)
static Snapshot capture(Live *l){
    Snapshot s;
    portENTER_CRITICAL(&guard);
    s=stats;
    int64_t stamp=last_good;
    portEXIT_CRITICAL(&guard);
    int64_t now=esp_timer_get_time();
    s.uptime_ms=(uint32_t)(now/1000);
    int64_t age=(now-stamp)/1000;
    s.age_ms=(stamp && age<UINT32_MAX)?age:UINT32_MAX;
    s.heap=heap_caps_get_free_size(RAM);
    s.low=heap_caps_get_minimum_free_size(RAM);
    s.largest=heap_caps_get_largest_free_block(RAM);
    s.dma=heap_caps_get_largest_free_block(MALLOC_CAP_DMA);
    CardStatus cs=card_status();
    s.sd=cs.state;s.free=cs.free;s.limit=cs.limit;s.entries=cs.count;
    s.upload_busy=store_busy();
    s.websockets=atomic_load(&ws_connected);
    s.monitor=monitor_snapshot();
    JobView v=job_snapshot();
    s.job_phase=v.phase;s.job_kind=v.source;s.progress=v.percent;
    s.elapsed=v.elapsed;s.remaining=v.left;s.pause_left=v.phase==JOB_PAUSED?v.pause_left:0;
    s.reason=v.reason;s.first_fault=v.first_fault;s.plan_line=v.plan_line;
    if(v.source==SOURCE_SCAN){
        s.check_error=v.check_error;s.scan_layers=v.layers;s.scan_seconds=v.estimate;
    }
    s.shutdown=v.shutdown;
    s.motor_state=v.motor_state;s.motor_left=v.motor_left;s.present_left=v.present_left;
    s.acked=v.source==SOURCE_LOCAL ? v.done : 0;
    if(l){
        *l=(Live){.boot=boot_id,.seq=v.seq,.revision=v.revision};
        if(v.source==SOURCE_LOCAL){
            l->mesh_profile=v.mesh_profile;l->mesh_trim=v.z_saved;
            l->layer=v.layer;l->layers=v.layers;l->size=v.file_size;l->bytes=v.bytes;
            l->z_want=v.z_want;l->z_applied=v.z_applied;l->z_saved=v.z_saved;
            l->z_low=v.z_low;l->z_high=v.z_high;l->z_ready=live_z_ready(&v);
            l->enabled=v.tuning;l->speed=v.desired.speed;l->nozzle=v.desired.nozzle;
            l->rule=v.desired.rule;l->after=v.desired.after;
            l->applied_speed=v.applied.speed;l->applied_nozzle=v.applied.nozzle;
            l->total_seconds=v.wall;
            l->filament=v.dynamic?v.filament:UINT32_MAX;
            if(!card_filename(v.file_id,l->filename) && strlen(v.name)<sizeof(v.name)-1)
                snprintf(l->filename,sizeof(l->filename),"%.16s_%.71s",v.file_id,v.name);
        }else{
            PlateBank bank=plate_view();
            if(bank.active==1 || bank.active==2){
                l->mesh_profile=bank.active;l->mesh_trim=bank.trim[bank.active-1];
            }
        }
    }
    return s;
}
static Snapshot snapshot(void){return capture(NULL);}
void moon_ui(int screen,int theme,int files,int adc,uint32_t draw){
    ws_poll();
    uint32_t free_stack=uxTaskGetStackHighWaterMark(NULL);
    portENTER_CRITICAL(&guard);
    stats.ui_stack=free_stack;
    stats.screen=screen;stats.theme=theme;stats.files=files;stats.adc=adc;
    if(draw){
        stats.frames++;
        stats.draw_us=draw;
        if(stats.draw_max_us<draw)stats.draw_max_us=draw;
    }
    portEXIT_CRITICAL(&guard);
}
void moon_link(bool online,bool storage){
    uint32_t free_stack=uxTaskGetStackHighWaterMark(NULL);
    int64_t stamp=esp_timer_get_time();
    portENTER_CRITICAL(&guard);
    stats.link_stack=free_stack;
    if(online){
        if(!prev_online)stats.connects++;
        last_good=stamp;
    }
    prev_online=online;
    stats.store=online&&storage;
    portEXIT_CRITICAL(&guard);
}
static const char *status_line(unsigned code){
    switch(code){
        case 200:return "200 OK";
        case 201:return "201 Created";
        case 400:return "400 Bad Request";
        case 401:return "401 Unauthorized";
        case 403:return "403 Forbidden";
        case 404:return "404 Not Found";
        case 409:return "409 Conflict";
        case 411:return "411 Length Required";
        case 413:return "413 Content Too Large";
        case 415:return "415 Unsupported Media Type";
        case 422:return "422 Unprocessable Content";
        case 503:return "503 Service Unavailable";
        case 504:return "504 Gateway Timeout";
        case 507:return "507 Insufficient Storage";
        default:return "502 Bad Gateway";
    }
}
static void headers(httpd_req_t *r,unsigned status){
    httpd_resp_set_status(r,status_line(status));
    httpd_resp_set_type(r,"application/json");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Connection","close");
}
static esp_err_t reply(httpd_req_t *r,unsigned op,const Entry *file){
    char body[2304],location[248];
    Snapshot s=snapshot();
    PlanInfo info;
    if(op==METADATA && file && file->layers && card_plan_details(file->name,&info)){
        s.file_z=info.stats.max_z;s.file_first=info.stats.first_step;
        s.file_step=info.stats.last_step;s.file_fan=info.stats.fan_requested;
        s.file_seconds=info.stats.seconds;s.file_filament=info.stats.filament;
    }
    size_t n=alpha_render(op,&s,file,body,sizeof(body));
    if(!n){op=502;n=alpha_render(op,&s,NULL,body,sizeof(body));}
    headers(r,op>=400?op:op==UPLOAD?201:200);
    if(op==UPLOAD && file){
        snprintf(location,sizeof(location),"/server/files/gcodes/%s",file->name);
        httpd_resp_set_hdr(r,"Location",location);
    }
    return httpd_resp_send(r,body,n);
}
static bool send_all(int fd,const char *b,int n){
    while(n>0){
        int sent=send(fd,b,n,0);
        if(sent<=0)return false;
        b+=sent;n-=sent;
    }
    return true;
}
static bool read_all(int fd,void *data,int n){
    char *b=data;
    while(n>0){
        int count=recv(fd,b,n,0);
        if(count<=0)return false;
        b+=count;n-=count;
    }
    return true;
}
// Private storage protocol. Only allow length-framed records from the fixed
// LAN address. No redirects, no arbitrary URLs, no client headers forwarded.
static int open_store(void){
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0)return -1;
    const struct timeval t={.tv_sec=8};
    const struct sockaddr_in peer={.sin_family=AF_INET,.sin_port=htons(BRIDGE_PORT),
        .sin_addr={.s_addr=paired_addr()}};
    if(setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof(t))||
       setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof(t))||
       connect(fd,(const struct sockaddr*)&peer,sizeof(peer))){
        close(fd);return -1;
    }
    return fd;
}
static unsigned read_store_header(int fd,unsigned *len){
    char h[512];
    int64_t deadline=esp_timer_get_time()+12000000;
    for(size_t i=0;i<sizeof(h)-1;i++){
        if(esp_timer_get_time()>deadline || !read_all(fd,h+i,1))return 502;
        if(i<3 || memcmp(h+i-3,"\r\n\r\n",4))continue;
        h[i+1]=0;
        if(strncmp(h,"HTTP/1.1 ",9))return 502;
        int code=atoi(h+9);
        switch(code){
            case 400:case 404:case 409:case 413:case 422:case 503:case 507:return code;
            case 200:break;
            default:return 502;
        }
        const char *cl=strstr(h,"\r\nContent-Length: ");
        if(!cl || strstr(h,"Transfer-Encoding:"))return 502;
        char *end=NULL;
        unsigned long n=strtoul(cl+18,&end,10);
        if(end==cl+18 || *end!='\r'||n>1000*sizeof(Entry))return 502;
        *len=n;return 200;
    }
    return 502;
}
#define STORE_HEADERS " HTTP/1.1\r\nHost: %s\r\nUser-Agent: AlphaStore/1\r\nConnection: close\r\n"
static esp_err_t query_store(httpd_req_t *r,unsigned op,int fd){
    char buf[520],host[16];
    if(!bridge_ip(host))return reply(r,503,NULL);
    const char *param=op==METADATA?strchr(r->uri,'=')+1:"";
    int n=snprintf(buf,sizeof(buf),"GET /alpha-link/store/%s%s" STORE_HEADERS "\r\n",
        op==METADATA?"item/":"list",param,host);
    if(n<=0||n>=sizeof(buf)||!send_all(fd,buf,n))return reply(r,503,NULL);
    unsigned bytes=0,code=read_store_header(fd,&bytes);
    if(code!=200)return reply(r,code,NULL);
    if(bytes%sizeof(Entry))return reply(r,502,NULL);
    Entry e;
    if(op==METADATA){
        if(bytes!=sizeof(e)||!read_all(fd,&e,sizeof(e))||strncmp(param,e.name,sizeof(e.name)))return reply(r,502,NULL);
        return reply(r,op,&e);
    }
    headers(r,200);
    Snapshot s=snapshot();
    if(httpd_resp_sendstr_chunk(r,"{\"result\":[")!=ESP_OK)return ESP_FAIL;
    for(unsigned offset=0;offset<bytes;offset+=sizeof(e)){
        if(!read_all(fd,&e,sizeof(e)))return ESP_FAIL;
        buf[0]=',';
        size_t used=alpha_render(LIST,&s,&e,buf+1,sizeof(buf)-1);
        if(!used||httpd_resp_send_chunk(r,offset?buf:buf+1,used+(offset!=0))!=ESP_OK)return ESP_FAIL;
    }
    if(httpd_resp_sendstr_chunk(r,"]}")!=ESP_OK)return ESP_FAIL;
    return httpd_resp_send_chunk(r,NULL,0);
}
static char chunk[4096] __attribute__((aligned(16)));
static unsigned upload(httpd_req_t *r,int fd,Entry *e){ // single upload worker
    char type[160];
    if(httpd_req_get_hdr_value_str(r,"Content-Type",type,sizeof(type))!=ESP_OK ||
        strncmp(type,"multipart/form-data;",20) || !strstr(type,"boundary="))return 415;
    for(char *p=type;*p;p++)if((unsigned char)*p<32 || (unsigned char)*p>126)return 415;
    if(httpd_req_get_hdr_value_len(r,"Expect")){
        static const char interim[]="HTTP/1.1 100 Continue\r\n\r\n";
        if(!send_all(httpd_req_to_sockfd(r),interim,sizeof(interim)-1))return 502;
    }
    if(fd<0){
        unsigned err=card_upload(r,type,e,(uint8_t*)chunk);
        return err?err:UPLOAD;
    }
    char host[16];
    if(!bridge_ip(host))return 503;
    int n=snprintf(chunk,sizeof(chunk),"POST /alpha-link/store/upload" STORE_HEADERS
        "Content-Length: %u\r\nContent-Type: %s\r\n\r\n",host,(unsigned)r->content_len,type);
    if(n<=0||n>=sizeof(chunk)||!send_all(fd,chunk,n))return 503;
    size_t left=r->content_len;
    int64_t end=esp_timer_get_time()+900000000LL;
    while(left){
        if(esp_timer_get_time()>end)return 504;
        int got=httpd_req_recv(r,chunk,left>sizeof(chunk)?sizeof(chunk):left);
        if(got<=0)return 504;
        if(!send_all(fd,chunk,got))return 502;
        left-=got;
    }
    unsigned bytes=0,code=read_store_header(fd,&bytes);
    if(code!=200)return code;
    if(bytes!=sizeof(*e)||!read_all(fd,e,sizeof(*e)))return 502;
    return UPLOAD;
}
#include "macro_http.h"
#include "remote_http.h"
#include "plate_http.h"
typedef struct {httpd_req_t *request;bool sent;} HistoryReply;
static bool send_record(void *ctx,const char *prefix,const char *data){
    HistoryReply *out=ctx;
    if(!out->sent){headers(out->request,200);out->sent=true;}
    return (!*prefix || httpd_resp_sendstr_chunk(out->request,prefix)==ESP_OK) &&
        (!*data || httpd_resp_sendstr_chunk(out->request,data)==ESP_OK);
}
static unsigned print_history(httpd_req_t *r){
    HistoryReply output={.request=r};
    if(!card_prints(send_record,&output))return output.sent?0:502;
    httpd_resp_send_chunk(r,NULL,0);
    return 0;
}
static void file_worker(void *arg){
    httpd_req_t *r=NULL;
    for(;;){
        uint32_t free_stack=uxTaskGetStackHighWaterMark(NULL);
        portENTER_CRITICAL(&guard);
        stats.upload_stack=free_stack;
        portEXIT_CRITICAL(&guard);
        if(!xQueueReceive(inbox,&r,portMAX_DELAY))continue;
        int sock=httpd_req_to_sockfd(r);
        Entry e={0};
        unsigned code=0;
        if(!strcmp(r->uri,"/alpha/console"))code=remote_request(r,CONSOLE);
        else if(!strcmp(r->uri,"/alpha/macros"))code=macro_transfer(r);
        else if(!strcmp(r->uri,"/alpha/prints"))code=print_history(r);
        else if(r->method==HTTP_POST){
            bool local=card_status().state==SD_READY;
            bool require_sd=httpd_req_get_hdr_value_len(r,"X-Alpha-SD-Only")>0;
            int fd=(local||require_sd)?-1:open_store();
            code=fd<0&&!local?503:upload(r,fd,&e);
            if(fd>=0)close(fd);
        }else{
            const char *name=strrchr(r->uri,'/')+1;
            if(r->method==HTTP_GET)code=card_download(r,name,(uint8_t*)chunk);
            else if(!card_lookup(name,&e))code=404;
            else{code=card_remove(name);if(!code)code=REMOVE;}
        }
        if(code)reply(r,code,(code==UPLOAD||code==REMOVE)?&e:NULL);
        shutdown(sock,SHUT_RDWR);
        httpd_req_async_handler_complete(r);
        release_transfer();
    }
}
static bool authorized(httpd_req_t *r){
    char key[sizeof(ALPHA_KEY)];
    if(httpd_req_get_hdr_value_len(r,"X-Api-Key")!=sizeof(key)-1 ||
       httpd_req_get_hdr_value_str(r,"X-Api-Key",key,sizeof(key))!=ESP_OK)return false;
    unsigned diff=0;
    for(unsigned i=0;i<sizeof(key)-1;i++)diff|=key[i]^ALPHA_KEY[i];
    return !diff;
}
static esp_err_t card_query(httpd_req_t *r,unsigned op,const Snapshot *s){
    Entry e;
    if(op==METADATA){
        if(!card_lookup(strchr(r->uri,'=')+1,&e))return reply(r,404,NULL);
        PlanInfo info;
        if(card_plan_details(e.name,&info))e.layers=info.stats.layers;
        return reply(r,card_is_plan(e.name)?PLAN_META:op,&e);
    }
    char row[460];
    headers(r,200);
    if(httpd_resp_sendstr_chunk(r,"{\"result\":[")!=ESP_OK)return ESP_FAIL;
    for(unsigned i=0;i<s->entries;i++){
        if(!card_entry(i,&e))return ESP_FAIL;
        row[0]=',';
        Snapshot item=*s;
        PlanInfo info;
        if(card_plan_details(e.name,&info)){
            e.layers=info.stats.layers;
            item.file_seconds=info.stats.seconds;item.file_filament=info.stats.filament;
        }
        size_t used=alpha_render(LIST,&item,&e,row+1,sizeof(row)-1);
        if(!used||httpd_resp_send_chunk(r,i?row:row+1,used+(i!=0))!=ESP_OK)return ESP_FAIL;
    }
    if(httpd_resp_sendstr_chunk(r,"]}")!=ESP_OK)return ESP_FAIL;
    return httpd_resp_send_chunk(r,NULL,0);
}
// This handler is synchronous and runs only on the single HTTP server task.
static esp_err_t home_reply(httpd_req_t *r){
    static char body[2048];
    HomeTrace h;
    monitor_homing(&h);
    size_t n=home_json(body,sizeof(body),&h);
    if(!n)return reply(r,502,NULL);
    headers(r,200);
    return httpd_resp_send(r,body,n);
}
#include "moon_live.h"
static esp_err_t dispatch(httpd_req_t *r){
    char host[40];
    uint32_t remaining=uxTaskGetStackHighWaterMark(NULL);
    portENTER_CRITICAL(&guard);
    stats.http_stack=remaining;
    portEXIT_CRITICAL(&guard);
    unsigned op=alpha_route(r->method==HTTP_DELETE?2:r->method==HTTP_POST,r->uri,strlen(r->uri),authorized(r),r->content_len);
    if(httpd_req_get_hdr_value_len(r,"Origin") || httpd_req_get_hdr_value_len(r,"Transfer-Encoding") ||
       httpd_req_get_hdr_value_len(r,"Content-Encoding") ||
       httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK || !panel_host_ok(host,httpd_req_to_sockfd(r)))op=403;
    if(op==PLATE_VIEW){plate_reply(r);return ESP_FAIL;}
    if(op==ACTION){
        unsigned err=remote_request(r,op);
        if(err)reply(r,err,NULL);
        return ESP_FAIL;
    }
    if(op==HOMING){home_reply(r);return ESP_FAIL;}
    if(op>=PRINTER_INFO && op<=THUMB){live_http(r,op);return ESP_FAIL;}
    Snapshot s=snapshot();
    if(s.sd!=SD_READY){
        if(op==DOWNLOAD||op==REMOVE)op=503;
        if((op==UPLOAD||op==LIST||op==METADATA)&&(s.sd==SD_FAULT||!s.store||s.age_ms>=20000))op=503;
    }else if(op==UPLOAD && (!s.limit || r->content_len>s.limit+65536u))op=507;
    if((op==MACROS||op==PRINT_LOG_LIST) && s.sd!=SD_READY)op=503;
    if(op==UPLOAD||op==DOWNLOAD||op==REMOVE||op==MACROS||op==CONSOLE||op==PRINT_LOG_LIST){
        if(!take_transfer(op==DOWNLOAD))op=409;
        else{
            httpd_req_t *copy=NULL;
            if(httpd_req_async_handler_begin(r,&copy)==ESP_OK){
                if(xQueueSend(inbox,&copy,0)==pdTRUE)return ESP_OK;
                httpd_req_async_handler_complete(copy);
            }
            release_transfer();op=503;
        }
    }
    if((op==LIST||op==METADATA)&&s.sd==SD_READY){
        card_query(r,op,&s);
    }else if(op==LIST||op==METADATA){
        int fd=open_store();
        if(fd<0)reply(r,503,NULL);
        else{query_store(r,op,fd);close(fd);}
    }else reply(r,op,NULL);
    // One request per connection. In particular, do not drain a rejected body.
    return ESP_FAIL;
}
static esp_err_t open_session(httpd_handle_t h,int fd){
    struct sockaddr_in peer={0};
    socklen_t len=sizeof(peer);
    if(getpeername(fd,(struct sockaddr*)&peer,&len) || peer.sin_family!=AF_INET ||
       peer.sin_addr.s_addr!=paired_addr())return ESP_FAIL;
    int on=1;
    setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&on,sizeof(on));
    return ESP_OK;
}
void moon_start(void){
    static bool started=false;
    if(started)return;
    Snapshot s=snapshot();
    if(s.heap<65536 || s.largest<24576)return;
    stats.baseline_heap=s.heap;stats.baseline_largest=s.largest;stats.baseline_dma=s.dma;
    inbox=xQueueCreate(1,sizeof(httpd_req_t*));
    if(!inbox)return;
    TaskHandle_t worker=NULL;
    if(xTaskCreate(file_worker,"review",11264,NULL,3,&worker)!=pdPASS){vQueueDelete(inbox);return;}
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
    boot_id=esp_random();
    cfg.stack_size=9216;cfg.server_port=MOON_PORT;cfg.max_open_sockets=3;cfg.max_uri_handlers=4;
    cfg.recv_wait_timeout=5;cfg.send_wait_timeout=5;cfg.lru_purge_enable=false;
    cfg.open_fn=open_session;cfg.uri_match_fn=httpd_uri_match_wildcard;
    httpd_uri_t req={.uri="/*",.method=HTTP_GET,.handler=dispatch};
    httpd_uri_t websocket={.uri="/websocket",.method=HTTP_GET,.handler=live_ws,.is_websocket=true};
    if(httpd_start(&server,&cfg)==ESP_OK){
        if(httpd_register_uri_handler(server,&websocket)==ESP_OK &&
           httpd_register_uri_handler(server,&req)==ESP_OK){
            req.method=HTTP_POST;
            if(httpd_register_uri_handler(server,&req)==ESP_OK){
                req.method=HTTP_DELETE;
                if(httpd_register_uri_handler(server,&req)==ESP_OK){
                    started=true;
                    printf("Alpha Moon | API 7125 | touch start only\n");return;
                }
            }
        }
        httpd_stop(server);
    }
    vTaskDelete(worker);vQueueDelete(inbox);
}

