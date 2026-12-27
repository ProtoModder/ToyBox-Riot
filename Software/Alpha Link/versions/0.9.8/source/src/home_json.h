#pragma once
#include <stdio.h>
#include "monitor.h"

// Keep UART bytes inert, even for malformed, binary or incomplete replies.
// A negative measurement means this test was not reached or was unavailable.
static size_t home_json(char *dst,size_t cap,const HomeTrace *h){
    int n;
    size_t used=0;
#define HOME_ADD(...) do { \
    n=snprintf(dst+used,cap-used,__VA_ARGS__); \
    if(n<0 || (size_t)n>=cap-used)return 0; \
    used+=(size_t)n; \
} while(0)
    if(!h->result){
        HOME_ADD("{\"result\":null}");
        return used;
    }
    HOME_ADD("{\"result\":{\"command\":\"G28\",\"job_seq\":%u,\"start_ms\":%u,\"elapsed_ms\":%u,"
             "\"decision\":\"%s\",\"written\":%d,\"received\":%u,\"busy\":%u,\"position_ok\":%u,"
             "\"ack_ok\":%u,\"uart_event\":%d,\"pending\":%d,\"idle_rx\":%d,\"idle_tx\":%d,"
             "\"idle_pending\":%d,\"lines\":%u,\"line_ms\":[",
             (unsigned)h->job_seq,(unsigned)h->start_ms,(unsigned)h->elapsed_ms,
             h->result,h->written,(unsigned)h->received,(unsigned)h->busy,(unsigned)h->reported,
             (unsigned)h->acknowledged,h->event,h->pending,h->rx_high,h->tx_high,
             h->idle_pending,(unsigned)h->lines);
    for(unsigned i=0;i<h->lines && i<HOME_LINES;i++)
        HOME_ADD("%s%u",i?",":"",(unsigned)h->line_ms[i]);
    HOME_ADD("],\"truncated\":%s,\"rx_hex\":\"",h->received>HOME_BYTES?"true":"false");
    static const char digits[]="0123456789abcdef";
    for(unsigned i=0;i<h->received && i<HOME_BYTES;i++){
        if(cap-used<3)return 0;
        dst[used++]=digits[h->raw[i]>>4];
        dst[used++]=digits[h->raw[i]&15];
    }
    HOME_ADD("\"}}");
#undef HOME_ADD
    return used;
}
