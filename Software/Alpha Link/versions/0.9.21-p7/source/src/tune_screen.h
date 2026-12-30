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
// The panel sends all four fields on Apply. Never stamp a new revision on
// stale fields. Keep unrelated local edits, let newer applied values win.
static void tune_refresh(Tune previous){
    Tune *draft=&tuning_draft;
    const Tune now=job.desired;
    if(tuning_rev!=job.revision){
        if(now.speed!=previous.speed)draft->speed=now.speed;
        if(now.nozzle!=previous.nozzle)draft->nozzle=now.nozzle;
        // If the old rule fired, a replacement draft for a later layer is still valid.
        bool consumed=previous.rule && previous.after<job.layer && !now.rule && !now.after;
        if(!consumed && (now.rule!=previous.rule || now.after!=previous.after)){
            draft->rule=now.rule;draft->after=now.after;
        }
        tuning_rev=job.revision;
        tuning_press=false;
    }
    // A local rule can expire without a revision change.
    if(draft->rule && (draft->after<job.layer || draft->after>=job.layers)){
        draft->rule=RULE_OFF;draft->after=0;
        tuning_press=false;
    }
}
static unsigned tune_page;
static bool z_shortcut;
static void tune_key(int x,int y,int w,int h,const char *s,Color c,bool on){
    box(x,y,w,h,9,on?blend(ink,c,3):tile);
    mid(x+w/2,y+h/2+6,s,1,on?c:dim);
}
static bool z_button(int delta){
    int next=job.z_applied+delta;
    return can_tune() && live_z_ready(&job) && next>=job.z_low && next<=job.z_high;
}
static void z_screen(void){
    label(87,33,"Live Z",1,white);
    char v[12],s[44];trim_text(v,job.z_applied);
    snprintf(s,sizeof s,"%s mm",v);right(308,33,s,1,mint);
    mid(160,70,"Closer to bed",0,white);
    mid(160,151,"Farther from bed",0,white);
    const int steps[]={1,5,10};
    for(int i=0;i<3;i++){
        int x=6+104*i;
        trim_text(v,-steps[i]);tune_key(x,78,100,52,v,mint,z_button(-steps[i]));
        trim_text(v,steps[i]);tune_key(x,159,100,52,v,ice,z_button(steps[i]));
    }
    if(job.z_want!=job.z_applied){
        trim_text(v,job.z_want);snprintf(s,sizeof s,"Pending  %s mm",v);
    }else if(job.filament){
        trim_text(v,job.z_saved+job.z_applied);snprintf(s,sizeof s,"Total %s mm  /  This print only",v);
    }else snprintf(s,sizeof s,"Waiting for extrusion");
    mid(160,232,s,0,white);
}
static const char *rule_name(Tune t){
    return !t.rule?"No rule":t.rule==RULE_PAUSE?"Pause":t.rule==RULE_FULL_SPEED?"Full speed":"Reset both";
}
static const char *const tune_titles[]={"Tune","XY speed","Nozzle","After layer"};
static void tune_screen(void){
    tune_key(6,3,72,48,"Back",ice,true);
    if(live_z_open){z_screen();return;}
    Tune t=tuning_draft;
    char layer[24],value[24];
    label(89,33,tune_titles[tune_page],1,white);
    snprintf(layer,sizeof layer,"Layer %u",(unsigned)job.layer);
    right(311,32,layer,0,dim);
    if(tune_page){
        bool rule=tune_page==3,active=!rule || (t.rule && job.layer<job.layers);
        unsigned n=tune_page==1?t.speed:tune_page==2?t.nozzle:t.after;
        unsigned lo=tune_page==1?50:tune_page==2?205:max(1,(int)job.layer);
        unsigned hi=tune_page==1?100:tune_page==2?210:job.layers-1;
        if(rule)tune_key(7,59,305,48,job.layer<job.layers?rule_name(t):"Final layer",ice,job.layers>1 && job.layer<job.layers);
        else mid(160,89,tune_page==1?"50 to 100 percent":"205 to 210 C",0,dim);
        tune_key(7,115,86,56,"-",ice,active && n>lo);
        tune_key(226,115,86,56,"+",ice,active && n<hi);
        mid(160,152,active?num(n):"--",2,mint);
        tune_key(7,179,305,54,"Done",mint,true);
        return;
    }
    for(int i=0;i<4;i++){
        int x=7+(i%2)*156,y=58+i/2*60;
        bool on=i==2?job.layer<job.layers:i<3 || job.dynamic;
        box(x,y,149,55,9,tile);
        mid(x+74,y+19,i==3?"Live Z":tune_titles[i+1],0,on?white:dim);
        if(i==0)snprintf(value,sizeof value,"%u%%",(unsigned)t.speed);
        if(i==1)snprintf(value,sizeof value,"%u C",(unsigned)t.nozzle);
        if(i==2)snprintf(value,sizeof value,"%s",on?rule_name(t):"Final layer");
        if(i==3)trim_text(value,job.z_applied);
        mid(x+74,y+44,on||i==2?value:"--",1,on?ice:dim);
    }
    bool valid=can_tune() && tune_valid_for(t,job.layer,job.layers) && job.revision==tuning_rev;
    tune_key(7,179,149,54,"Reset",white,true);
    tune_key(163,179,149,54,valid?"Apply":"Locked",mint,valid);
}
static void tune_tap(int x,int y){
    if(y>=3 && y<51 && x>=6 && x<78){
        if(live_z_open){live_z_open=false;if(z_shortcut)tuning_open=false;}
        else if(tune_page)tune_page=0;
        else tuning_open=false;
        return;
    }
    if(!tuning_press || !can_tune() || job.seq!=tuning_seq || job.revision!=tuning_rev)return;
    if(live_z_open){
        if(x<6 || x>=314 || (x-6)%104>=100)return;
        int step=x<110?1:x<214?5:10;
        int delta=y>=78&&y<130?-step:y>=159&&y<211?step:0;
        if(delta && z_button(delta) && job_z(job.seq,job.revision,delta))tuning_press=false;
        return;
    }
    if(x<7 || x>=312)return;
    Tune *t=&tuning_draft;
    if(tune_page){
        if(y>=179 && y<233){tune_page=0;return;}
        if(tune_page==3 && y>=59 && y<107 && job.layers>1 && job.layer<job.layers){
            t->rule=(t->rule+1)%4;
            t->after=t->rule?max(1,max((int)job.layer,t->after)):0;
        }
        if(y<115 || y>=171)return;
        int d=x<93?-1:x>=226?1:0;
        if(!d)return;
        if(tune_page==1)t->speed=clamp(t->speed+5*d,50,100);
        else if(tune_page==2)t->nozzle=clamp(t->nozzle+d,205,210);
        else if(t->rule && job.layer<job.layers)
            t->after=clamp(t->after+d,max(1,(int)job.layer),job.layers-1);
        return;
    }
    if((x-7)%156>=149)return;
    if(y>=58 && y<173 && (y-58)%60<55){
        unsigned index=1+(x-7)/156+2*((y-58)/60);
        if(index<4){if(index!=3 || job.layer<job.layers)tune_page=index;}
        else if(job.dynamic){live_z_open=true;tuning_press=false;}
    }else if(y>=179 && y<233){
        if(x<156)*t=(Tune){100,210,0,0};
        else if(tune_valid_for(*t,job.layer,job.layers)){
            job_tune(tuning_seq,tuning_rev,*t);
            tuning_open=false;
        }
    }
}
