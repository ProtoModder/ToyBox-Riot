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
typedef struct {int page,taps,hits,custom,bus,step;} Stats;
static QueueHandle_t updates,telemetry;
static const char pattern[]="GET /alpha-link/v1 HTTP/1.1\r\nHost: " BRIDGE
                           "\r\nUser-Agent: AlphaLink/1\r\nX-Alpha-UI: %d,%d,%d,%d,%d,%d\r\nConnection: close\r\n\r\n";
static void delay_ms(uint32_t ms) {vTaskDelay(pdMS_TO_TICKS(ms));}

static bool check_bridge(void) {
    Stats s={0};
    xQueuePeek(telemetry,&s,0);
    char request[200];
    int len=snprintf(request,sizeof(request),pattern,s.page,s.taps,s.hits,s.custom,s.bus,s.step);
    if(len<=0 || len>=(int)sizeof(request))return false;
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0) return false;
    const struct timeval limit={.tv_sec=3};
    const struct sockaddr_in peer={
        .sin_family=AF_INET,.sin_port=htons(80),
        .sin_addr={.s_addr=inet_addr(BRIDGE)}
    };
    bool ok=false;
    char buf[640];
    size_t used=0;
    if(setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof(limit)) ||
       setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof(limit)) ||
       connect(fd,(const struct sockaddr*)&peer,sizeof(peer)) ||
       send(fd,request,len,0)!=len) goto done;
    for(int k=0;k<6 && used<sizeof(buf)-1;k++){
        int n=recv(fd,buf+used,sizeof(buf)-1-used,0);
        if(n<=0) break;
        used+=n;
        buf[used]='\0';
        if(used>=13 && !strncmp(buf,"HTTP/1.1 200 ",13) &&
           strstr(buf,"\r\n\r\nALPHA-LINK-1\n")){ok=true;break;}
    }
done:
    close(fd);
    return ok;
}

static esp_err_t start_wifi(esp_netif_t **netif) {
    // Never erase the OEM namespace, even if NVS initialization fails.
    esp_err_t e=nvs_flash_init();
    if(e!=ESP_OK) return e;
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
        n.state=FAIL;xQueueOverwrite(updates,&n);vTaskDelete(NULL);return;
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
    panel_init();panel_draw();
    updates=xQueueCreate(1,sizeof(Net));telemetry=xQueueCreate(1,sizeof(Stats));
    TaskHandle_t background=NULL;
    if(!updates||!telemetry||xTaskCreate(worker,"link",6144,NULL,3,&background)!=pdPASS){
        printf("Alpha Touch | INIT ERROR\n");return;
    }
    printf("Alpha Touch | READY | printing disabled\n");
    uint32_t last=0;
    int bus=0,lastBus=-1;
    int valid=0, polls=0;
    for(;;){
        int a=0,b=0;
        bool down=panel_read(&a,&b,&bus);
        polls++;valid+=bus;
        if(polls==40){
            int v=valid>20;
            if(v!=lastBus)printf("Alpha Touch | ADC %d\n",v);
            lastBus=v;valid=polls=0;
        }
        uint32_t now=(uint32_t)(esp_timer_get_time()/1000);
        bool dirty=tick_ui(now,down,a,b);
        Stats s={ui.screen,ui.taps,ui.hits,ui.custom,lastBus>0,ui.step};
        xQueueOverwrite(telemetry,&s);
        if(dirty && now-last>400){
            xTaskNotifyGive(background);
            last=now;
        }
        Net n;
        if(xQueueReceive(updates,&n,0)==pdTRUE){
            if(n.state!=net.state){
                printf("Alpha Touch | NET %d | printing disabled\n",n.state);
                if(ui.screen==HOME)dirty=true;
            }
            if(ui.screen==NETWORK)dirty=true;
            net=n;
        }
        if(dirty)panel_draw();
        vTaskDelay(1);
    }
}
