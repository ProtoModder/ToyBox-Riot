#pragma once
#include "job.h"
#include <string.h>

// Validate a complete Marlin acknowledgment, including the planner fields.
static bool take_decimal(const char **p,uint32_t *out){
    uint32_t v=0;
    if(**p<'0'||**p>'9')return false;
    do{
        unsigned d=*(*p)++-'0';
        if(v>(UINT32_MAX-d)/10)return false;
        v=v*10+d;
    }while(**p>='0' && **p<='9');
    *out=v;return true;
}
static bool ack_only(const char *p){
    if(*p++!='o'||*p++!='k')return false;
    if(*p==' '){
        uint32_t n,b;
        if(strncmp(p," P",2))return false;
        p+=2;if(!take_decimal(&p,&n)||n>255||strncmp(p," B",2))return false;
        p+=2;if(!take_decimal(&p,&b)||b>255)return false;
    }
    return !strcmp(p,"\r\n")||!strcmp(p,"\n");
}
