#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "monitor.h"
#include "job.h"
bool ui_readings(PrintView v);
enum { HOME, NETWORK, TOUCH, INFO, CAL, FILES, DETAIL, PRINT_STATUS };
enum { START, JOIN, ONLINE, OFFLINE, FAIL };
enum { W=320,H=240,BAND=10,EDGE=80 };
#define ALPHA_THEME_COUNT 50
enum { THEME_RIOT=49 };
typedef struct {int state,signal,checks;char ip[16],bridge[16]; int setup; char hotspot[20],code[9],fingerprint[4][17];} Net;
typedef struct {int screen,taps,hits,custom,step,lastx,lasty,invalid,saved,index,pending;uint32_t limit;char file[17];} Ui;
typedef struct {char id[16],name[72],duration[20],layers[12],filament[20];} Item;
typedef struct {
    char magic[4]; uint16_t total,index; uint8_t detail,thumb,reserved[2];
    Item row[3]; uint16_t tiledata[EDGE*EDGE];
} Catalog;
typedef struct {int x0,y0,dx,dy,swap;} Mapping;
extern Ui ui;
extern Net net;
extern Catalog catalog;
extern Mapping map;
extern uint16_t pixels[W*BAND];
void render(int band);
bool tick_ui(uint32_t ms,bool down,int rawx,int rawy);
bool valid_map(const Mapping *m);
bool apply_map(const Mapping *m);
void accept_catalog(const Catalog *incoming);
extern int themeId;
int choose_theme(int id);

extern int sdConnected,sdFree,laptop;
bool using_card(void);
