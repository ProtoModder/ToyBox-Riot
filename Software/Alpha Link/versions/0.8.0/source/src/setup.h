#pragma once
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
// Only the boot-time worker calls these. The file listener starts afterwards.
void wifi_select_saved(void);
void wifi_boot_setup(esp_netif_t *station, QueueHandle_t updates);
void wifi_unreachable_setup(esp_netif_t *station, QueueHandle_t updates);
