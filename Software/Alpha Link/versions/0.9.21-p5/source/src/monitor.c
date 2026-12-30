// UART1 has one owner for telemetry, confirmed jobs and idle motor release.
// Verify each SD block before parsing it.
#include "monitor.h"
#include "native_job.h"
#include "card.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"
#include <stdbool.h>
#include <string.h>

enum { RX=16, TX=17 };
static const uart_port_t port=UART_NUM_1;
static QueueHandle_t events;
static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static PrintView published;
static int64_t published_at;
extern int32_t alpha_monitor_decode(uint32_t code,const uint8_t *data,size_t len,int32_t *out);
static void wait_ms(int ms){ vTaskDelay(pdMS_TO_TICKS(ms)); }
static void publish(PrintView v){
    int64_t now=esp_timer_get_time();
    v.stack=uxTaskGetStackHighWaterMark(NULL);
    portENTER_CRITICAL(&guard);
    published=v;
    published_at=now;
    portEXIT_CRITICAL(&guard);
}
PrintView monitor_snapshot(void){
    portENTER_CRITICAL(&guard);
    PrintView v=published;
    int64_t age=published_at;
    portEXIT_CRITICAL(&guard);
    if((v.state==MON_LIVE || v.state==MON_TEMP) && esp_timer_get_time()-age>=5000000LL){
        v=(PrintView){.state=MON_LOST,.samples=v.samples,.stack=v.stack};
    }
    return v;
}
// Write once per G28 result. Polling the HTTP endpoint never reads the UART.
static HomeTrace last_home;
static int event_fault=-1, last_rx=-1, last_tx=-1, last_pending=-1;
void monitor_homing(HomeTrace *out){
    portENTER_CRITICAL(&guard);
    *out=last_home;
    portEXIT_CRITICAL(&guard);
}
static void save_home(HomeTrace *h){
    size_t count=0;
    h->pending=uart_get_buffered_data_len(port,&count)==ESP_OK?(int)count:-1;
    h->event=event_fault;
    h->rx_high=last_rx;h->tx_high=last_tx;h->idle_pending=last_pending;
    portENTER_CRITICAL(&guard);
    last_home=*h;
    portEXIT_CRITICAL(&guard);
}
static bool idle(void){
    size_t count=0;
    last_rx=gpio_get_level(RX);last_tx=-1;last_pending=-1;
    if(!last_rx)return false;
    last_tx=gpio_get_level(TX);
    if(!last_tx||uart_get_buffered_data_len(port,&count)!=ESP_OK)return false;
    last_pending=(int)count;
    return count==0;
}
static bool clean(void){
    uart_event_t e;
    while(xQueueReceive(events,&e,0)){
        if(e.type!=UART_DATA){event_fault=(int)e.type;return false;}
    }
    return true;
}
static bool connect_uart(void){
    if((REG_READ(GPIO_ENABLE_REG)&((1u<<RX)|(1u<<TX)))!=0) return false;
    if(gpio_set_direction(RX,GPIO_MODE_INPUT)!=ESP_OK ||
       gpio_set_direction(TX,GPIO_MODE_INPUT)!=ESP_OK ||
       gpio_set_pull_mode(RX,GPIO_FLOATING)!=ESP_OK ||
       gpio_set_pull_mode(TX,GPIO_PULLUP_ONLY)!=ESP_OK ||
       gpio_set_drive_capability(TX,GPIO_DRIVE_CAP_0)!=ESP_OK)return false;
    if(uart_set_pin(port,UART_PIN_NO_CHANGE,RX,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE)!=ESP_OK)return false;
    wait_ms(120);
    if(uart_flush_input(port)!=ESP_OK)return false;
    xQueueReset(events);
    for(int i=0;i<30;i++){
        if(!idle())return false;
        vTaskDelay(1);
    }
    if(!clean() || uart_set_pin(port,TX,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE)!=ESP_OK)return false;
    if(gpio_input_enable(TX)!=ESP_OK)return false;
    wait_ms(50);
    return idle()&&clean()&&!(REG_READ(GPIO_ENABLE_REG)&(1u<<RX));
}
static int exchange_query(unsigned code,int32_t *out,int64_t deadline,char *reply){
    const char *request=NULL;
    switch(code){
        case 27:request="M27\n";break;
        case 115:request="M115\n";break;
        case 114:request="M114\n";break;
        case 119:request="M119\n";break;
        case 105:request="M105\n";break;
        case 31:request="M31\n";break;
        default:return 0;
    }
    size_t len=strlen(request);
    if(!idle() || !clean() || (deadline && esp_timer_get_time()>=deadline) ||
       uart_write_bytes(port,request,len)!=(int)len ||
       uart_wait_tx_done(port,pdMS_TO_TICKS(100))!=ESP_OK)return 0;
    uint8_t frame[145];
    size_t used=0;
    int64_t since=esp_timer_get_time();
    while(esp_timer_get_time()-since<900000 && (!deadline || esp_timer_get_time()<deadline)){
        int got=uart_read_bytes(port,frame+used,sizeof(frame)-1-used,pdMS_TO_TICKS(30));
        if(got<0||!clean())return 0;
        used+=(unsigned)got;
        if(!got && used && frame[used-1]=='\n'){
            if(memchr(frame,0,used))return 0;
            frame[used]=0;
            int r=code==27 ? (!strncmp((char*)frame,"Not SD printing\r\n",17)&&
                ack_only((char*)frame+17)) : alpha_monitor_decode(code,frame,used,out);
            if(r && idle()){
                if(reply && r==1)memcpy(reply,frame,used+1);
                return r;
            }
            // The first line of a multi-line response can arrive on its own.
            frame[used]=0;
            if(!r && code==31 && idle() && !memchr(frame,0,used) &&
               (!strncmp((char*)frame,"echo:Print time: ",17) ||
                !strncmp((char*)frame,"echo:Unknown command",20)) &&
               strstr((char*)frame,"\nok ") && !strstr((char*)frame,"Error:") &&
               !strstr((char*)frame,"!!") && !strstr((char*)frame,"HALT"))return 2;
        }
        if(used==sizeof(frame)-1)break;
    }
    return 0;
}
static int query_until(unsigned code,int32_t *out,int64_t deadline){
    return exchange_query(code,out,deadline,NULL);
}
static int query(unsigned code,int32_t *out){return query_until(code,out,0);}
static uint32_t samples;
#include "stream.h"
#include "tools_run.h"
#include "motor_idle.h"
#include "remote_query.h"
// Wake only the existing UART owner. A notification carries no movement,
// never bypasses the job lease, and cannot replay a completed request.
static TaskHandle_t jog_watcher;
void monitor_wake_jog(void){
    portENTER_CRITICAL(&guard);
    TaskHandle_t task=jog_watcher;
    portEXIT_CRITICAL(&guard);
    if(task)xTaskNotifyGive(task);
}
static void watch(void *unused){
    const uart_config_t config={.baud_rate=250000,.data_bits=UART_DATA_8_BITS,
      .parity=UART_PARITY_DISABLE,.stop_bits=UART_STOP_BITS_1,
      .flow_ctrl=UART_HW_FLOWCTRL_DISABLE,.source_clk=UART_SCLK_APB};
    if(uart_param_config(port,&config)!=ESP_OK ||
       uart_driver_install(port,1024,0,20,&events,0)!=ESP_OK ||
       uart_set_rx_timeout(port,3)!=ESP_OK){
        publish((PrintView){.state=MON_FAULT});vTaskDelete(NULL);return;
    }

    portENTER_CRITICAL(&guard);
    jog_watcher=xTaskGetCurrentTaskHandle();
    portEXIT_CRITICAL(&guard);
    int32_t h[3],clock[3];
    for(;;){
        int r=connect_uart()?query(115,h):0;
        if(r==1){
            TickType_t mark=xTaskGetTickCount();
            while((r=query(105,h))==1){
                r=query(31,clock);
                if(r<=0)break;
                publish((PrintView){.state=r==1?MON_LIVE:MON_TEMP,.temp=h[0],
                       .target=h[1],.drive=h[2],.seconds=r==1?(uint32_t)clock[0]:0,.samples=++samples});
                bool due=job_check_present(r==1 && !clock[0] && tools_idle(h[0],h[1],h[2]));
                JobView j; char id[17];
                if(job_request(&j,id)){
                    if(j.phase==JOB_STOPPING){j.phase=JOB_CANCELLED;j.reason=WHY_OK;job_close(j);}
                    else if(r!=1||clock[0]!=0||j.reason||
                            !heater_off(h)){
                        j.phase=JOB_ERROR;j.reason=WHY_COLD;job_close(j);
                    }else if(is_tool(j.source))run_tool(j);
                    else run_local(j,id);
                    mark=xTaskGetTickCount();
                    // Re-read M105 and M31 now so confirmed moves become
                    // interactive again without waiting another idle cycle.
                    if(j.source==SOURCE_JOG)continue;
                }else if(r==1 && !clock[0] && tools_idle(h[0],h[1],h[2]) && (r=console_poll())<=0){
                    break;
                }else if(due){
                    motor_idle_release();
                    mark=xTaskGetTickCount();
                }
                TickType_t elapsed=xTaskGetTickCount()-mark, interval=pdMS_TO_TICKS(1000);
                ulTaskNotifyTake(pdTRUE,elapsed<interval?interval-elapsed:interval);
                mark=xTaskGetTickCount();
            }
        }
        job_check_present(false);
        JobView lost;char stale[17];
        if(job_request(&lost,stale)){lost.phase=JOB_ERROR;lost.reason=WHY_LOST;job_close(lost);}
        gpio_set_direction(TX,GPIO_MODE_INPUT);
        gpio_set_pull_mode(TX,GPIO_FLOATING);
        publish((PrintView){.state=r<0?MON_FAULT:MON_LOST,.samples=samples});
        wait_ms(3500);
    }
}
void monitor_start(void){
    if(xTaskCreate(watch,"reports",11264,NULL,4,NULL)!=pdPASS)publish((PrintView){.state=MON_FAULT});
}
