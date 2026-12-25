#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define PREVIEW
#undef min
#undef max
#include "../src/ui.c"
static void click(int x,int y){
 static uint32_t ms=600;
 int ry=map.x0+(x*map.dx+318)/319,rx=map.y0+(y*map.dy+238)/239;
 tick_ui(ms,1,rx,ry);tick_ui(ms+12,1,rx,ry);tick_ui(ms+30,0,0,0);assert(tick_ui(ms+50,0,0,0));
 ms+=100;
}
static void dump(const char *name){
 FILE *fp=fopen(name,"wb");assert(fp);
 assert(fwrite((const void*)screen(),2,W*H,fp)==W*H);fclose(fp);
}
int main(int argc,char **argv){
 preview();sdConnected=1;sdFree=118;
 if(argc==5){
    choose_theme(atoi(argv[1]));
    for(int i=1;i<=60;i++){
       int t;
       if(scanf("%d",&t)!=1)break;
       ui_readings((PrintView){MON_LIVE,t,atoi(argv[2]),atoi(argv[3]),i,0});
    }
    dump(argv[4]);return 0;
 }
 assert(page()==PRINT_STATUS);
 for(int k=0;k<49;k++){
  choose_theme(k);ui.screen=PRINT_STATUS;online(1);
  ui_readings((PrintView){.state=MON_LOST});assert(!trend_count);screen();
  if(k==39)dump("offline.raw");
  for(int i=1;i<=61;i++)ui_readings((PrintView){MON_LIVE,1848+i%3*16,0,0,i,0});
  assert(trend_count==60);screen();
  if(k==39)dump("status.raw");if(k==0)dump("classic.raw");
  for(int i=62;i<125;i++)ui_readings((PrintView){MON_LIVE,i<102?1800+(i-62)*463:20100+i%4*7,20500,3910,i,0});
  screen();if(k==39)dump("test.raw");
  ui_readings((PrintView){.state=MON_FAULT});assert(trend_count==0);screen();
  ui_readings((PrintView){MON_TEMP,20523,20500,0,125,0});screen();
  ui_readings((PrintView){MON_LIVE,-9999,99999,3599999,126,0});screen();
  if(k==39)dump("max.raw");
  click(76,206);assert(page()==HOME);screen();
  if(k==39)dump("menu.raw");
  click(126,69);assert(page()==PRINT_STATUS);click(225,211);assert(page()==FILES);screen();
  click(26,20);assert(page()==HOME);
  click(249,122);assert(page()==NETWORK);click(30,23);assert(page()==HOME);
  click(81,179);assert(page()==INFO);click(26,20);assert(page()==HOME);
  click(217,175);assert(page()==TOUCH);click(26,20);assert(page()==HOME);
  click(80,124);assert(page()==FILES);click(26,20);assert(page()==HOME);
 }
 char s[18];duration_label(s,0);assert(!strcmp(s,"00:00:00"));duration_label(s,3723);assert(!strcmp(s,"01:02:03"));
 duration_label(s,3599999);assert(!strcmp(s,"999:59:59"));duration_label(s,3600000);assert(!strcmp(s,"999h+"));
 temperature_label(s,1875);assert(!strcmp(s,"18.8"));
 puts("PASS 49 themes, tap navigation, idle, active fixture, bounds, missing clock, stale history, disconnected, fault, numeric formatting.");
 return 0;
}
