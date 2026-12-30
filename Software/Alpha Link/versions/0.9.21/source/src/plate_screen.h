#pragma once
// Shared panel / Bridge workflow. Coordinates displayed are drained M114 values.
#include <stdio.h>
static unsigned plate_page,coarse=100,fine=5,profile,plate_arm;
static bool plate_press;
static uint32_t plate_seq,plate_until;
static bool plate_referenced(void){return jog_ready(job.referenced,job.jog,job.present_left);}
static void plate_key(int x,int y,int w,int h,const char *text,Color c,bool on){
    box(x,y,w,h,7,on?blend(ink,c,3):tile);
    mid(x+w/2,y+h/2+5,text,0,on?c:dim);
}
static void plate_number(char *buf,unsigned v){snprintf(buf,12,"%u.%02u",v/100,v%100);}
static int plate_index(void){
    if(plate_referenced())for(unsigned i=0;i<9;i++)if(plate_here(job.jog,i))return i;
    return -1;
}
static void plate_screen(void){
    PlateBank bank=plate_view();
    Jog p=job.jog;
    bool idle=job.phase==JOB_IDLE && tools_available(),ref=idle && plate_referenced();
    bool ready=sdConnected && idle;
    char s[52],a[12],b[12],c[12];
    plate_key(5,4,51,34,"Back",white,true);
    plate_key(60,4,77,34,"Jog",plate_page==1?mint:white,true);
    plate_key(141,4,78,34,"Mesh",plate_page==2?mint:white,true);
    plate_key(223,4,92,34,bank.active==1?"SD / A on":bank.active==2?"SD / B on":"SD / Off",plate_page==3?mint:white,true);
    if(job.source==SOURCE_JOG)mid(160,58,"Working...",0,ice);
    else if(plate_arm)mid(160,58,plate_arm==1?"Clear plate. Tap Home again.":"Tap Save again to replace slot",0,amber);
    else if(p.error)mid(160,58,p.error==WHY_FILE?"Check SD / profile":p.error==WHY_INVALID?"Outside bounds / Home again":"Check position / Home again",0,amber);
    else if(plate_page==3)mid(160,58,profile?"B / 0.20 mm paper":"A / 0.20 mm paper",0,ice);
    else if(!ref)mid(160,58,idle?"Clear plate and home first":"Waiting for idle",0,amber);
    else {
        plate_number(a,p.x);plate_number(b,p.y);plate_number(c,p.z);
        if(plate_page==2)snprintf(s,sizeof s,"X%.5s  Y%.5s  Z%.5s   0.20 paper",a,b,c);
        else snprintf(s,sizeof s,"X %s   Y %s   Z %s",a,b,c);
        mid(160,58,s,0,white);
    }
    if(plate_page==1){
        plate_key(72,67,65,37,"Rear",ice,ref && p.y+coarse<=8000);
        plate_key(5,107,62,39,"Left",ice,ref && p.x>=coarse);
        plate_key(72,107,65,39,"Home",amber,idle);
        plate_key(142,107,62,39,"Right",ice,ref && p.x+coarse<=8000);
        plate_key(72,149,65,37,"Front",ice,ref && p.y>=coarse);
        plate_key(211,67,104,57,"Bed up",mint,ref && p.z>=coarse+100);
        plate_key(211,129,104,57,"Bed down",mint,ref && p.z+coarse<=9800);
        for(int i=0;i<3;i++)plate_key(5+105*i,191,100,43,i==0?"1 mm":i==1?"5 mm":"10 mm",
              coarse==(i==0?100:i==1?500:1000)?mint:dim,true);
    }else if(plate_page==2){
        int here=plate_index();
        for(int i=0;i<9;i++){
            bool marked=bank.draft.mask&(1u<<i);
            if(marked)plate_number(a,bank.draft.z[i]);
            plate_key(5+i%3*58,66+i/3*40,54,37,marked?a:i==4?"Mid":num(i+1),here==i?amber:marked?mint:ice,ref);
        }
        plate_key(182,66,65,37,"Z 1",ice,ref && p.z<=500 && p.x<=7500);
        plate_key(250,66,65,37,"Mark",mint,ready && ref && here>=0 && p.z && p.z<=150);
        plate_key(182,106,133,37,"Bed up",mint,ref && p.z>=fine);
        plate_key(182,146,133,37,"Bed down",mint,ref);
        for(int i=0;i<3;i++)plate_key(5+105*i,191,100,43,i==0?"0.01 mm":i==1?"0.05 mm":"0.10 mm",
              fine==(i==0?1:i==1?5:10)?mint:dim,true);
    }else{
        bool saved=plate_complete(&bank.saved[profile]);
        plate_key(5,68,152,38,bank.saved[0].mask?"A / Saved":"A / Empty",profile?dim:mint,true);
        plate_key(162,68,153,38,bank.saved[1].mask?"B / Saved":"B / Empty",profile?mint:dim,true);
        plate_key(5,111,100,49,"Save",mint,ready && plate_complete(&bank.draft) && bank.active!=profile+1);
        plate_key(110,111,100,49,"Load",ice,ready && saved);
        plate_key(215,111,100,49,"Clear grid",amber,ready);
        plate_key(5,165,152,42,"Enable",mint,ready && saved);
        plate_key(162,165,153,42,"Turn off",amber,ready && bank.active);
        mid(160,228,bank.active?"PLA mesh on / Off at reboot":"Compensation off",0,dim);
    }
}
static void plate_tap(int x,int y,uint32_t now){
    unsigned armed=plate_arm;plate_arm=0;
    if(y>=4 && y<38){
        if(x>=5 && x<56)plate_page=0;
        else if(x>=60)plate_page=x<139?1:x<221?2:3;
        return;
    }
    if(y<66 || y>233 || x<5 || x>=315)return;
    unsigned op=0,n=0;
    Jog p=job.jog;
    bool ref=plate_referenced();
    if(plate_page<3 && y>=191){
        unsigned step=x<108?1:x<213?5:10;
        if(plate_page==1)coarse=step*100;else fine=step;
        return;
    }
    if(!plate_press || plate_seq!=job.seq || job.phase!=JOB_IDLE || !tools_available())return;
    if(plate_page==1){
        n=coarse;
        if(x>=211 && y<186){
            if(y<124 && p.z>=coarse+100)op=J_UP;
            if(y>=129 && p.z+coarse<=9800)op=J_DOWN;
        }else if(x>=72 && x<137){
            if(y>=67 && y<104 && p.y+coarse<=8000)op=J_BACK;
            if(y>=149 && y<186 && p.y>=coarse)op=J_FRONT;
            if(y>=107 && y<146){
                if(armed!=1){plate_arm=1;plate_until=now+8000;return;}
                op=J_HOME;n=0;
            }
        }else if(y>=107 && y<146){
            if(x<67 && p.x>=coarse)op=J_LEFT;
            if(x>=142 && x<204 && p.x+coarse<=8000)op=J_RIGHT;
        }
    }else if(plate_page==2 && y<183 && (y-66)%40<37){
        if(x<179 && (x-5)%58<54){op=J_POINT;n=(y-66)/40*3+(x-5)/58;}
        else if(x>=182 && y<103){
            if(x<247 && p.z<=500 && p.x<=7500)op=J_APPROACH;
            if(x>=250 && sdConnected && plate_index()>=0 && p.z && p.z<=150){op=J_MARK;n=plate_index();}
        }else if(x>=182 && y>=106){
            if(y>=146 || p.z>=fine){op=y<146?J_UP:J_DOWN;n=fine;}
        }
    }else if(plate_page==3 && sdConnected){
        PlateBank b=plate_view();
        if(y>=68 && y<106){profile=x>=160;return;}
        if(y>=111 && y<160){
            if(x<105 && plate_complete(&b.draft) && b.active!=profile+1){
                if(b.saved[profile].mask && armed!=2){plate_arm=2;plate_until=now+8000;return;}
                op=J_SAVE;n=profile;
            }
            if(x>=110 && x<210 && b.saved[profile].mask){op=J_LOAD;n=profile;}
            if(x>=215)op=J_CLEAR;
        }
        if(y>=165 && y<207){
            if(x<157 && b.saved[profile].mask){op=J_ENABLE;n=profile;}
            if(x>=162 && b.active)op=J_OFF;
        }
    }
    if(op && (op==J_HOME || op>=J_CLEAR || ref))job_jog(job.seq,job.revision,op,n,NULL);
}
