#pragma once
#include <stdio.h>
#ifdef ESP_PLATFORM
#include "esp_app_desc.h"
#endif
// Stable across boots. Same first four bytes as the ELF digest in the app descriptor.
static inline void alpha_build_id(char out[9]){
#ifdef ESP_PLATFORM
    const uint8_t *id=esp_app_get_description()->app_elf_sha256;
    snprintf(out,9,"%02x%02x%02x%02x",id[0],id[1],id[2],id[3]);
#else
    snprintf(out,9,"preview");
#endif
}
