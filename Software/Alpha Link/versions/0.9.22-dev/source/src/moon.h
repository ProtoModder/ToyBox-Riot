#pragma once
#include <stdint.h>
#include <stdbool.h>
uint32_t paired_addr(void);
bool bridge_ip(char out[16]);
bool panel_host_ok(const char *header,int fd);
#define BRIDGE_PORT 18881
#define MOON_PORT 7125
void moon_start(void);
void moon_link(bool online,bool storage);
void moon_ui(int screen,int theme,int files,int adc,uint32_t draw_us);

bool take_store(void);
bool take_cached_profile(void);
void release_store(void);
