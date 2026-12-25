#pragma once
#include <stdbool.h>
#include <stdint.h>
enum { HOME, NETWORK, TOUCH, INFO, CAL };
enum { START, JOIN, ONLINE, OFFLINE, FAIL };
enum { W=320,H=240,BAND=10 };
typedef struct {int state,signal,checks;char ip[16];} Net;
typedef struct {int screen,taps,hits,custom,step,lastx,lasty,invalid;uint32_t limit;} Ui;
extern Ui ui;
extern Net net;
extern uint16_t pixels[W*BAND];
void render(int band);
bool tick_ui(uint32_t ms,bool down,int rawx,int rawy);
