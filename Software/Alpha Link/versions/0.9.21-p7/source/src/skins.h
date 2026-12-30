#include "illustrations.h"
static const char *keys[]={"Files","Motion","Filament","Settings"};
static const char *caps[]={"FILES","MOTION","FILAMENT","SETTINGS"};
static const char *indices[]={"01","02","03","04"};
static void icon(int i,int x,int y,Color c,Color bg){
    if(i==0){
        box(x-11,y-8,10,6,2,c);box(x-11,y-5,23,14,3,c);box(x-9,y-3,19,10,1,bg);
    }else if(i==1){
        stroke(x-10,y,x+10,y,1,c);stroke(x,y-10,x,y+10,1,c);
        for(int d=-1;d<=1;d+=2)for(int a=-1;a<=1;a+=2){
            stroke(x+d*10,y,x+d*7,y+a*3,1,c);
            stroke(x,y+d*10,x+a*3,y+d*7,1,c);
        }
    }else if(i==2){
        ring(x-1,y,10,c,bg);ring(x-1,y,6,c,bg);disc(x-1,y,2,c);
        stroke(x+7,y-6,x+11,y+9,1,c);
    }else{
        for(int k=-1;k<=1;k++){
            stroke(x-10,y+7*k,x+10,y+7*k,1,c);
            disc(x+(k?4:-5),y+7*k,3,c);disc(x+(k?4:-5),y+7*k,1,bg);
        }
    }
}
static void label_pixels(int x,int y,const char *s,Color c){
    static const uint8_t letters[][7]={
      {14,17,17,31,17,17,17},{16,16,16,16,16,16,31},{30,17,17,30,16,16,16},
      {17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{17,25,21,19,17,17,17},
      {17,18,20,24,20,18,17}};
    for(;*s;s++){
        const char *az="ALPHINK";int i=0;while(i<7&&az[i]!=*s)i++;
        if(i==7){x+=7;continue;}
        for(int j=0;j<7;j++)for(int q=0;q<5;q++)
            if(letters[i][j]&(16>>q))box(x+2*q,y+j*2,2,2,0,c);
        x+=14;
    }
}
static void skin_home(void){
    const char *tags[]={"Starting","Joining","Online","Offline","Wi-Fi error"};
    int family=1+(themeId-1)/4,variant=(themeId-1)%4;
    Color accent=palette[themeId].d;
    bool ok=net.state==ONLINE;
    Color status=ok?mint:amber;
    motif(themeId);
    if(family==1){
        box(12,9,4,39,0,mint);label(24,26,"ALPHA LINK",2,white);
    }else if(family==3){
        label_pixels(15,13,"ALPHA LINK",accent);label_pixels(13,11,"ALPHA LINK",white);
    }else if(family==4){
        label(12,29,"Alpha Link",3,white);
    }else if(family==6){
        box(13,9,7,19,2,mint);box(23,9,7,19,2,ice);label(37,26,"Alpha Link",2,white);
    }else{
        label(13,26,"Alpha Link",2,white);
    }
    int left=family==1?24:14;
    disc(left+4,42,3,status);label(left+16,47,tags[net.state],0,status);
    status_strip(55);
    for(int i=0;i<4;i++){
        int x=10+154*(i%2),y=86+75*(i/2);
        Color ac=(i==0||i==3)?mint:ice;
        const char *count=i==0&&ok?num(catalog.total):"";
        if(family==1){
            box(x,y,146,68,3,tile);
            box(x,y,4,68,0,ac);box(x+134,y,12,2,0,ac);box(x+144,y,2,10,0,ac);
            label(x+13,y+24,indices[i],0,dim);
            icon(i,x+121,y+21,ac,tile);
            right(x+99,y+25,count,1,mint);
            label(x+13,y+55,caps[i],1,white);
        }else if(family==2){
            box(x,y,146,68,17,tile);
            box(x+8,y+8,130,29,12,blend(tile,ac,2));
            icon(i,x+28,y+21,ac,blend(tile,ac,2));
            right(x+108,y+26,count,1,mint);chev(x+120,y+21,1,ac);
            label(x+13,y+58,keys[i],1,white);
        }else if(family==3){
            box(x+4,y+4,142,64,0,variant==1?ice:accent);
            box(x,y,142,64,0,white);box(x+2,y+2,138,60,0,tile);
            icon(i,x+24,y+20,ac,tile);
            right(x+125,y+25,count,0,mint);
            if(i)for(int j=0;j<3;j++)box(x+110+j*7,y+18,4,4,0,ac);
            mid(x+71,y+53,caps[i],1,white);
        }else if(family==4){
            Color bg=i==0?mint:tile,fg=i==0?ink:white;
            box(x,y,146,68,variant==2||variant==3?21:1,bg);
            icon(i,x+23,y+19,i?ac:ink,bg);
            right(x+131,y+24,i?indices[i]:count,0,i?dim:ink);
            label(x+12,y+55,keys[i],2,fg);
            if(i>0 && variant<2)box(x,y+67,146,1,0,dim);
        }else if(family==5){
            box(x,y,146,68,22,blend(ink,ac,6));box(x+1,y+1,144,66,21,tile);
            disc(x+73,y+20,16,blend(tile,ac,2));
            icon(i,x+73,y+20,ac,blend(tile,ac,2));right(x+134,y+24,count,0,mint);
            mid(x+73,y+55,keys[i],1,white);
        }else{
            box(x,y+3,146,65,11,blend(ink,white,6));
            box(x,y,146,64,11,tile);
            box(x+10,y+9,126,24,5,ac);
            icon(i,x+29,y+20,ink,ac);
            if(i)for(int j=0;j<6;j++)box(x+93+j*6,y+15,2,12,0,ink);
            else right(x+125,y+26,count,1,ink);
            label(x+12,y+55,keys[i],1,white);
            disc(x+130,y+49,3,ac);
        }
    }
}

