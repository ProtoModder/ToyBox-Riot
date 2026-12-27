#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

// Length-prefixed UTF-8 SSID and WPA personal passphrase. No form decoding,
// zero-length password is only valid for an explicitly selected open network.
typedef struct {
    uint8_t version, len, passlen, open;
    uint8_t ssid[32], password[64];
} Profile;

static inline bool profile_valid(const Profile *p){
    if(p->version!=1 || !p->len || p->len>32 || p->open>1)return false;
    if(p->open ? p->passlen!=0 : (p->passlen<8 || p->passlen>63))return false;
    for(unsigned i=0;i<32;i++)
        if(i<p->len ? (p->ssid[i]<32 || p->ssid[i]==127) : p->ssid[i]!=0)return false;
    for(unsigned i=0;i<64;i++)
        if(i<p->passlen ? (p->password[i]<32 || p->password[i]>126) : p->password[i]!=0)return false;
    return true;
}
static inline bool unpack_profile(Profile *p,const uint8_t *b,size_t n){
    if(n<4 || n>98 || b[0]>1 || !b[1] || b[1]>32 || b[2]>63 || 3u+b[1]+b[2]!=n)return false;
    memset(p,0,sizeof(*p));
    p->version=1;p->open=b[0];p->len=b[1];p->passlen=b[2];
    memcpy(p->ssid,b+3,p->len);
    memcpy(p->password,b+3+p->len,p->passlen);
    return profile_valid(p);
}
static inline bool setup_due(bool saved,bool requested,bool tried,bool online,uint32_t wait_seconds){
    return !tried && !online && (requested || !saved || wait_seconds>=60);
}
