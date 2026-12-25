#include <assert.h>
#include <stdio.h>
#include "../src/provision.h"
#define PREVIEW
#include "../src/ui.c"
int main(void){
    assert(setup_due(false,false,false,false,0));
    assert(!setup_due(true,false,false,false,59));
    assert(setup_due(true,false,false,false,60));
    assert(setup_due(true,true,false,false,0));
    assert(!setup_due(true,true,true,false,300));
    assert(!setup_due(true,false,false,true,300));
    uint8_t data[128];
    Profile p={0};
    unsigned tests=0;
    for(int s=0;s<35;s++)for(int l=0;l<66;l++)for(int open=0;open<3;open++){
        memset(data,'b',sizeof(data));
        data[0]=open;data[1]=s;data[2]=l;
        bool ok=s>0 && s<=32 && ((open==1 && !l)||(!open && l>=8&& l<=63));
        assert(unpack_profile(&p,data,3+s+l)==ok);
        assert(!unpack_profile(&p,data,2+s+l));
        assert(!unpack_profile(&p,data,4+s+l));
        if(ok){
            assert(p.len==s && p.passlen==l && p.open==open);
            data[3]=0;assert(!unpack_profile(&p,data,3+s+l));
            data[3]='a';if(l){data[3+s]=0;assert(!unpack_profile(&p,data,3+s+l));}
        }
        tests++;
    }
    printf("PASS no saved profile, recovery window, no repeat setup, USB override and %u packet combinations plus invalid lengths and nulls\n",tests);
    net.setup=1;
    strcpy(net.hotspot,"AlphaLink-ABCD");
    strcpy(net.code,"12345678");
    for(int i=0;i<4;i++)strcpy(net.fingerprint[i],"0123456789ABCDEF");
    for(int k=0;k<49;k++){
        assert(choose_theme(k));
        for(int s=1;s<=5;s++){
            net.setup=s;assert(!tick_ui(1234,true,2500,1234));
            assert(!tick_ui(9999,false,2500,1234));
            if(k==0&&s==1){
                FILE *output=fopen("setup.raw","wb");
                assert(fwrite((const void*)screen(),2,W*H,output)==W*H);
                fclose(output);
            }else screen();
        }
    }
    puts("PASS all 49 themes in 5 provisioning states, ignores touch");
}
