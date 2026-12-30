// HTTP worker owns the storage lease for a query or a bounded fan pulse. The monitor task alone
// writes to UART. Expired requests are dropped, never retried or replayed.
static struct {
    unsigned code, ticket, length;
    uint32_t seq;
    int64_t deadline;
    bool ready;
    char reply[145];
} console_request;
int monitor_console(unsigned code,uint32_t seq,char *out){
    int64_t until=esp_timer_get_time()+(code==106?9500000:2800000);
    portENTER_CRITICAL(&guard);
    unsigned token=++console_request.ticket;
    console_request.code=code;
    console_request.ready=false;
    console_request.seq=seq;
    console_request.deadline=until;
    portEXIT_CRITICAL(&guard);
    for(;;){
        wait_ms(12);
        bool expired=esp_timer_get_time()>=until;
        portENTER_CRITICAL(&guard);
        bool done=console_request.ready;
        unsigned n=done?console_request.length:0;
        if(n)memcpy(out,console_request.reply,n);
        if(expired||done){
            console_request.code=0;
            if(console_request.ticket==token)console_request.ticket++;
        }
        portEXIT_CRITICAL(&guard);
        if(done||expired)return done?(int)n:-1;
    }
}
static int console_poll(void){
    portENTER_CRITICAL(&guard);
    unsigned code=console_request.code,token=console_request.ticket;
    int64_t deadline=console_request.deadline;
    uint32_t seq=console_request.seq;
    console_request.code=0;
    portEXIT_CRITICAL(&guard);
    if(!code)return 1;
    JobView v=job_snapshot();
    if(v.phase!=JOB_IDLE || v.seq!=seq || esp_timer_get_time()+1100000>deadline)return 1;
    char frame[145]={0};
    int32_t values[3];
    int r;
    if(code==106){
        // Never depend on the HTTP client to turn the part fan back off.
        // Require a recent heater-off sample and a confirmed OFF before the pulse.
        if(esp_timer_get_time()+8000000>deadline || query(105,values)!=1 ||
           !heater_off(values) || !send_line_mode("M106 S0",true)){
            r=0;
        }else{
            bool on=send_line_mode("M106 S255",true);
            if(on)wait_ms(3000);
            bool off=send_line_mode("M106 S0",true);
            if(!off)off=send_line_mode("M107",true);
            if(!off){
                static const char stop[]="\nM106 S0\nM107\n";
                uart_write_bytes(port,stop,sizeof(stop)-1);
                uart_wait_tx_done(port,pdMS_TO_TICKS(100));
            }
            strcpy(frame,on?(off?"M106 S255 ok / fan off ok":"M106 S255 ok / fan off unconfirmed"):
                            (off?"M106 S255 unconfirmed / fan off ok":"fan commands unconfirmed"));
            r=1;
        }
    }else r=exchange_query(code,values,deadline,frame);
    unsigned len=r==1?strlen(frame):0;
    portENTER_CRITICAL(&guard);
    if(console_request.ticket==token){
        if(len)memcpy(console_request.reply,frame,len);
        console_request.length=len;
        console_request.ready=true;
    }
    portEXIT_CRITICAL(&guard);
    return r;
}
