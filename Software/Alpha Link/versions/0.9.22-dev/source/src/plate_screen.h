#pragma once
// Shared panel / Bridge workflow. Coordinates displayed are drained M114 values.
#include <stdio.h>
static unsigned plate_page,coarse=100,fine=10,profile;
enum { P_EXIT,P_JOG,P_GRID,P_PROFILES,P_OFFSET,P_POINT,P_STEP,P_FINE,P_SLOT,P_RECHECK };
static unsigned plate_parent,plate_selected,plate_fine_parent=P_POINT;
static bool plate_press,plate_had_reference,plate_lower_press;
static uint32_t plate_seq,slot_declined_seq;
static bool slot_declined;
static bool plate_referenced(void){return jog_ready(job.referenced,job.jog,job.present_left);}
static void plate_key(int x,int y,int w,int h,const char *text,Color c,bool on){
    box(x,y,w,h,7,on?blend(ink,c,3):tile);
    int font=width(text,1)<=w-10;
    mid(x+w/2,y+h/2+5+font,text,font,on?c:dim);
}
static void plate_number(char *buf,unsigned v){snprintf(buf,12,"%u.%02u",v/100,v%100);}
static void trim_text(char *s,int16_t value){
    unsigned n=value<0?(unsigned)-value:(unsigned)value;
    snprintf(s,12,"%s%u.%02u",value<0?"-":value>0?"+":"",n/100,n%100);
}
static int plate_index(void){
    return plate_referenced()?plate_at(job.jog):-1;
}
// Rendering and touch decoding use the very same rectangles and interlocks.
// A NULL touch paints only. No job requests occur in the layout pass.
typedef struct {int x,y;unsigned action,arg;} PlateTouch;
enum { P_BACK=100,P_SELECT,P_OPEN,P_COARSE,P_SMALL };
static void plate_choice(PlateTouch *t,int x,int y,int w,int h,const char *name,
                         Color color,bool enabled,unsigned action,unsigned arg){
    if(!t && action==P_OPEN && (arg==P_FINE || arg==P_STEP)){
        box(x,y,w,h,8,blend(ink,color,3));
        mid(x+w/2,y+16,"Step",0,white);
        mid(x+w/2,y+39,name,1,color);
    }else if(!t)plate_key(x,y,w,h,name,color,enabled);
    else if(enabled && t->x>=x && t->x<x+w && t->y>=y && t->y<y+h){
        t->action=action;t->arg=arg;
    }
}
static void plate_layout(PlateTouch *t){
    PlateBank bank=plate_view();
    Jog p=job.jog;
    bool idle=job.phase==JOB_IDLE && tools_available(),ref=idle && plate_referenced();
    bool ready=sdConnected && idle,here=ref && plate_index()==(int)plate_selected;
    bool saved=plate_complete(&bank.saved[profile]),active=bank.active==profile+1;
    unsigned floor_z=plate_floor(&bank,plate_at(p));
    char s[70],a[12],b[12],c[12];
    const char *hint=NULL;
    Color note=amber;
    const unsigned parent[]={
        [P_JOG]=P_EXIT,[P_GRID]=P_EXIT,[P_PROFILES]=plate_parent,[P_OFFSET]=P_SLOT,
        [P_POINT]=P_GRID,[P_STEP]=P_JOG,[P_FINE]=plate_fine_parent,[P_SLOT]=P_PROFILES,[P_RECHECK]=P_SLOT
    };
    bool walk=plate_page==P_POINT && guiding(job.guide);
    if(walk)plate_choice(t,6,3,72,48,"Exit",white,ref,J_LEAVE,0);
    else plate_choice(t,6,3,72,48,"Back",white,true,P_BACK,parent[plate_page]);
    if(job.source==SOURCE_JOG){
        hint=p.op==J_LOAD?"Loading grid...":p.op==J_ENABLE?"Enabling mesh...":
             p.op==J_OFF?"Turning mesh off...":p.op==J_MARK?"Recording Z...":p.op==J_POINT?"Moving to point...":
             p.op==J_LOWER?"Lowering bed 1 mm...":p.op==J_HOME?"Homing...":p.op==J_APPROACH?"Approaching...":"Working...";
        note=ice;
    }else if(plate_page==P_SLOT && slot_declined && slot_declined_seq==job.seq)
        hint="Printer busy / Tap again";
    else if(plate_page==P_SLOT && p.error && cached_profile_op(p.op))
        hint="Profile not applied / Retry";
    else if(p.op==J_LOWER && p.error)hint=p.error==WHY_INVALID?"Z limit reached / Home":"Check bed / Step unverified";
    else if(p.error)hint=p.error==WHY_FILE?"Check SD / profile":"Check position / Home again";
    else if(!idle)hint="Waiting for idle printer";
    else if(plate_page==P_JOG && !ref)hint="Check space below bed";
    else if(plate_page==P_GRID && !ref)hint="Clear the plate before homing";
    else if(plate_page==P_POINT && !here)hint="Return to grid and select point";
    else if(!sdConnected && (plate_page==P_PROFILES || plate_page==P_OFFSET || plate_page==P_SLOT))hint="SD offline";
    if(plate_page==P_JOG){
        bool manual=jog_unhomed(p,job.present_left) && idle;
        if(!t){
            mid(144,33,manual?"Unhomed":"Jog XYZ",1,manual?amber:white);
            if(!hint){
                plate_number(a,p.x);plate_number(b,p.y);plate_number(c,p.z);
                snprintf(s,sizeof s,"X%s Y%s Z%s  %us  %s",a,b,c,(unsigned)job.present_left,
                         bank.active==1?"A on":bank.active==2?"B on":"Off");
                hint=s;note=white;
            }
            mid(160,72,hint,0,note);
        }
        if(!ref){
            if(!t && manual){
                mid(263,21,"Bed down",0,white);
                mid(263,42,"1 mm / tap",0,mint);
            }
        }else plate_choice(t,211,3,103,48,coarse==100?"1 mm":coarse==500?"5 mm":"10 mm",mint,true,P_OPEN,P_STEP);
        plate_choice(t,74,81,64,48,"Rear",ice,ref && p.y+coarse<=8000,J_BACK,coarse);
        plate_choice(t,6,134,64,48,"Left",ice,ref && p.x>=coarse,J_LEFT,coarse);
        plate_choice(t,74,134,64,48,"Home",amber,idle,J_HOME,0);
        plate_choice(t,142,134,64,48,"Right",ice,ref && p.x+coarse<=8000,J_RIGHT,coarse);
        plate_choice(t,74,187,64,48,"Front",ice,ref && p.y>=coarse,J_FRONT,coarse);
        plate_choice(t,211,81,103,74,"Bed up",mint,ref && p.z>=coarse+floor_z,J_UP,coarse);
        if(ref)plate_choice(t,211,161,103,74,"Bed down",mint,p.z+coarse<=9800,J_DOWN,coarse);
        else plate_choice(t,211,161,103,74,"Bed down",mint,manual,J_LOWER,100);
    }else if(plate_page==P_STEP || plate_page==P_FINE){
        bool small=plate_page==P_FINE;
        if(!t)mid(196,34,small?"Z step":"Jog step",2,white);
        const unsigned inc[]={1,5,10,100,500,1000};
        const char *labels[]={"0.01 mm","0.05 mm","0.10 mm","1 mm","5 mm","10 mm"};
        for(int i=0;i<(small?4:3);i++){
            int k=i+(small?0:3);
            bool current=(small?fine:coarse)==inc[k];
            int x=small?7+i%2*156:7,y=small?58+i/2*90:58+60*i;
            plate_choice(t,x,y,small?149:305,small?84:54,labels[k],current?mint:white,true,
                         small?P_SMALL:P_COARSE,inc[k]);
            if(!t && current)disc(x+18,y+(small?42:27),4,mint);
        }
    }else if(plate_page==P_GRID){
        if(!ref && idle)plate_choice(t,84,3,121,48,"Home XYZ",amber,true,J_HOME,0);
        else if(!t)mid(144,33,"Bed mesh",1,white);
        plate_choice(t,211,3,103,48,"Profiles",ice,true,P_OPEN,P_PROFILES);
        bool resume=guiding(job.guide) && ref;
        bool complete=job.guide==GUIDE_DONE && plate_complete(&bank.draft);
        if(complete){
            plate_choice(t,6,194,308,42,"9 of 9  /  Save to profile",mint,ready,P_OPEN,P_PROFILES);
        }else if(resume){
            plate_choice(t,6,194,308,42,"Resume calibration",mint,ready,P_OPEN,P_POINT);
        }else if(hint && (p.error || !idle)){
            if(!t)mid(160,220,hint,0,note);
        }else{
            plate_choice(t,6,194,308,42,ref?"Calibrate mesh":"Home + calibrate mesh",
                         ref?mint:amber,ready,J_GUIDE,ref?0:1);
        }
        for(int i=0;i<9;i++){
            int x=6+i%3*104,y=54+i/3*47;
            bool marked=bank.draft.mask&(1u<<i),last=bank.last.mask&(1u<<i);
            bool current=plate_index()==i;
            Color color=current?amber:marked?mint:ice;
            if(!t){
                box(x,y,100,43,8,ref?blend(ink,color,3):tile);
                if(marked || last){
                    plate_number(a,marked?bank.draft.z[i]:bank.last.z[i]);
                    mid(x+50,y+28,a,1,marked?mint:ice);
                }else mid(x+50,y+28,i==4?"Mid":num(i+1),1,ref?white:dim);
                if(marked)box(x+31,y+37,38,2,1,mint);
                if(current)box(x+31,y+4,38,3,1,amber);
            }else plate_choice(t,x,y,100,43,"",color,ref,J_POINT,i);
        }
    }else if(plate_page==P_POINT){
        unsigned i=plate_selected,near_z=plate_near(&bank,i);
        bool set=bank.draft.mask&(1u<<i),last=bank.last.mask&(1u<<i);
        if(!t){
            if(walk){
                static const char *const loc[]={"Rear L","Rear","Rear R","Left","Center","Right","Front L","Front","Front R"};
                snprintf(s,sizeof s,"%u/9 %s",job.guide,loc[i]);
                mid(144,33,s,width(s,1)>122?0:1,mint);
            }else{
                snprintf(s,sizeof s,"Point %u",i+1);
                mid(144,33,i==4?"Center":s,1,white);
            }
            if(hint)mid(160,84,hint,0,note);
            else{
                plate_number(c,p.z);
                if(set)plate_number(a,bank.draft.z[i]);
                if(last)plate_number(b,bank.last.z[i]);
                const char *caption[]={"Current Z","Set",walk?"Sheet mm":"Last"};
                const char *value[]={c,set?a:"--",walk?"0.10":last?b:"--"};
                for(int k=0;k<3;k++){
                    mid(56+k*104,70,caption[k],0,dim);
                    mid(56+k*104,94,value[k],1,k==1?mint:white);
                }
            }
        }
        plate_number(a,fine);snprintf(s,sizeof s,"%s mm",a);
        plate_choice(t,211,3,103,48,s,mint,true,P_OPEN,P_FINE);
        plate_number(a,near_z);snprintf(s,sizeof s,"To %s",a);
        if(!near_z)snprintf(s,sizeof s,"Jog manually");
        plate_choice(t,7,104,149,62,s,ice,here && near_z && p.z>near_z && p.z<=500,J_APPROACH,1);
        bool measured=plate_measured(i,p);
        const char *prompt=fine>=100?"Use fine step":"Fine jog first";
        if(walk){
            bool end=job.guide==9;
            plate_choice(t,163,104,149,62,!measured?prompt:end?(set?"Update + finish":"Set + finish"):
                         (set?"Update + next":"Set + next"),mint,
                         here && ready && guide_measured(job.guide,p),J_ADVANCE,i);
        }else plate_choice(t,163,104,149,62,!measured?prompt:set?"Update":"Set Z",mint,
                           here && ready && measured,J_MARK,i);
        plate_choice(t,7,173,149,61,"Bed up  Z-",mint,here && p.z>=fine &&
                     (p.x<=7500 || p.z>=fine+100) && (fine<100 || p.z>=100+floor_z),J_UP,fine);
        plate_choice(t,163,173,149,61,"Bed down  Z+",mint,here && p.z+fine<=9800,J_DOWN,fine);
    }else if(plate_page==P_PROFILES){
        if(!t){
            mid(196,34,"Profiles",2,white);
            mid(160,77,hint?hint:"Use one sheet of paper / 0.10 mm",0,hint?note:dim);
        }
        for(int i=0;i<2;i++){
            bool on=bank.active==i+1;
            snprintf(s,sizeof s,"%c / %s",'A'+i,on?(bank.pinned==i+1?"Startup":"Active"):bank.saved[i].mask?"Saved":"Empty");
            plate_choice(t,7+156*i,90,149,79,s,on?mint:white,true,P_SELECT,i);
        }
        if(bank.pinned && !(bank.draft.mask || bank.last.mask))
            plate_choice(t,7,176,305,58,"Forget startup mesh",amber,ready,J_PIN,0);
        else plate_choice(t,7,176,305,58,"Clear draft",amber,ready && (bank.draft.mask || bank.last.mask),J_CLEAR,0);
    }else if(plate_page==P_SLOT){
        if(!t){
            mid(196,34,profile?"Profile B":"Profile A",2,white);
            trim_text(a,bank.trim[profile]);
            if(saved && p.op==J_LOAD && p.arg==profile && plate_complete(&bank.draft))
                snprintf(s,sizeof s,"Grid %c loaded / %s",'A'+profile,active?"Active":"Tap Enable");
            else if(active)
                snprintf(s,sizeof s,"Mesh %c active / Z %s mm",'A'+profile,a);
            else if(saved && !active && plate_complete(&bank.draft))
                snprintf(s,sizeof s,"Replace resets offset %s mm",a);
            else snprintf(s,sizeof s,"%s   /   Z offset %s mm",active?"Active":saved?"Saved":"Empty",a);
            mid(160,75,hint?hint:s,0,hint?note:ice);
        }
        if(active)plate_choice(t,7,88,149,69,"Recheck center",ice,ready,P_OPEN,P_RECHECK);
        else plate_choice(t,7,88,149,69,saved?"Replace grid":"Save grid",mint,ready && !active && plate_complete(&bank.draft),J_SAVE,profile);
        plate_choice(t,163,88,149,69,"Load grid",ice,ready && saved,J_LOAD,profile);
        plate_choice(t,7,164,149,70,active?"Turn off":"Enable",active?amber:mint,ready && saved,
                     active?J_OFF:J_ENABLE,active?0:profile);
        plate_choice(t,163,164,149,70,"Z offset",mint,ready && active,P_OPEN,P_OFFSET);
    }else if(plate_page==P_RECHECK){
        bool center=ref && plate_here(p,4),measured=center && plate_manual_center(p);
        int value=0,old=bank.trim[profile];
        bool valid=measured && plate_center_value(&bank,p,profile,&value);
        unsigned near_z=plate_near(&bank,4);
        if(!t){
            mid(144,33,profile?"Center B":"Center A",1,white);
            trim_text(a,old);
            if(valid){trim_text(b,value);trim_text(c,value-old);}
            const char *caption[]={"Saved","New","Change"};
            const char *values[]={a,valid?b:"--",valid?c:"--"};
            for(int k=0;k<3;k++){
                mid(56+k*104,66,caption[k],0,dim);
                mid(56+k*104,86,values[k],1,k==1?mint:white);
            }
            if(!hint){
                if(!active || !ready)hint="Enable this profile first";
                else if(!ref)hint="Clear plate before homing";
                else if(!center)hint="Remove paper before moving";
                else if(p.op==J_RECENTER)hint="Offset saved / Recheck file";
                else if(measured && !valid)hint="Offset outside Z travel";
                else{
                    plate_number(a,p.z);
                    snprintf(s,sizeof s,"Z %s  /  %s",a,valid?"0.10 paper at drag?":"Fine jog with 0.10 paper");
                    hint=s;
                }
            }
            mid(160,108,hint,0,note);
        }
        plate_number(a,fine);snprintf(s,sizeof s,"%s mm",a);
        plate_choice(t,211,3,103,48,s,mint,true,P_OPEN,P_FINE);
        if(!ref)plate_choice(t,7,116,149,48,"Home XYZ",amber,ready && active,J_HOME,0);
        else if(!center)plate_choice(t,7,116,149,48,"To center",ice,ready && active,J_POINT,4);
        else{
            plate_number(a,near_z);snprintf(s,sizeof s,"To %s",a);
            plate_choice(t,7,116,149,48,s,ice,ready && active && near_z && p.z>near_z && p.z<=500,J_APPROACH,1);
        }
        plate_choice(t,163,116,149,48,valid && value==old?"Matches":"Save offset",mint,
                     ready && active && valid && value!=old,J_RECENTER,profile);
        plate_choice(t,7,171,149,62,"Bed up  Z-",mint,ready && active && center &&
                     p.z>=fine && (fine<100 || p.z>=100+floor_z),J_UP,fine);
        plate_choice(t,163,171,149,62,"Bed down  Z+",mint,ready && active && center && p.z+fine<=9800,J_DOWN,fine);
    }else if(plate_page==P_OFFSET){
        if(!t){
            trim_text(a,bank.trim[profile]);snprintf(s,sizeof s,"%c   %s mm",'A'+profile,a);
            mid(154,33,s,1,white);
            mid(160,72,hint?hint:active?"Closer to bed":"Enable profile first",0,hint?note:white);
            mid(160,163,"Farther from bed",0,white);
        }
        plate_choice(t,232,3,82,48,"Zero",amber,active && ready && bank.trim[profile],J_ZERO,0);
        for(int i=0;i<6;i++){
            int n=i%3==0?1:i%3==1?5:10,delta=i<3?-n:n;
            PlateMap test;
            trim_text(a,delta);
            plate_choice(t,6+104*(i%3),i<3?82:173,100,60,a,i<3?mint:ice,
                         ready && active && plate_effective(&bank.saved[profile],bank.trim[profile]+delta,&test),
                         i<3?J_CLOSER:J_FARTHER,n);
        }
    }
}
static void plate_screen(void){plate_layout(NULL);}
static void plate_tap(int x,int y,uint32_t now){
    if(!plate_press || plate_seq!=job.seq || job.phase!=JOB_IDLE)return;
    if(plate_had_reference!=plate_referenced())return;
    PlateTouch t={x,y,0,0};
    plate_layout(&t);
    if(t.action)slot_declined=false;
    switch(t.action){
        case 0:return;
        case P_OPEN:if(t.arg==P_POINT && guiding(job.guide))plate_selected=guide_point(job.guide);
                    if(t.arg==P_PROFILES)plate_parent=plate_page;
                    if(t.arg==P_FINE)plate_fine_parent=plate_page;
                    plate_page=t.arg;return;
        case P_BACK:plate_page=t.arg;return;
        case P_SELECT:profile=t.arg;plate_page=P_SLOT;return;
        case P_COARSE:coarse=t.arg;plate_page=P_JOG;return;
        case P_SMALL:fine=t.arg;plate_page=plate_fine_parent;return;
        case J_LOWER:if(!plate_lower_press)return;break;
        case J_POINT:
            if(!guiding(job.guide) && plate_index()==(int)t.arg){
                plate_selected=t.arg;plate_page=P_POINT;return;
            }
            break;
    }
    if(!job_jog(job.seq,job.revision,t.action,t.arg,NULL)){
        if(plate_page==P_SLOT){slot_declined_seq=job.seq;slot_declined=true;}
        return;
    }
    if(t.action==J_LEAVE){plate_page=P_GRID;return;}
    if(t.action==J_POINT && plate_page!=P_RECHECK){
        plate_selected=t.arg;plate_page=P_POINT;
    }
}
