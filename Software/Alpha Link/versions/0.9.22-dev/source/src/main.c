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
#include "build_id.h"
#include "esp_timer.h"
#include "freertos/queue.h"

#include "moon.h"
#include "setup.h"
#include "card.h"
#include "nvs.h"
#include "freertos/semphr.h"
#include <stddef.h>
typedef struct {int page,taps,hits,custom,bus,step,saved,index;char file[17];int total;char first[17];int theme,local;} Stats;
static QueueHandle_t updates,telemetry;
static SemaphoreHandle_t gate;
static Catalog incoming;
static Stats source;
static bool fresh;
static bool nvs_ready;
#define THEME_STRING_INNER(x) #x
#define THEME_STRING(x) THEME_STRING_INNER(x)
#include "discovery.h"
static const char pattern[]="GET /alpha-link/v2 HTTP/1.1\r\nHost: %s"
     "\r\nUser-Agent: AlphaLink/1\r\nX-Alpha-UI: %d,%d,%d,%d,%d,%d,%d\r\nX-Alpha-Page: %d\r\nX-Alpha-File: %s\r\nX-Alpha-Seen: %d,%s\r\nX-Alpha-Theme: %d\r\nX-Alpha-Skins: " THEME_STRING(ALPHA_THEME_COUNT) "\r\nX-Alpha-Version: 0.9.22-dev\r\nX-Alpha-View: %d\r\nX-Alpha-Monitor: %d\r\nX-Alpha-Build: %s\r\nConnection: close\r\n\r\n";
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
static bool check_bridge(bool *store) {
    // Only one producer. It owns the staging area until the UI takes the
    // published frame. Never hold the display mutex during a network read.
    if(xSemaphoreTake(gate,pdMS_TO_TICKS(40))!=pdTRUE)return false;
    bool pending=fresh;
    xSemaphoreGive(gate);
    if(pending)return false;
    Stats s={0};
    xQueuePeek(telemetry,&s,0);
    char request[448],build[9],host[16];
    if(!bridge_ip(host))return false;
    alpha_build_id(build);
    int len=snprintf(request,sizeof(request),pattern,host,s.page==PRINT_STATUS?HOME:s.page,s.taps,s.hits,s.custom,s.bus,s.step,s.saved,s.index,s.file,s.total,s.first,s.theme,s.local,s.page==PRINT_STATUS,build);
    if(len<=0 || len>=(int)sizeof(request))return false;
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0) return false;
    const struct timeval limit={.tv_sec=3};
    const struct sockaddr_in peer={
        .sin_family=AF_INET,.sin_port=htons(BRIDGE_PORT),
        .sin_addr={.s_addr=paired_addr()}
    };
    bool ok=false;
    static char header[768];
    size_t used=0, got=0;
    int64_t deadline=esp_timer_get_time()+4000000;
    if(setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof(limit)) ||
       setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof(limit)) ||
       connect(fd,(const struct sockaddr*)&peer,sizeof(peer)) ||
       send(fd,request,len,0)!=len) goto done;
    for(;;){
        if(used==sizeof(header)-1 || esp_timer_get_time()>=deadline)goto done;
        int n=recv(fd,header+used,sizeof(header)-1-used,0);
        if(n<=0)goto done;
        used+=n;
        header[used]=0;
        char *end=strstr(header,"\r\n\r\n");
        if(!end)continue;
        if(strncmp(header,"HTTP/1.1 200 ",13))goto done;
        *end=0;
        *store=strstr(header,"\r\nX-Alpha-Store: 1")!=NULL;
        got=used-((end+4)-header);
        memcpy(&incoming,end+4,got);
        break;
    }
    size_t need=432;
    for(;;){
        if(got>=12 && incoming.thumb)need=sizeof(Catalog);
        if(got>=need)break;
        if(esp_timer_get_time()>=deadline)goto done;
        int n=recv(fd,(char*)&incoming+got,need-got,0);
        if(n<=0)goto done;
        got+=n;
    }
    if(got!=need || !valid_reply(&incoming,need,&s))goto done;
    if(xSemaphoreTake(gate,pdMS_TO_TICKS(100))==pdTRUE){
        source=s;fresh=true;ok=true;
        xSemaphoreGive(gate);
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
    wifi_select_saved();
    return esp_wifi_start();
}

static void worker(void *unused){
    esp_netif_t *netif=NULL;
    Net n={.state=JOIN};
    if(start_wifi(&netif)!=ESP_OK){
        n.state=FAIL;xQueueOverwrite(updates,&n);for(;;)vTaskDelay(portMAX_DELAY);
    }
    wifi_boot_setup(netif,updates);
    int64_t recovery=esp_timer_get_time()+60000000LL;
    while(1) {
        esp_netif_ip_info_t ip={0};
        if(esp_netif_get_ip_info(netif,&ip)!=ESP_OK||!ip.ip.addr||!esp_netif_is_netif_up(netif)){
            atomic_store(&bridge_ipv4,0);n.bridge[0]=0;
            moon_link(false,false);n.state=JOIN;n.ip[0]=0;n.signal=0;
            xQueueOverwrite(updates,&n);
            if(recovery && esp_timer_get_time()>=recovery && job_snapshot().phase==JOB_IDLE){
                recovery=0;
                wifi_unreachable_setup(netif,updates);
            }
            esp_wifi_connect();
            delay_ms(5000);
            continue;
        }
        recovery=0;
        snprintf(n.ip,sizeof(n.ip),IPSTR,IP2STR(&ip.ip));
        wifi_ap_record_t info={0};
        n.signal=esp_wifi_sta_get_ap_info(&info)==ESP_OK?info.rssi:0;
        bool store=false;
        if(panel_ipv4!=ip.ip.addr || !paired_addr() || n.state!=ONLINE) (void)find_bridge(&ip,&n);
        if(!bridge_ip(n.bridge))n.bridge[0]=0;
        if(n.bridge[0] && check_bridge(&store)){n.state=ONLINE;n.checks=(n.checks+1)%1000000;}
        else n.state=OFFLINE;
        moon_link(n.state==ONLINE,store);
        if(paired_addr())moon_start();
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
    card_init();
    macro_mount();
    job_init();
    monitor_start();
    CardStatus store=card_status();
    sdConnected=store.state==SD_READY;
    sdFree=store.free/1048576;
    printf("Alpha Moon | SD %u | %u KiB free\n", (unsigned)store.state, (unsigned)(store.free/1024));
    gate=xSemaphoreCreateMutex();
    updates=xQueueCreate(1,sizeof(Net));telemetry=xQueueCreate(1,sizeof(Stats));
    TaskHandle_t background=NULL;
    if(!gate||!updates||!telemetry||xTaskCreate(worker,"link",14336,NULL,3,&background)!=pdPASS){
        printf("Alpha Moon | INIT ERROR\n");return;
    }
    // Pinning is selected by sdkconfig.defaults. Let short display redraws
    // preempt file forwarding on CPU1. Wi-Fi and its ISR stay on CPU0.
    vTaskPrioritySet(NULL,6);
    printf("Alpha Moon | READY | touch start only\n");
    uint32_t last=0,revision=0;
    bool local=false;
    bool notify=false;
    int bus=0,lastBus=-1;
    int valid=0, polls=0;
    for(;;){
        int a=0,b=0;
        bool down=panel_read(&a,&b,&bus);
        polls++;valid+=bus;
        if(polls==40){
            int v=valid>20;
            if(v!=lastBus)printf("Alpha Moon | ADC %d\n",v);
            lastBus=v;valid=polls=0;
        }
        uint32_t now=(uint32_t)(esp_timer_get_time()/1000);
        bool dirty=tick_ui(now,down,a,b);
        if(ui.pending){ui.pending=0;ui.saved=save_calibration();dirty=true;}
        CardStatus cs=card_status();
        sdConnected=cs.state==SD_READY;sdFree=cs.free/1048576;
        bool chosen=using_card();
        if(chosen&&(revision!=cs.generation||dirty||!local)){
            card_page(&catalog,ui.index,ui.file);
            ui.index=catalog.index;
            if(ui.screen==DETAIL&&!catalog.detail){ui.screen=FILES;ui.file[0]=0;}
            dirty=true;revision=cs.generation;
        }
        if(!chosen&&local){memset(&catalog,0,sizeof(catalog));ui.index=0;ui.file[0]=0;dirty=true;}
        local=chosen;
        Stats s={ui.screen,ui.taps,ui.hits,ui.custom,lastBus>0,ui.step,ui.saved,ui.index,{0},catalog.total,{0},themeId,local};
        if(catalog.total)memcpy(s.first,catalog.row[0].id,16);
        if(!local)memcpy(s.file,ui.file,sizeof(s.file));
        xQueueOverwrite(telemetry,&s);
        if(dirty)notify=true;
        if(notify && now-last>350){
            xTaskNotifyGive(background);
            last=now;notify=false;
        }
        Net n;
        if(xQueueReceive(updates,&n,0)==pdTRUE){
            if(n.setup||net.setup)dirty=true;
            if(n.state!=net.state){
                printf("Alpha Moon | NET %d | touch start only\n",n.state);
                if(ui.screen==HOME||ui.screen==PRINT_STATUS||ui.screen==FILES||ui.screen==DETAIL)dirty=true;
            }
            if(ui.screen==NETWORK)dirty=true;
            net=n;
            if(n.state==ONLINE && xSemaphoreTake(gate,pdMS_TO_TICKS(50))==pdTRUE){
                if(fresh && (local || (source.index==ui.index && !strcmp(source.file,ui.file)))){
                    if(!local && (ui.screen==HOME || ui.screen==PRINT_STATUS) && incoming.total!=catalog.total)dirty=true;
                    if(!local && (ui.screen==FILES||ui.screen==DETAIL) &&
                       memcmp(&incoming,&catalog,incoming.thumb?sizeof(Catalog):432))dirty=true;
                    // Only accept an in-range built-in style and its byte complement.
                    int requested=incoming.reserved[0];
                    if(requested!=themeId && incoming.reserved[1]==(255-requested) && choose_theme(requested))dirty=true;
                    if(!local)accept_catalog(&incoming);
                }
                fresh=false;xSemaphoreGive(gate);
            }
        }
        if(ui_readings(monitor_snapshot()))dirty=true;
        if(ui_job(job_snapshot()))dirty=true;
        uint32_t draw=0;
        if(dirty){
            int64_t t=esp_timer_get_time();
            panel_draw();
            draw=(uint32_t)(esp_timer_get_time()-t);
        }
        if(dirty||polls==0)moon_ui(ui.screen,themeId,catalog.total,lastBus>0,draw);
        vTaskDelay(1);
    }
}
