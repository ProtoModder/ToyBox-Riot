#pragma once
#include <stdbool.h>
void panel_init(void);
void panel_draw(void);
bool panel_read(int *x,int *y,int *bus);
