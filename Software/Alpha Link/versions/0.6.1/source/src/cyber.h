#include "sprites.h"
// Pixel art occupies a fixed region. LCD and WASM preview share this rasterizer.
static void cyber_motif(int id){
    if(base>=56||id<25||id>48)return;
    for(int j=base;j<min(56,base+BAND);j++){
        int start=(j-base)*W+160;
        for(int i=0;i<160;i++)pixels[start+i]=neon[id-25][scenes[id-25][160*j+i]];
    }
}
static void cut_key(int x,int y,int w,int h,int cut,Color c){
    for(int j=max(y,base);j<min(y+h,base+BAND);j++){
        int l=max(0,cut-j+y),r=max(0,cut+j-y-h+1);
        box(x+l,j,w-l-r,1,0,c);
    }
}
static void bars(int x,int y,int w,int h,Color c,int k){
    for(int i=0;i<w;){
        int t=1+((i*i+k*7+i*3)%4);
        box(x+i,y,min(t,w-i),h,0,c);i+=t+1+(i+k)%3;
    }
}
static void brackets(int x,int y,int w,int h,Color c){
    for(int i=0;i<2;i++)for(int j=0;j<2;j++){
        int a=x+i*(w-1),b=y+j*(h-1);
        line(a,b,a+9-18*i,b,c);line(a,b,a,b+7-14*j,c);
    }
}
static void cyber_home(void){
    const char *tags[]={"Starting","Joining","Online","Offline","Wi-Fi error"};
    int f=(themeId-25)/4,v=(themeId-25)%4;
    Color pop=palette[themeId].d;
    bool ok=net.state==ONLINE;
    Color status=ok?mint:amber;
    cyber_motif(themeId);
    if(f==0||f==4){
        label_pixels(14,14,"ALPHA LINK",pop);label_pixels(12,12,"ALPHA LINK",f?ice:mint);
    }else if(f==1){
        stripes(9,11,3,mint);label(38,24,"Alpha Link",2,white);
    }else if(f==2){
        box(11,8,4,20,0,ice);label(21,25,"ALPHA LINK",2,mint);
    }else if(f==3){
        label(10,26,"> ALPHA LINK",2,mint);box(150,11,6,16,0,mint);
    }else{
        cut_key(9,6,142,25,6,mint);mid(80,25,"ALPHA LINK",1,ink);
    }
    box(13,38,6,6,f==2?3:0,status);
    label(24,46,tags[net.state],0,status);
    right(146,46,num(themeId),0,dim);label(102,46,"//",0,ice);
    box(0,56,W,1,0,blend(ink,mint,7));
    box(0,57,W,23,0,blend(ink,amber,1));
    mid(160,74,"USB bench   /   Printing disabled",0,amber);
    if(f%2){stripes(8,64,3,amber);stripes(285,64,3,amber);}
    else{bars(10,64,25,9,amber,themeId);bars(284,64,25,9,amber,themeId);}
    for(int i=0;i<4;i++){
        int x=9+155*(i%2),y=86+75*(i/2);
        Color c=(i==0||i==3)?mint:ice;
        Color shade=blend(tile,c,2);
        const char *count=i==0&&ok?num(catalog.total):"";
        if(f==0){
            cut_key(x,y,147,69,11,c);
            cut_key(x+1,y+1,145,67,10,tile);
            for(int j=0;j<3;j++)line(x+3,y+64-4*j,x+27+6*j,y+64-4*j,shade);
            box(x+10,y+6,43,2,0,c);icon(i,x+23,y+24,c,tile);
            right(x+115,y+28,count,1,c);chev(x+126,y+22,1,c);
            if(i)bars(x+83,y+18,31,9,dim,i+v);
            label(x+12,y+56,keys[i],1,white);
        }else if(f==1){
            cut_key(x,y,147,69,12,tile);cut_key(x+1,y+1,42,67,11,c);
            icon(i,x+21,y+33,ink,c);
            label(x+50,y+27,keys[i],1,white);
            right(x+132,y+53,count,1,c);
            stripes(x+50,y+43,i?6+v:3,c);
            line(x+44,y+67,x+133,y+67,c);
        }else if(f==2){
            box(x,y,147,69,1,tile);brackets(x,y,147,69,c);
            for(int j=0;j<3;j++){int a=x+23+j*5;
                line(a,y+24,a+7,y+24,shade);line(x+146-a+x,y+24,x+139-a+x,y+24,shade);}
            disc(x+73,y+22,17,shade);icon(i,x+73,y+22,c,shade);
            right(x+136,y+45,count,0,c);
            mid(x+73,y+58,caps[i],1,white);
        }else if(f==3){
            box(x,y,147,69,0,tile);
            for(int j=3;j<67;j+=4)line(x,y+j,x+146,y+j,blend(tile,ink,4));
            box(x,y,147,2,0,c);
            label(x+10,y+22,indices[i],0,c);icon(i,x+121,y+18,c,tile);
            label(x+10,y+51,">",0,c);label(x+24,y+51,caps[i],1,white);
            right(x+86,y+23,count,0,c);
            box(x+10,y+60,7+i*10,2,0,c);
        }else if(f==4){
            box(x,y,147,69,15,blend(ink,c,4));box(x+2,y+2,143,65,13,c);box(x+3,y+3,141,63,12,tile);
            icon(i,x+27,y+23,c,tile);
            for(int j=0;j<8;j++){int h=3+(j*j+i+v*3)%13;box(x+80+j*6,y+31-h,3,h,0,j%3?c:pop);}
            label(x+15,y+54,keys[i],1,white);right(x+128,y+54,count,1,c);
        }else{
            cut_key(x,y,147,69,9,tile);
            cut_key(x,y,147,26,7,i==0?c:shade);icon(i,x+22,y+13,i?c:ink,i?shade:c);
            right(x+132,y+18,i?indices[i]:count,0,i?c:ink);
            label(x+10,y+54,caps[i],1,white);
            box(x,y+66,56,2,0,c);box(x+59,y+66,11,2,0,c);
            if(i!=2)chev(x+124,y+48,1,c);
        }
    }
}
