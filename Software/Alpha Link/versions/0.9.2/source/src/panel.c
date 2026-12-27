// 320x240 landscape. Display and touch on a single SPI bus.
#include "panel.h"
#include "ui.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"

enum { CS=0, DC=5, SCK=12, MOSI=22, LIGHT=23, TOUCH_CS=32 };
static spi_device_handle_t lcd,touch;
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
        .mosi_io_num=MOSI,.miso_io_num=39,.sclk_io_num=SCK,
        .quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=2*W*BAND
    };
    const spi_device_interface_config_t dev={
        .clock_speed_hz=20000000,.mode=0,.spics_io_num=-1,.queue_size=1
    };
    if(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO)!=ESP_OK) return;
    if(spi_bus_add_device(SPI2_HOST,&dev,&lcd)!=ESP_OK) return;
    // RGB565 words are sent MSB first. MADCTL selects the panel channel
    // order separately. Preserve the landscape MY and MV bits, clear BGR.
    enum { LANDSCAPE_RGB=(1u<<7)|(1u<<5) };
    if(!cmd(0x01,NULL,0)) return;
    wait_ms(160);
    if(!cmd(0x11,NULL,0)) return;
    wait_ms(130);
    if(!cmd(0x13,NULL,0) || !cmd(0x3a,(uint8_t[]){0x55},1) ||
       !cmd(0x36,(uint8_t[]){LANDSCAPE_RGB},1) || !cmd(0x20,NULL,0) || !cmd(0x29,NULL,0)) return;
    wait_ms(130);
    const spi_device_interface_config_t pen={
        .clock_speed_hz=2000000,.mode=0,.spics_io_num=-1,.queue_size=1
    };
    if(spi_bus_add_device(SPI2_HOST,&pen,&touch)!=ESP_OK)touch=NULL;
    ready=true;
}
void panel_draw(void){
    if(!ready)return;
    if(!cmd(0x2a,(uint8_t[]){0,0,1,63},4) ||
       !cmd(0x2b,(uint8_t[]){0,0,0,239},4) || !cmd(0x2c,NULL,0))return;
    for(int y=0;y<H;y+=BAND){
        render(y);
        for(int i=0;i<W*BAND;i++)pixels[i]=__builtin_bswap16(pixels[i]);
        if(!write_bytes(1,pixels,2*W*BAND))return;
    }
    gpio_set_level(LIGHT,1);
}
static int sample(const uint8_t *buf,int pos){
    int offset=2*pos+1;
    return ((buf[offset]<<8 | buf[offset+1])>>3)&4095;
}
static int median(const uint8_t *buf,int start){
    int a=sample(buf,start),b=sample(buf,start+1),c=sample(buf,start+2);
    if(a>b){int t=a;a=b;b=t;}
    return c<a?a:c>b?b:c;
}
// Single full-duplex ADC burst. Discard settling samples after each channel change.
bool panel_read(int *x,int *y,int *bus){
    if(!touch){*bus=0;return false;}
    static uint8_t tx[32] __attribute__((aligned(4)))={
        0xb1,0,0xb1,0,0xc1,0,0xc1,0,
        0xd1,0,0xd1,0,0xd1,0,0xd1,0,0xd1,0,
        0x91,0,0x91,0,0x91,0,0x91,0,0x91,0,
        0xd0,0,0,0
    };
    static uint8_t rx[32] __attribute__((aligned(4)));
    spi_transaction_t t={.length=sizeof(tx)*8,.tx_buffer=tx,.rx_buffer=rx};
    gpio_set_level(CS,1);
    gpio_set_level(TOUCH_CS,0);
    esp_err_t e=spi_device_polling_transmit(touch,&t);
    gpio_set_level(TOUCH_CS,1);
    if(e!=ESP_OK){*bus=0;return false;}
    int z1=sample(rx,1),z2=sample(rx,3);
    *bus=(z1!=z2);
    if(!*bus||z1<20||z1>=4095||z2<z1||4095+z1-z2<280)return false;
    *x=median(rx,6);*y=median(rx,11);
    return *x>10&&*x<4085&&*y>10&&*y<4085;
}
