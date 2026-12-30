#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_http_server.h"
#include "ui.h"
enum {SD_INIT, SD_OFF, SD_READY, SD_FAULT};
enum {MAX_JOBS=64};
typedef struct {uint32_t size,modified,layers;char name[192];} Entry;
typedef struct {uint32_t state,free,limit,count,generation;} CardStatus;
typedef bool (*PrintSink)(void *context,const char *prefix,const char *json);
void card_checkpoint(const JobView *job,uint32_t completed);
void card_record_print(const JobView *job);
bool card_prints(PrintSink sink,void *context);
void card_init(void);
CardStatus card_status(void);
bool card_lookup(const char *name,Entry *out);
bool card_entry(unsigned index,Entry *out);
bool card_filename(const char *id,char out[192]);
void card_page(Catalog *dest,unsigned page,const char *id);
unsigned card_upload(httpd_req_t *req,const char *mime,Entry *entry,uint8_t *scratch);
unsigned card_download(httpd_req_t *req,const char *name,uint8_t *scratch);
unsigned card_remove(const char *name);

void card_forget_check(void);
bool card_scan(const char *id,JobView *v);

bool card_is_plan(const char *id);
bool plan_open(const char *id);
int plan_line(char *line,unsigned cap);
bool plan_close(void);
