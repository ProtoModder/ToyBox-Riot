#pragma once
// One transfer worker. A read-only G-code download uses its own file
// handle and buffer. It may coexist with a selection of a cached mesh.
// Neither owner can release the other. All other work remains exclusive.
enum { STORE_JOB=1, STORE_HTTP=2, STORE_DOWNLOAD=4 };
static portMUX_TYPE store_guard=portMUX_INITIALIZER_UNLOCKED;
static unsigned store_owners;
static bool store_acquire(unsigned owner,bool cached){
    portENTER_CRITICAL(&store_guard);
    bool ok=!store_owners || (cached && owner==STORE_JOB && store_owners==STORE_DOWNLOAD);
    if(ok)store_owners|=owner;
    portEXIT_CRITICAL(&store_guard);
    return ok;
}
static void store_release(unsigned owners){
    portENTER_CRITICAL(&store_guard);
    store_owners&=~owners;
    portEXIT_CRITICAL(&store_guard);
}
static bool store_busy(void){
    portENTER_CRITICAL(&store_guard);
    bool owned=store_owners!=0;
    portEXIT_CRITICAL(&store_guard);
    return owned;
}
bool take_store(void){return store_acquire(STORE_JOB,false);}
bool take_cached_profile(void){return store_acquire(STORE_JOB,true);}
void release_store(void){store_release(STORE_JOB);}
static bool take_transfer(bool download){return store_acquire(download?STORE_DOWNLOAD:STORE_HTTP,false);}
static void release_transfer(void){store_release(STORE_DOWNLOAD|STORE_HTTP);}
