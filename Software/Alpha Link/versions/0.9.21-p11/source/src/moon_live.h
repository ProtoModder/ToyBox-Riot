// ESP-IDF transport only. The Rust crate validates the public contract.
// All scratch buffers and the single subscription are owned by the HTTP task.
typedef struct {
    uint32_t op;
    const char *uri;size_t uri_len;
    const char *body;size_t body_len;
    const char *tag;size_t tag_len;
    Tune value;size_t size;int32_t z_delta;
} LiveRequest;
typedef struct {uint32_t masks[6];} LiveFields;
_Static_assert(sizeof(Live)==288 && offsetof(Live,filename)==64 &&
    sizeof(LiveRequest)==44 && offsetof(LiveRequest,value)==28 && sizeof(LiveFields)==24,"live ABI");
extern unsigned alpha_live(LiveRequest*,const Snapshot*,const Live*,LiveFields*,char*,size_t);
extern const uint8_t *alpha_thumbnail(size_t *len);
static char live_body[768],live_json[2048];
static esp_err_t live_http(httpd_req_t *r,unsigned op){
    if(op==THUMB){
        char name[192];Entry file;
        const char *start=strrchr(r->uri,'/')+1;
        size_t n=strlen(start);
        if(n<=4 || n-4>=sizeof(name))return reply(r,400,NULL);
        memcpy(name,start,n-4);name[n-4]=0;
        if(card_status().state!=SD_READY||!card_lookup(name,&file)||!card_is_plan(name))
            return reply(r,404,NULL);
        const uint8_t *png=alpha_thumbnail(&n);
        headers(r,200);
        httpd_resp_set_type(r,"image/png");
        return httpd_resp_send(r,(const char*)png,n);
    }
    char tag[41]={0};
    if(op>=ADJUST && httpd_req_get_hdr_value_str(r,"X-Alpha-Job",tag,sizeof(tag))!=ESP_OK)
        return reply(r,409,NULL);
    if(r->content_len>sizeof(live_body))return reply(r,413,NULL);
    size_t got=0;
    while(got<r->content_len){
        int n=httpd_req_recv(r,live_body+got,r->content_len-got);
        if(n<=0)return reply(r,400,NULL);
        got+=n;
    }
    Live l;Snapshot s=capture(&l);
    LiveRequest req={.op=op,.uri=r->uri,.uri_len=strlen(r->uri),.body=live_body,
        .body_len=got,.tag=tag,.tag_len=strlen(tag)};
    LiveFields fields={0};
    unsigned code=alpha_live(&req,&s,&l,&fields,live_json,sizeof(live_json));
    if(code!=200)return reply(r,code,NULL);
    if(op>=ADJUST){
        bool accepted=op==ADJUST?(req.z_delta?job_z(l.seq,l.revision,req.z_delta):
            job_tune(l.seq,l.revision,req.value)):
            job_control(l.seq,l.revision,op==PAUSE_JOB?JOB_PAUSE:op==RESUME_JOB?JOB_RESUME:JOB_CANCEL);
        if(!accepted)return reply(r,409,NULL);
    }
    headers(r,200);
    return httpd_resp_send(r,live_json,req.size);
}

// A single read-only subscriber leaves two sockets available for the bridge
// and file transfers. Only the HTTP task accesses the socket and projection.
static LiveFields watched;
static int ws_fd=-1;
static atomic_bool ws_active,ws_queued;
static void ws_close(void *ctx){
    (void)ctx;
    atomic_store(&ws_active,false);
    atomic_store(&ws_connected,false);
    ws_fd=-1;memset(&watched,0,sizeof(watched));
}
static esp_err_t live_ws(httpd_req_t *r){
    int fd=httpd_req_to_sockfd(r);
    if(r->method==HTTP_GET){
        char host[40];
        if(ws_fd>=0 || !authorized(r) || httpd_req_get_hdr_value_len(r,"Origin") ||
           httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK ||
           strcmp(host,PANEL ":7125") || httpd_ws_get_fd_info(r->handle,fd)!=HTTPD_WS_CLIENT_WEBSOCKET)
            return ESP_FAIL;
        ws_fd=fd;r->sess_ctx=&watched;r->free_ctx=ws_close;
        atomic_store(&ws_connected,true);
        return ESP_OK;
    }
    if(fd!=ws_fd || r->sess_ctx!=&watched)return ESP_FAIL;
    httpd_ws_frame_t frame={0};
    if(httpd_ws_recv_frame(r,&frame,0)!=ESP_OK || frame.type!=HTTPD_WS_TYPE_TEXT ||
       !frame.final || !frame.len || frame.len>sizeof(live_body))return ESP_FAIL;
    frame.payload=(uint8_t*)live_body;
    if(httpd_ws_recv_frame(r,&frame,sizeof(live_body))!=ESP_OK)return ESP_FAIL;
    Live live;Snapshot s=capture(&live);
    LiveRequest req={.op=WS_QUERY,.body=live_body,.body_len=frame.len};
    unsigned code=alpha_live(&req,&s,&live,&watched,live_json,sizeof(live_json));
    static const char bad[]="{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32602,\"message\":\"Expected a supported object query or subscription\"}}";
    frame.payload=(uint8_t*)(code==200?live_json:bad);
    frame.len=code==200?req.size:sizeof(bad)-1;
    static const LiveFields empty={0};
    atomic_store(&ws_active,memcmp(&watched,&empty,sizeof(watched))!=0);
    return httpd_ws_send_frame(r,&frame);
}
static void ws_update(void *arg){
    (void)arg;
    atomic_store(&ws_queued,false);
    if(!atomic_load(&ws_active) || ws_fd<0 || httpd_sess_get_ctx(server,ws_fd)!=&watched ||
       httpd_ws_get_fd_info(server,ws_fd)!=HTTPD_WS_CLIENT_WEBSOCKET)return;
    Live live;Snapshot s=capture(&live);LiveRequest req={.op=WS_NOTIFY};
    if(alpha_live(&req,&s,&live,&watched,live_json,sizeof(live_json))!=200)return;
    httpd_ws_frame_t frame={.final=true,.type=HTTPD_WS_TYPE_TEXT,.payload=(uint8_t*)live_json,.len=req.size};
    if(httpd_ws_send_frame_async(server,ws_fd,&frame)!=ESP_OK){
        atomic_store(&ws_active,false);httpd_sess_trigger_close(server,ws_fd);
    }
}
static void ws_poll(void){
    static int64_t next;
    if(!atomic_load(&ws_active))return;
    int64_t now=esp_timer_get_time();
    if(now<next || atomic_exchange(&ws_queued,true))return;
    next=now+1000000;
    if(httpd_queue_work(server,ws_update,NULL)!=ESP_OK)atomic_store(&ws_queued,false);
}
