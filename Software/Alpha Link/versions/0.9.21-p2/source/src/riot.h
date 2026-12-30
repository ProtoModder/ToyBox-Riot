// ToyBox-Riot. Read only the visible rows of each sprite from flash.
#include "riot_art.h"
static void riot_rows(int x,int y,int h,const uint16_t *rows,const uint16_t *runs){
    for(int j=max(0,base-y);j<min(h,base+BAND-y);j++){
        int pos=x;
        for(int k=rows[j];k<rows[j+1];k++){
            int n=runs[k]>>8;
            Color c=riot_colors[runs[k]&255];
            for(int i=0;i<n;i++)dot(pos++,y+j,c);
        }
    }
}
static void riot_avatar(int x,int y){
    riot_rows(x,y,42,riot_proto_offsets,riot_proto);
}
static void riot_banner(void){
    if(base>=52)return;
    Color pink=palette[THEME_RIOT].d;
    for(int j=base;j<min(52,base+BAND);j++){
        int edge=61-j/5;
        box(0,j,edge,1,0,pink);
        box(edge+3,j,2,1,0,pink);
    }
    riot_avatar(7,5);
    riot_rows(69,4,44,riot_word_offsets,riot_word);
}
static void riot_home(void){
    const char *tags[]={"Starting","Joining","Online","Offline","Wi-Fi error"};
    bool ok=net.state==ONLINE;
    Color pink=palette[THEME_RIOT].d;
    Color status=ok?mint:amber;
    for(int y=base+2;y<base+BAND;y+=5)
        for(int x=2;x<W;x+=5)dot(x,y,RGB(0x46162f));
    riot_banner();
    right(309,21,"Alpha Link",1,white);
    right(309,41,tags[net.state],0,status);
    disc(300-width(tags[net.state],0),36,3,status);
    status_strip(55);
    for(int i=0;i<4;i++){
        int x=9+155*(i%2),y=86+75*(i/2);
        Color ac=(i==0||i==3)?pink:ice;
        cut_key(x,y,147,68,9,blend(tile,ac,5));
        cut_key(x+1,y+1,145,66,8,tile);
        cut_key(x+1,y+1,44,32,8,ac);
        icon(i,x+23,y+17,ink,ac);
        for(int j=0;j<3;j++)stroke(x+49+5*j,y+23,x+53+5*j,y+12,1,blend(tile,ac,6));
        if(!i && files_ready())right(x+132,y+24,num(catalog.total),1,mint);
        else right(x+132,y+23,indices[i],0,dim);
        label(x+11,y+56,caps[i],1,white);
        chev(x+127,y+50,1,i==0||i==3?mint:ice);
    }
}
