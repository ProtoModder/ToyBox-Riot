#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "lwip/sockets.h"
#include "panel.h"
#include "ui.h"
#include "esp_timer.h"
#include "freertos/queue.h"

#define BRIDGE "192.0.2.10"
#include "nvs.h"
#include "freertos/semphr.h"
#include <stddef.h>
typedef struct {int page,taps,hits,custom,bus,step,saved,index;char file[17];int total;char first[17];int theme;} Stats;
static QueueHandle_t updates,telemetry;
static SemaphoreHandle_t gate;
static Catalog incoming;
static Stats source;
static bool fresh;
static bool nvs_ready;
static const char pattern[]="GET /alpha-link/v2 HTTP/1.1\r\nHost: " BRIDGE
     "\r\nUser-Agent: AlphaLink/1\r\nX-Alpha-UI: %d,%d,%d,%d,%d,%d,%d\r\nX-Alpha-Page: %d\r\nX-Alpha-File: %s\r\nX-Alpha-Seen: %d,%s\r\nX-Alpha-Theme: %d\r\nX-Alpha-Skins: 49\r\nConnection: close\r\n\r\n";
static void delay_ms(uint32_t ms) {vTaskDelay(pdMS_TO_TICKS(ms));}

typedef struct {uint32_t version;Mapping value;} Record;
static void load_calibration(void){
    nvs_handle_t h;
    if(!nvs_ready || nvs_open("alphaui",NVS_READONLY,&h)!=ESP_OK)return;
    Record rec;
    size_t len=sizeof(rec);
    if(nvs_get_blob(h,"touch_v1",&rec,&len)==ESP_OK && len==sizeof(rec) && rec.version==1)
        apply_map(&rec.value);
    nvs_close(h);
}
static bool save_calibration(void){
    nvs_stats_t st;
    if(!nvs_ready || !valid_map(&map) || nvs_get_stats(NULL,&st)!=ESP_OK || st.free_entries<140)return false;
    nvs_handle_t h;
    if(nvs_open("alphaui",NVS_READWRITE,&h)!=ESP_OK)return false;
    Record rec={1,map},check;
    size_t len=sizeof(check);
    bool ok=nvs_set_blob(h,"touch_v1",&rec,sizeof(rec))==ESP_OK && nvs_commit(h)==ESP_OK &&
            nvs_get_blob(h,"touch_v1",&check,&len)==ESP_OK && len==sizeof(rec) && !memcmp(&rec,&check,len);
    nvs_close(h);
    return ok;
}

_Static_assert(sizeof(Catalog)==13232 && offsetof(Catalog,tiledata)==432,"wire size");
static bool safe_text(const char *p,int n){
    for(int i=0;i<n;i++){if(!p[i])return true;if(p[i]<32 || p[i]>126)return false;}
    return false;
}
static bool valid_reply(const Catalog *c,int size,const Stats *s){
    if(size<432 || memcmp(c->magic,"AL03",4) || c->detail>1 || c->thumb>c->detail ||
       size!=(c->thumb?sizeof(Catalog):432) || c->total>1000 ||
       c->index>(c->total?(c->total-1)/3:0))return false;
    if(c->detail && (!c->total || !s->file[0] || memcmp(s->file,c->row[0].id,16)))return false;
    for(int i=0;i<3 && (c->detail?i==0:c->index*3+i<c->total);i++){
        const Item *p=c->row+i;
        for(int j=0;j<16;j++){
            char ch=p->id[j];
            if(!(ch>='0' && ch<='9') && !(ch>='a' && ch<='f'))return false;
        }
        if(!safe_text(p->name,72)||!safe_text(p->duration,20)||!safe_text(p->layers,12)||!safe_text(p->filament,20))return false;
    }
    return true;
}
static bool check_bridge(void) {
    Stats s={0};
    xQueuePeek(telemetry,&s,0);
    char request[340];
    int len=snprintf(request,sizeof(request),pattern,s.page,s.taps,s.hits,s.custom,s.bus,s.step,s.saved,s.index,s.file,s.total,s.first,s.theme);
    if(len<=0 || len>=(int)sizeof(request))return false;
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0) return false;
    const struct timeval limit={.tv_sec=3};
    const struct sockaddr_in peer={
        .sin_family=AF_INET,.sin_port=htons(80),
        .sin_addr={.s_addr=inet_addr(BRIDGE)}
    };
    bool ok=false;
    static union {uint32_t align;char bytes[sizeof(Catalog)+768];} rx;
    char *buf=rx.bytes;
    size_t used=0,header=0,need=432;
    int64_t deadline=esp_timer_get_time()+4000000;
    if(setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof(limit)) ||
       setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof(limit)) ||
       connect(fd,(const struct sockaddr*)&peer,sizeof(peer)) ||
       send(fd,request,len,0)!=len) goto done;
    while(used<sizeof(rx.bytes)-1 && esp_timer_get_time()<deadline){
        int n=recv(fd,buf+used,sizeof(rx.bytes)-1-used,0);
        if(n<=0)break;
        used+=n;
        buf[used]='\0';
        if(!header){
            char *end=strstr(buf,"\r\n\r\n");
            if(!end){if(used>764)break;continue;}
            header=(end-buf)+4;
            if(header>=768 || strncmp(buf,"HTTP/1.1 200 ",13))break;
        }
        if(used<header+12)continue;
        if(buf[header+9])need=sizeof(Catalog);
        if(used>=header+need){
            memmove(buf,buf+header,need);
            const Catalog *c=(const Catalog*)buf;
            if(used!=header+need || !valid_reply(c,need,&s))break;
            if(xSemaphoreTake(gate,pdMS_TO_TICKS(100))==pdTRUE){
                memcpy(&incoming,c,need);
                source=s;fresh=true;ok=true;
                xSemaphoreGive(gate);
            }
            break;
        }
    }
done:
    close(fd);
    return ok;
}

static esp_err_t start_wifi(esp_netif_t **netif) {
    // Never erase the OEM namespace, even if NVS initialization fails.
    esp_err_t e;
    if(!nvs_ready)return ESP_FAIL;
    if((e=esp_netif_init())!=ESP_OK) return e;
    if((e=esp_event_loop_create_default())!=ESP_OK) return e;
    *netif=esp_netif_create_default_wifi_sta();
    if(!*netif) return ESP_FAIL;
    wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
    if((e=esp_wifi_init(&cfg))!=ESP_OK) return e;
    if((e=esp_wifi_set_storage(WIFI_STORAGE_RAM))!=ESP_OK) return e;
    if((e=esp_wifi_set_mode(WIFI_MODE_STA))!=ESP_OK) return e;
    return esp_wifi_start();
}

static void worker(void *unused){
    esp_netif_t *netif=NULL;
    Net n={.state=JOIN};
    if(start_wifi(&netif)!=ESP_OK){
        n.state=FAIL;xQueueOverwrite(updates,&n);for(;;)vTaskDelay(portMAX_DELAY);
    }
    while(1) {
        esp_netif_ip_info_t ip={0};
        if(esp_netif_get_ip_info(netif,&ip)!=ESP_OK||!ip.ip.addr||!esp_netif_is_netif_up(netif)){
            n.state=JOIN;n.ip[0]=0;n.signal=0;
            xQueueOverwrite(updates,&n);
            esp_wifi_connect();
            delay_ms(5000);
            continue;
        }
        snprintf(n.ip,sizeof(n.ip),IPSTR,IP2STR(&ip.ip));
        wifi_ap_record_t info={0};
        n.signal=esp_wifi_sta_get_ap_info(&info)==ESP_OK?info.rssi:0;
        if(check_bridge()){n.state=ONLINE;n.checks=(n.checks+1)%1000000;}
        else n.state=OFFLINE;
        xQueueOverwrite(updates,&n);
        ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(5000));
        delay_ms(300);
    }
}
void app_main(void){
    esp_log_level_set("*",ESP_LOG_NONE);
    nvs_ready=nvs_flash_init()==ESP_OK;
    load_calibration();
    panel_init();panel_draw();
    gate=xSemaphoreCreateMutex();
    updates=xQueueCreate(1,sizeof(Net));telemetry=xQueueCreate(1,sizeof(Stats));
    TaskHandle_t background=NULL;
    if(!gate||!updates||!telemetry||xTaskCreate(worker,"link",7168,NULL,3,&background)!=pdPASS){
        printf("Alpha Cyber | INIT ERROR\n");return;
    }
    printf("Alpha Cyber | READY | printing disabled\n");
    uint32_t last=0;
    bool notify=false;
    int bus=0,lastBus=-1;
    int valid=0, polls=0;
    for(;;){
        int a=0,b=0;
        bool down=panel_read(&a,&b,&bus);
        polls++;valid+=bus;
        if(polls==40){
            int v=valid>20;
            if(v!=lastBus)printf("Alpha Cyber | ADC %d\n",v);
            lastBus=v;valid=polls=0;
        }
        uint32_t now=(uint32_t)(esp_timer_get_time()/1000);
        bool dirty=tick_ui(now,down,a,b);
        if(ui.pending){ui.pending=0;ui.saved=save_calibration();dirty=true;}
        Stats s={ui.screen,ui.taps,ui.hits,ui.custom,lastBus>0,ui.step,ui.saved,ui.index,{0},catalog.total,{0},themeId};
        if(catalog.total)memcpy(s.first,catalog.row[0].id,16);
        memcpy(s.file,ui.file,sizeof(s.file));
        xQueueOverwrite(telemetry,&s);
        if(dirty)notify=true;
        if(notify && now-last>350){
            xTaskNotifyGive(background);
            last=now;notify=false;
        }
        Net n;
        if(xQueueReceive(updates,&n,0)==pdTRUE){
            if(n.state!=net.state){
                printf("Alpha Cyber | NET %d | printing disabled\n",n.state);
                if(ui.screen==HOME||ui.screen==FILES||ui.screen==DETAIL)dirty=true;
            }
            if(ui.screen==NETWORK)dirty=true;
            net=n;
            if(n.state==ONLINE && xSemaphoreTake(gate,pdMS_TO_TICKS(50))==pdTRUE){
                if(fresh && source.index==ui.index && !strcmp(source.file,ui.file)){
                    if(ui.screen==HOME && incoming.total!=catalog.total)dirty=true;
                    if((ui.screen==FILES||ui.screen==DETAIL) &&
                       memcmp(&incoming,&catalog,incoming.thumb?sizeof(Catalog):432))dirty=true;
                    // Only accept an in-range built-in style and its byte complement.
                    int requested=incoming.reserved[0];
                    if(requested!=themeId && incoming.reserved[1]==(255-requested) && choose_theme(requested))dirty=true;
                    accept_catalog(&incoming);
                }
                fresh=false;xSemaphoreGive(gate);
            }
        }
        if(dirty)panel_draw();
        vTaskDelay(1);
    }
}
