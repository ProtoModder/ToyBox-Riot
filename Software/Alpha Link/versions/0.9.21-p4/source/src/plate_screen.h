#pragma once
// Shared panel / Bridge workflow. Coordinates displayed are drained M114 values.
#include <stdio.h>
static unsigned plate_page,coarse=100,fine=10,profile,plate_arm;
static bool plate_press;
static uint32_t plate_seq,plate_until;
static bool plate_referenced(void){return jog_ready(job.referenced,job.jog,job.present_left);}
static void plate_key(int x,int y,int w,int h,const char *text,Color c,bool on){
    box(x,y,w,h,7,on?blend(ink,c,3):tile);
    mid(x+w/2,y+h/2+5,text,0,on?c:dim);
}
static void plate_number(char *buf,unsigned v){snprintf(buf,12,"%u.%02u",v/100,v%100);}
static void trim_text(char *s,int16_t value){
    unsigned n=value<0?(unsigned)-value:(unsigned)value;
    snprintf(s,12,"%s%u.%02u",value<0?"-":value>0?"+":"",n/100,n%100);
}
static int plate_index(void){
    if(plate_referenced())for(unsigned i=0;i<9;i++)if(plate_here(job.jog,i))return i;
    return -1;
}
static void plate_screen(void){
    PlateBank bank=plate_view();
    Jog p=job.jog;
    bool idle=job.phase==JOB_IDLE && tools_available(),ref=idle && plate_referenced();
    bool ready=sdConnected && idle;
    char s[64],a[12],b[12],c[12];
    plate_key(5,4,51,34,"Back",white,true);
    plate_key(60,4,77,34,"Jog",plate_page==1?mint:white,true);
    plate_key(141,4,78,34,"Mesh",plate_page==2?mint:white,true);
    plate_key(223,4,92,34,bank.active==1?"SD / A on":bank.active==2?"SD / B on":"SD / Off",plate_page>=3?mint:white,true);
    if(job.source==SOURCE_JOG)mid(160,58,p.op==J_MARK?"Recording Z...":p.op==J_POINT?"Moving to point...":
        p.op==J_HOME?"Homing...":p.op==J_APPROACH?"Approaching...":"Working...",0,ice);
    else if(plate_arm)mid(160,58,plate_arm==1?"Clear plate. Tap Home again.":"Tap Save again to replace slot",0,amber);
    else if(p.error)mid(160,58,p.error==WHY_FILE?"Check SD / profile":p.error==WHY_INVALID?"Outside bounds / Home again":"Check position / Home again",0,amber);
    else if(plate_page==3 || plate_page==4){
        unsigned slot=plate_page==4 && bank.active?bank.active-1:profile;
        trim_text(a,bank.trim[slot]);
        snprintf(s,sizeof s,"%c   /   Z offset %s mm",slot?'B':'A',a);
        mid(160,58,s,0,ice);
    }
    else if(!ref)mid(160,58,idle?"Clear plate / Tap Home twice":"Waiting for idle",0,amber);
    else {
        plate_number(a,p.x);plate_number(b,p.y);plate_number(c,p.z);
        int i=plate_index();
        if(plate_page==2 && i>=0){
            bool set=bank.draft.mask&(1u<<i),last=bank.last.mask&(1u<<i);
            if(set)plate_number(a,bank.draft.z[i]);
            if(last)plate_number(b,bank.last.z[i]);
            snprintf(s,sizeof s,"%s   Z %.5s   Set %.5s   Last %.5s",i==4?"Mid":num(i+1),c,
                     set?a:"--",last?b:"--");
        }else if(plate_page==2)snprintf(s,sizeof s,"Z %.5s    Select a point   %us",c,(unsigned)job.present_left);
        else snprintf(s,sizeof s,"X %.5s   Y %.5s   Z %.5s   %us",a,b,c,(unsigned)job.present_left);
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
            bool marked=bank.draft.mask&(1u<<i),last=bank.last.mask&(1u<<i);
            if(marked||last)plate_number(a,marked?bank.draft.z[i]:bank.last.z[i]);
            const char *value=marked||last?a:i==4?"Mid":num(i+1);
            int x=5+i%3*55,y=66+i/3*40;
            plate_key(x,y,52,37,value,here==i?amber:marked?mint:ice,ref || marked || last);
            if(marked)box(x+11,y+31,30,2,1,mint);
            if(here==i)box(x+9,y+3,34,2,1,amber);
        }
        if(!ref && idle){
            plate_key(173,66,142,37,plate_arm==1?"Confirm Home":"Home XYZ",amber,true);
        }else{
            unsigned near_z=plate_near(&bank,here);
            if(near_z)plate_number(a,near_z);
            snprintf(s,sizeof s,"To %.5s",near_z?a:"--");
            plate_key(173,66,77,37,s,ice,ref && near_z && p.z>near_z && p.z<=500);
            plate_key(253,66,62,37,here>=0 && (bank.draft.mask&(1u<<here))?"Update":"Set Z",
                      mint,ready && ref && here>=0 && p.z && p.z<=9800);
        }
        plate_key(173,106,142,37,"Bed up   Z-",mint,ref && p.z>=fine && (p.x<=7500 || p.z>=fine+100) &&
                  (fine<100 || p.z>=200));
        plate_key(173,146,142,37,"Bed down   Z+",mint,ref && p.z+fine<=9800);
        const unsigned steps[]={1,5,10,100};
        const char *labels[]={"0.01 mm","0.05 mm","0.10 mm","1 mm"};
        for(int i=0;i<4;i++)plate_key(5+79*i,191,74,43,labels[i],fine==steps[i]?mint:dim,true);
    }else if(plate_page==4){
        bool on=ready && bank.active;
        const int step[]={1,5,10};
        const char *minus[]={"-0.01","-0.05","-0.10"},*plus[]={"+0.01","+0.05","+0.10"};
        mid(160,80,"Closer to bed",0,white);
        mid(160,146,"Farther from bed",0,white);
        for(int i=0;i<3;i++){
            int x=5+i*105;
            PlateMap test;
            plate_key(x,86,100,39,minus[i],mint,on &&
                plate_effective(&bank.saved[bank.active-1],bank.trim[bank.active-1]-step[i],&test));
            plate_key(x,151,100,39,plus[i],ice,on &&
                plate_effective(&bank.saved[bank.active-1],bank.trim[bank.active-1]+step[i],&test));
        }
        plate_key(5,196,152,38,"Reset to zero",amber,on && bank.trim[bank.active-1]);
        plate_key(162,196,153,38,"Done",mint,true);
    }else{
        bool saved=plate_complete(&bank.saved[profile]);
        plate_key(5,68,152,38,bank.saved[0].mask?"A / Saved":"A / Empty",profile?dim:mint,true);
        plate_key(162,68,153,38,bank.saved[1].mask?"B / Saved":"B / Empty",profile?mint:dim,true);
        plate_key(5,111,100,49,"Save",mint,ready && plate_complete(&bank.draft) && bank.active!=profile+1);
        plate_key(110,111,100,49,"Load",ice,ready && saved);
        plate_key(215,111,100,49,"Clear grid",amber,ready);
        plate_key(5,165,100,42,"Enable",mint,ready && saved);
        plate_key(110,165,100,42,"Z offset",ice,ready && bank.active==profile+1);
        plate_key(215,165,100,42,"Turn off",amber,ready && bank.active);
        mid(160,228,bank.active?"Saved offset / Off at reboot":"Enable a mesh to set Z offset",0,dim);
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
        if(plate_page==1)coarse=step*100;
        else fine=x<82?1:x<161?5:x<240?10:100;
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
        int here=plate_index();
        if(x<170 && (x-5)%55<52 && ref){op=J_POINT;n=(y-66)/40*3+(x-5)/55;}
        else if(x>=173 && y<103){
            if(!ref){
                if(armed!=1){plate_arm=1;plate_until=now+8000;return;}
                op=J_HOME;
            }else if(x<250 && here>=0 && p.z<=500){
                PlateBank b=plate_view();
                if(p.z>plate_near(&b,here)){op=J_APPROACH;n=1;}
            }else if(x>=253 && sdConnected && here>=0 && p.z && p.z<=9800){op=J_MARK;n=here;}
        }else if(x>=173 && y>=106 && ref){
            if(y>=146 && p.z+fine<=9800){op=J_DOWN;n=fine;}
            else if(y<146 && p.z>=fine && (p.x<=7500 || p.z>=fine+100) &&
                    (fine<100 || p.z>=200)){op=J_UP;n=fine;}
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
            if(x<105 && b.saved[profile].mask){op=J_ENABLE;n=profile;}
            if(x>=110 && x<210 && b.active==profile+1){plate_page=4;return;}
            if(x>=215 && b.active)op=J_OFF;
        }
    }else if(plate_page==4 && sdConnected){
        if(y>=196 && x>=162){plate_page=3;return;}
        PlateBank b=plate_view();
        if(!b.active || b.active!=profile+1)return;
        unsigned slot=b.active-1;
        if(y>=196 && x<157 && b.trim[slot])op=J_ZERO;
        else if((x-5)%105<100 && ((y>=86 && y<125) || (y>=151 && y<190))){
            n=x<110?1:x<215?5:10;
            PlateMap test;
            if(!plate_effective(&b.saved[slot],b.trim[slot]+(y<125?-(int)n:(int)n),&test))return;
            op=y<125?J_CLOSER:J_FARTHER;
        }
    }
    if(op && (op==J_HOME || op>=J_CLEAR || ref))job_jog(job.seq,job.revision,op,n,NULL);
}
