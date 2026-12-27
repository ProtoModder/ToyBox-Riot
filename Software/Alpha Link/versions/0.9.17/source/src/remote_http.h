// A read-only query runs on the existing async worker. Actions never wait
// for a UART exchange here and must acquire their own exclusive job lease.
_Static_assert(sizeof(BridgeCommand)==20,"command ABI");
extern unsigned alpha_command(unsigned,const char*,size_t,const char*,size_t,
    const Snapshot*,const Live*,BridgeCommand*);
static unsigned remote_request(httpd_req_t *r,unsigned op){
    char body[48],tag[41];
    if(!r->content_len || r->content_len>sizeof(body))return 400;
    if(httpd_req_get_hdr_value_str(r,"X-Alpha-Job",tag,sizeof(tag))!=ESP_OK)return 409;
    size_t n=0;
    while(n<r->content_len){
        int got=httpd_req_recv(r,body+n,r->content_len-n);
        if(got<=0)return 400;
        n+=got;
    }
    Live l;Snapshot s=capture(&l);
    BridgeCommand cmd={0};
    unsigned status=alpha_command(op,body,n,tag,strlen(tag),&s,&l,&cmd);
    if(status!=200)return status;
    if(op==CONSOLE){
        char answer[145];
        int len=monitor_console(cmd.code,l.seq,answer);
        if(len<=0)return len<0?504:502;
        headers(r,200);
        httpd_resp_set_type(r,"text/plain");
        httpd_resp_send(r,answer,len);
    }else{
        MacroBank bank;
        if(cmd.code==9){
            if(s.sd!=SD_READY)return 503;
            macro_snapshot(&bank);
        }
        uint32_t accepted=0;
        if(!job_bridge(l.seq,l.revision,cmd,cmd.code==9?&bank:NULL,s.monitor.temp,&accepted))return 409;
        // A receipt identifies the job. Only subsequent telemetry can show completion.
        char ack[64];int len=snprintf(ack,sizeof(ack),"{\"result\":{\"accepted\":%lu}}",(unsigned long)accepted);
        headers(r,200);
        httpd_resp_send(r,ack,len);
    }
    return 0;
}
