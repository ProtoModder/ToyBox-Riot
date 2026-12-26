// One authenticated fixed-size bank per request. The API has no execution verb.
#include "macros.h"
static bool macro_sync_idle(void){
    PrintView p=monitor_snapshot();
    return job_snapshot().phase==JOB_IDLE && p.state==MON_LIVE && !p.seconds &&
           tools_idle(p.temp,p.target,p.drive);
}
static unsigned macro_transfer(httpd_req_t *r){
    MacroBank bank;
    if(card_status().state!=SD_READY)return 503;
    if(r->method==HTTP_POST){
        if(!macro_sync_idle())return 409;
        char base[9],mime[32];
        if(r->content_len!=MACRO_BYTES ||
           httpd_req_get_hdr_value_str(r,"Content-Type",mime,sizeof(mime))!=ESP_OK ||
           strcmp(mime,"application/octet-stream") ||
           httpd_req_get_hdr_value_len(r,"X-Alpha-Base")!=8 ||
           httpd_req_get_hdr_value_str(r,"X-Alpha-Base",base,sizeof(base))!=ESP_OK ||
           strspn(base,"0123456789abcdef")!=8)return 400;
        size_t used=0;
        int64_t end=esp_timer_get_time()+5000000;
        while(used<sizeof bank){
            int n=httpd_req_recv(r,(char*)&bank+used,sizeof(bank)-used);
            if(n<=0 || esp_timer_get_time()>=end)return 400;
            used+=(unsigned)n;
        }
        if(!macro_sync_idle())return 409;
        unsigned error=macro_save(&bank,(uint32_t)strtoul(base,NULL,16));
        if(error)return error;
    }else macro_snapshot(&bank);
    if(!macro_valid(&bank))return 502;
    headers(r,200);
    httpd_resp_set_type(r,"application/octet-stream");
    httpd_resp_send(r,(const char*)&bank,sizeof bank);
    return 0;
}
