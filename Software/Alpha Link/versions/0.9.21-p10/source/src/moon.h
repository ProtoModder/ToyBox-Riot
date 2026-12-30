#pragma once
#include <stdint.h>
#include <stdbool.h>
#define BRIDGE "192.0.2.10"
#define PANEL "192.0.2.20"
#define MOON_PORT 7125
void moon_start(void);
void moon_link(bool online,bool storage);
void moon_ui(int screen,int theme,int files,int adc,uint32_t draw_us);

bool take_store(void);
bool take_cached_profile(void);
void release_store(void);
