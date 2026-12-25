// Alpha Link. Outbound status only. No HTTP commands, OTA, storage writes
// at application level, SD access, motion UART, heater, motors or touch input.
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

#define BRIDGE "192.0.2.10"
static const char request[]="GET /alpha-link/v1 HTTP/1.1\r\nHost: " BRIDGE
                           "\r\nUser-Agent: AlphaLink/1\r\nConnection: close\r\n\r\n";
static void delay_ms(uint32_t ms) {vTaskDelay(pdMS_TO_TICKS(ms));}

static bool check_bridge(void) {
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
       send(fd,request,sizeof(request)-1,0)!=(ssize_t)(sizeof(request)-1)) goto done;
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

static void show(const char *state,bool online){
    static const char *last;
    if(last!=state){
        printf("Alpha Link v1 | %s | printing disabled\n",state);
        fflush(stdout);
        panel_status(state,BRIDGE,online);
        last=state;
    }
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

void app_main(void){
    esp_log_level_set("*",ESP_LOG_NONE);
    panel_init();
    show("STARTING",false);
    esp_netif_t *netif=NULL;
    if(start_wifi(&netif)!=ESP_OK){show("WIFI ERROR",false);return;}
    while(1) {
        esp_netif_ip_info_t ip={0};
        if(esp_netif_get_ip_info(netif,&ip)!=ESP_OK || !ip.ip.addr ||
           !esp_netif_is_netif_up(netif)) {
            show("JOINING WIFI",false);
            esp_wifi_connect();
            delay_ms(8000);
            continue;
        }
        if(check_bridge()) show("LINK OK",true);
        else show("NO SERVER",false);
        delay_ms(5000);
    }
}
