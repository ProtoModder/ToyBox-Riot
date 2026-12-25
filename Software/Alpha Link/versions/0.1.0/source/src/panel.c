// 320x240 landscape. Write-only display with separate touch chip deselected.
#include "panel.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"

enum { CS=0, DC=5, SCK=12, MOSI=22, LIGHT=23, TOUCH_CS=32, W=320,H=240 };
static spi_device_handle_t lcd;
static bool ready;
static void wait_ms(int ms){vTaskDelay(pdMS_TO_TICKS(ms));}
static bool write_bytes(int dc,const void *bytes,int count){
    spi_transaction_t tx={.length=count*8,.tx_buffer=bytes};
    gpio_set_level(DC,dc);
    gpio_set_level(CS,0);
    esp_err_t err=spi_device_polling_transmit(lcd,&tx);
    gpio_set_level(CS,1);
    return err==ESP_OK;
}
static bool cmd(uint8_t op,const uint8_t *args,int n){
    return write_bytes(0,&op,1) && (!n || write_bytes(1,args,n));
}
void panel_init(void){
    const int pins[]={CS,DC,LIGHT,TOUCH_CS};
    for(int i=0;i<4;i++){
        gpio_set_level(pins[i],pins[i]!=LIGHT);
        if(gpio_set_direction(pins[i],GPIO_MODE_OUTPUT)!=ESP_OK) return;
    }
    const spi_bus_config_t bus={
        .mosi_io_num=MOSI,.miso_io_num=-1,.sclk_io_num=SCK,
        .quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=2*W
    };
    const spi_device_interface_config_t dev={
        .clock_speed_hz=10000000,.mode=0,.spics_io_num=-1,.queue_size=1
    };
    if(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO)!=ESP_OK) return;
    if(spi_bus_add_device(SPI2_HOST,&dev,&lcd)!=ESP_OK) return;
    // Standard ST7789 software reset, sleep out, normal, RGB565, landscape.
    if(!cmd(0x01,NULL,0)) return;
    wait_ms(160);
    if(!cmd(0x11,NULL,0)) return;
    wait_ms(130);
    if(!cmd(0x13,NULL,0) || !cmd(0x3a,(uint8_t[]){0x55},1) ||
       !cmd(0x36,(uint8_t[]){0xa8},1) || !cmd(0x20,NULL,0) || !cmd(0x29,NULL,0)) return;
    wait_ms(130);
    ready=true;
}
// Original five-column uppercase glyphs, top pixel in the low bit.
static const char symbols[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.";
static const uint8_t font[][5]={
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},{62,81,73,69,62},{0,66,127,64,0},
 {98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},
 {62,73,73,73,50},{1,113,9,5,3},{54,73,73,73,54},{38,73,73,73,62},
 {0,96,96,0,0}
};
static uint16_t line[W];
static void text_row(int y,int top,int scale,const char *s,uint16_t color){
    if(y<top || y>=top+7*scale)return;
    int bit=(y-top)/scale;
    int x=(W-((int)strlen(s)*6-1)*scale)/2;
    for(;*s;s++,x+=6*scale){
        const char *g=strchr(symbols,*s);
        if(!g) continue;
        for(int i=0;i<5*scale;i++){
            if(x+i>=0 && x+i<W && (font[g-symbols][i/scale]&(1<<bit)))
                line[x+i]=__builtin_bswap16(color);
        }
    }
}
void panel_status(const char *state,const char *host,bool online){
    if(!ready)return;
    if(!cmd(0x2a,(uint8_t[]){0,0,1,63},4) ||
       !cmd(0x2b,(uint8_t[]){0,0,0,239},4) || !cmd(0x2c,NULL,0))return;
    uint16_t accent=online?0x576f:0xfda6;
    for(int y=0;y<H;y++){
        uint16_t color=y<6?accent:(y>=187?0x11e5:0x0903);
        for(int x=0;x<W;x++)line[x]=__builtin_bswap16(color);
        text_row(y,27,3,"ALPHA LINK",0xffff);
        text_row(y,84,4,state,accent);
        text_row(y,143,2,host,0xb6bb);
        text_row(y,206,2,"PRINTING DISABLED",0xffff);
        if(!write_bytes(1,line,sizeof(line)))return;
    }
    gpio_set_level(LIGHT,1);
}
