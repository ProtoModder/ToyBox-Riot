#include <stdio.h>
// Speed, temperature and rules use Apply. Live Z is one immediate request per tap.
static bool tuning_open,tuning_press,live_z_open;
static void trim_text(char *s,int16_t value);
static Tune tuning_draft;
static uint32_t tuning_rev,tuning_seq;
static bool can_tune(void){
    return job.source==SOURCE_LOCAL && job.phase==JOB_RUNNING && job.tuning &&
        !job.reason && !job.first_fault && (reading.state==MON_TEMP||reading.state==MON_LIVE) &&
        reading.target>0 && reading.temp>=19300 && reading.temp<HOTEND_TRIP_CENTI_C;
}
static void tune_key(int x,int y,int w,const char *s,Color c,bool on){
    box(x,y,w,38,8,on?blend(ink,c,3):tile);
    mid(x+w/2,y+25,s,1,on?c:dim);
}
static bool z_button(int delta){
    int next=job.z_applied+delta;
    return can_tune() && live_z_ready(&job) && next>=job.z_low && next<=job.z_high;
}
static void z_screen(void){
    box(8,4,64,36,8,tile);mid(40,28,"Back",0,ice);
    label(86,28,"Live Z",2,white);
    char v[12],s[44];trim_text(v,job.z_applied);
    snprintf(s,sizeof s,"%s mm",v);right(307,28,s,1,mint);
    const int steps[]={1,5,10};
    mid(160,63,"Closer to bed",0,white);
    mid(160,133,"Farther from bed",0,white);
    for(int i=0;i<3;i++){
        int x=8+103*i;
        trim_text(v,-steps[i]);tune_key(x,72,98,v,mint,z_button(-steps[i]));
        trim_text(v,steps[i]);tune_key(x,142,98,v,ice,z_button(steps[i]));
    }
    if(job.z_want!=job.z_applied){
        trim_text(v,job.z_want);snprintf(s,sizeof s,"Pending  %s mm",v);
    }else{
        trim_text(v,job.z_saved+job.z_applied);snprintf(s,sizeof s,"Total Z offset  %s mm",v);
    }
    mid(160,204,s,0,white);
    mid(160,227,job.filament?"Live changes reset after print":"Waiting for extrusion",0,dim);
}
static void tune_screen(void){
    if(live_z_open){z_screen();return;}
    box(8,4,64,36,8,tile);mid(40,28,"Back",0,ice);
    if(job.dynamic)tune_key(80,3,115,"Live Z",mint,true);
    else label(82,29,"Tune",2,white);
    right(262,26,"Layer",0,dim);right(309,27,num(job.layer),1,white);
    Tune t=tuning_draft;
    bool armed=t.rule!=RULE_OFF;
    for(int i=0;i<3;i++){
        int y=45+i*46;
        bool active=i<2||armed;
        box(8,y,304,42,8,tile);
        label(16,y+27,i==0?"XY speed":i==1?"Nozzle":"After layer",0,white);
        unsigned value=i==0?t.speed:i==1?t.nozzle:t.after;
        unsigned lo=i==0?50:i==1?205:max(1,(int)job.layer);
        unsigned hi=i==0?100:i==1?210:job.layers-1;
        tune_key(120,y+2,44,"-",ice,active&&value>lo);
        tune_key(264,y+2,44,"+",ice,active&&value<hi);
        if(i<2){
            right(227,y+28,num(value),1,mint);
            label(232,y+27,i?"C":"%",0,dim);
        }else mid(214,y+28,armed?num(value):"--",1,armed?mint:dim);
    }
    bool valid=can_tune() && tune_valid_for(t,job.layer,job.layers) && job.revision==tuning_rev;
    tune_key(8,194,137,!armed?"No rule":t.rule==RULE_PAUSE?"Pause":t.rule==RULE_FULL_SPEED?"Full speed":"Reset both",ice,true);
    tune_key(150,194,68,"Reset",white,true);
    tune_key(223,194,89,valid?"Apply":"Locked",mint,valid);
}
static void tune_tap(int x,int y){
    if(y<42 && x<76){
        if(live_z_open){live_z_open=false;tuning_draft=job.desired;}
        else tuning_open=false;
        return;
    }
    if(!tuning_press || !can_tune() || job.seq!=tuning_seq || job.revision!=tuning_rev)return;
    if(live_z_open){
        if(x<8 || x>=312 || (x-8)%103>=98)return;
        int step=x<111?1:x<214?5:10;
        int delta=y>=72&&y<110?-step:y>=142&&y<180?step:0;
        if(delta && z_button(delta) && job_z(job.seq,job.revision,delta))tuning_press=false;
        return;
    }
    if(job.dynamic && y>=3 && y<41 && x>=80 && x<195){live_z_open=true;tuning_press=false;return;}
    int d=x>=120&&x<164?-1:x>=264&&x<308?1:0;
    Tune *t=&tuning_draft;
    if(y>=45 && y<179 && (y-45)%46>=2 && (y-45)%46<40 && d){
        switch((y-45)/46){
            case 0:t->speed=clamp(t->speed+5*d,50,100);break;
            case 1:t->nozzle=clamp(t->nozzle+d,205,210);break;
            case 2:if(t->rule && job.layer<job.layers)
                t->after=clamp(t->after+d,max(1,(int)job.layer),job.layers-1);
        }
    }
    if(y<194 || y>=232)return;
    if(x>=8&&x<145){
        t->rule=job.layers<=1 || job.layer>=job.layers?RULE_OFF:(t->rule+1)%4;
        t->after=t->rule?max(1,max((int)job.layer,t->after)):0;
    }else if(x>=150&&x<218)*t=(Tune){100,210,0,0};
    else if(x>=223&&x<312 && tune_valid_for(*t,job.layer,job.layers)){
        job_tune(tuning_seq,tuning_rev,*t);
        tuning_open=false;
    }
}
