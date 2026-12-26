#include <stdio.h>
#include <assert.h>
#include <string.h>
#define PREVIEW
#include "../src/ui.c"
static void click(int x,int y){
 static uint32_t clock_ms=600;
 int ry=map.x0+(x*map.dx+318)/319,rx=map.y0+(y*map.dy+238)/239;
 tick_ui(clock_ms,1,rx,ry);tick_ui(clock_ms+12,1,rx,ry);
 tick_ui(clock_ms+30,0,0,0);assert(tick_ui(clock_ms+50,0,0,0));
 clock_ms+=100;
}
static void dump(const char *name){
 FILE *fp=fopen(name,"wb");assert(fp);
 assert(fwrite((const void*)screen(),2,W*H,fp)==W*H);fclose(fp);
}
int main(){
 preview();sdConnected=1;sdFree=118;
 for(int k=0;k<49;k++){
  choose_theme(k);laptop=0;ui.screen=HOME;ui.index=0;online(0);
  catalog.total=2;catalog.index=0;catalog.detail=0;
  strcpy(catalog.row[0].name,"Cable_guide.gcode");
  strcpy(catalog.row[1].name,"Bracket_V2.gcode");
  strcpy(catalog.row[0].duration,"63 KiB");strcpy(catalog.row[0].filament,"SD card");
  memcpy(catalog.row[0].id,"1234abcd5678def0",16);
  click(71,132);assert(page()==FILES&&using_card());screen();
  if(k==0)dump("files.raw");
  click(88,74);assert(page()==DETAIL&&!memcmp(ui.file,catalog.row[0].id,16));
  catalog.detail=1;screen();if(k==0)dump("detail.raw");
  click(21,22);catalog.detail=0;assert(page()==FILES);
  click(201,20);assert(!using_card());screen();
  online(1);if(k==0)dump("laptop.raw");
  click(235,28);assert(using_card());
  click(21,18);assert(page()==HOME);
  click(83,186);assert(page()==INFO);screen();
  if(k==0)dump("info.raw");
 }
 puts("PASS all 49 themes. Compiled display renderer and simulated ADC taps, offline card catalog and details, return, both storage tabs, device info.");
 return 0;
}
