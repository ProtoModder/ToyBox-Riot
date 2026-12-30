// Standalone UI shared by the panel and WebAssembly preview. No hardware commands.
#include "ui.h"
#include "font.h"
Net net;
int sdConnected,sdFree,laptop;
bool using_card(void){return sdConnected&&!laptop;}
static bool files_ready(void){return using_card()||net.state==ONLINE;}
Catalog catalog;
Ui ui={.screen=PRINT_STATUS,.lastx=-1};
uint16_t pixels[W*BAND];
static int base;
typedef uint16_t Color;
#define RGB(c) (Color)((((c)>>8)&0xf800)|(((c)>>5)&0x7e0)|(((c)>>3)&31))
typedef struct {Color bg,card,primary,secondary,warn,fg,muted,d;} Palette;
#include "palette.h"
_Static_assert(sizeof(palette)/sizeof(palette[0])==ALPHA_THEME_COUNT,"theme count advertised to dashboard");
int themeId;
int choose_theme(int id){
    if((unsigned)id>=sizeof(palette)/sizeof(palette[0]))return 0;
    themeId=id;return 1;
}
#define ink (palette[themeId].bg)
#define tile (palette[themeId].card)
#define mint (palette[themeId].primary)
#define ice (palette[themeId].secondary)
#define amber (palette[themeId].warn)
#define white (palette[themeId].fg)
#define dim (palette[themeId].muted)
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int mag(int x){return x<0?-x:x;}
static int sq(int x){return x*x;}
static int clamp(int x,int l,int h){return max(l,min(x,h));}
static void dot(int x,int y,Color c){
    if((unsigned)x<W && (unsigned)(y-base)<BAND) pixels[(y-base)*W+x]=c;
}
static void box(int x,int y,int w,int h,int r,Color c){
    for(int j=max(y,base);j<min(y+h,base+BAND);j++){
        int cut=0,dy=max(0,max(y+r-j-1,j-y-h+r));
        while(cut<r && sq(r-cut-1)+sq(dy)>r*r)cut++;
        for(int i=max(0,x+cut);i<min(W,x+w-cut);i++)pixels[(j-base)*W+i]=c;
    }
}
static void disc(int x,int y,int r,Color c){
    for(int j=max(base,y-r);j<=min(base+BAND-1,y+r);j++)
        for(int i=x-r;i<=x+r;i++)if(sq(i-x)+sq(j-y)<=sq(r))dot(i,j,c);
}
static void stroke(int x,int y,int a,int b,int r,Color c){
    if(min(y,b)>base+BAND+r || max(y,b)<base-r)return;
    int d=max(1,max(mag(x-a),mag(y-b)));
    for(int i=0;i<=d;i++)disc(x+(a-x)*i/d,y+(b-y)*i/d,r,c);
}
static Color blend(Color a,Color b,int k){
    int m=15-k;
    return ((((a>>11)*m+(b>>11)*k+7)/15)<<11)|
           (((((a>>5)&63)*m+((b>>5)&63)*k+7)/15)<<5)|
           (((a&31)*m+(b&31)*k+7)/15);
}
static const Glyph *glyph(int f,unsigned char c){
    return glyphs+95*f+((c>=32 && c<=126)?c-32:0);
}
static int width(const char*s,int f){
    int w=0;
    while(*s) w+=glyph(f,*s++)->adv;
    return w;
}
static void label(int x,int y,const char*s,int f,Color c){
    if(y+9<base||y-32>=base+BAND)return;
    for(;*s;s++){
        const Glyph*g=glyph(f,*s);
        int top=y+g->y;
        for(int j=max(0,base-top);j<min(g->h,base+BAND-top);j++){
            for(int i=0;i<g->w;i++){
                int v=j*g->w+i,k=(atlas[g->off+(v>>1)]>>((v&1)?0:4))&15;
                int a=x+g->x+i;
                if(k && (unsigned)a<W){
                    Color *p=pixels+(j+top-base)*W+a;
                    *p=blend(*p,c,k);
                }
            }
        }
        x+=g->adv;
    }
}
static void mid(int x,int y,const char*s,int f,Color c){label(x-width(s,f)/2,y,s,f,c);}
static void right(int x,int y,const char*s,int f,Color c){label(x-width(s,f),y,s,f,c);}
static char digits[16];
static const char*num(int n){
    char *p=digits+15;
    int m=mag(n);
    *p=0;
    do{*--p='0'+m%10;m/=10;}while(m);
    if(n<0)*--p='-';
    return p;
}
static void chev(int x,int y,int d,Color c){
    stroke(x,y-5,x+5*d,y,1,c);stroke(x,y+5,x+5*d,y,1,c);
}
static void check(int x,int y,Color c){
    stroke(x-7,y,x-2,y+5,1,c);stroke(x-2,y+5,x+7,y-5,1,c);
}
static void heading(const char *s){
    box(6,3,58,48,12,tile);chev(37,26,-1,white);
    label(71,34,s,2,white);
}
static void signal_icon(int x,int y,Color c){
    for(int i=0;i<4;i++)box(x+7*i,y-6-i*5,5,6+i*5,2,c);
}
static void target(int x,int y,int r,Color bg,Color c){
    disc(x,y,r,c);disc(x,y,r-2,bg);disc(x,y,4,c);
    for(int i=-1;i<=1;i+=2){
        stroke(x+i*(r-4),y,x+i*(r+3),y,1,c);
        stroke(x,y+i*(r-4),x,y+i*(r+3),1,c);
    }
}
static void layer(int x,int y,int r,Color c){
    for(int j=-r/2;j<=r/2;j++){
        int half=r-mag(j)*2;
        if((unsigned)(y+j-base)<BAND)
            for(int i=-half;i<=half;i++)dot(x+i,y+j,c);
    }
}
static void folder(int x,int y,Color c){
    box(x,y,12,7,2,c);box(x,y+4,25,15,3,c);
    box(x+3,y+7,19,9,1,themeId?ink:RGB(0x184349));
}
// The same two-by-two tile layout serves Motion, Settings and Macros.
static int tile_index(int x,int y){
    if(x<7 || x>=312 || y<58 || y>=232 || (x-7)%156>=149 || (y-58)%90>=84)return -1;
    return 2*((y-58)/90)+(x-7)/156;
}
static void status_strip(int y);
#include "skins.h"
#include "cyber.h"
#include "riot.h"
#include "print_screen.h"
static void home(void){
    if(themeId==THEME_RIOT){riot_home();return;}
    if(themeId>=25){cyber_home();return;}
    if(themeId){skin_home();return;}
    layer(25,27,13,RGB(0x258c82));layer(25,22,13,ink);layer(25,21,13,mint);
    label(46,31,"Alpha Link",2,white);
    const char *tags[]={"Starting","Joining","Online","Offline","Wi-Fi error"};
    bool ok=net.state==ONLINE;
    Color status=ok?mint:amber;
    box(202,8,106,30,15,ok?RGB(0x143932):RGB(0x402f22));
    disc(216,23,4,status);mid(262,28,tags[net.state],0,status);
    status_strip(50);
    for(int i=0;i<4;i++){
        int x=12+(i%2)*153,y=87+(i/2)*75;
        box(x,y,143,68,13,i==0?RGB(0x184349):tile);
        chev(x+121,y+21,1,i==0?mint:dim);
        label(x+13,y+55,keys[i],1,white);
        icon(i,x+24,y+20,i%2?ice:mint,i==0?RGB(0x184349):tile);
    }
    if(files_ready())label(79,141,num(catalog.total),0,mint);
}
static void trim_label(int x,int y,int w,const char *s,int f,Color c){
    if(width(s,f)<=w){label(x,y,s,f,c);return;}
    char cut[76];
    int n=0,px=width("...",f);
    while(s[n] && n<71 && (px+=glyph(f,s[n])->adv)<=w){cut[n]=s[n];n++;}
    cut[n++]='.';cut[n++]='.';cut[n++]='.';cut[n]=0;label(x,y,cut,f,c);
}
static void files(void){
    heading(using_card()?"SD files":"Files");
    if(sdConnected){
        box(183,3,131,48,12,tile);
        mid(246,32,using_card()?"Laptop >":"SD card >",1,mint);
    }
    if(!files_ready() || catalog.detail || catalog.index!=ui.index || !catalog.total){
        bool off=!files_ready();
        folder(147,92,mint);
        mid(160,148,off?"Laptop offline":catalog.total?"Loading files":"No uploads yet",2,white);
        mid(160,177,off?"Reconnecting automatically":"Send G-code from OrcaSlicer",0,dim);
        return;
    }
    if(!sdConnected){right(267,32,num(catalog.total),0,mint);right(303,32,"files",0,dim);}
    for(int i=0;i<3 && 3*ui.index+i<catalog.total;i++){
        int y=52+46*i;
        const Item *it=catalog.row+i;
        box(8,y+2,304,43,10,tile);
        layer(32,y+3+21,10,themeId?ice:RGB(0x228778));layer(32,y+19,10,mint);
        trim_label(52,y+27,221,it->name,1,white);chev(286,y+21,1,dim);
    }
    int pages=(catalog.total+2)/3;
    box(8,192,105,46,12,tile);box(207,192,105,46,12,tile);
    mid(58,218,"Prev",1,ui.index?mint:dim);mid(262,218,"Next",1,ui.index+1<pages?mint:dim);
    right(150,218,num(ui.index+1),1,white);mid(160,218,"/",1,dim);label(170,218,num(pages),1,white);
}
static void detail(void){
    heading(using_card()?"Print file":"File review");
    PlanInfo info={0};
    bool ready=using_card()&&catalog.detail&&job_prepared(ui.file);
    bool checked=ready && card_plan_details(ui.file,&info);
    right(302,32,ready?"PLA 210 C":using_card()?"On SD":"On laptop",0,mint);
    if(arming && ready){
        mid(160,78,"Start supervised print?",2,white);
        trim_label(15,105,290,catalog.row[0].name,0,ice);
        mid(160,132,"Empty plate, clear travel, PLA loaded",0,white);
        mid(160,155,reading.temp>=4500?"Hot nozzle / Keep hands clear":checked && info.stats.fan_requested?"PLA 210 C / Slicer fan control":"Stay here with power in reach",0,amber);
        box(8,180,138,52,11,tile);mid(77,212,"Go back",1,white);
        box(153,180,159,52,11,blend(ink,amber,4));mid(232,212,"Heat + print",1,amber);
        return;
    }
    if(!files_ready() || !catalog.detail){
        mid(160,127,files_ready()?"Loading details":"Laptop offline",2,white);
        mid(160,159,"Touch start only",1,amber);return;
    }
    const Item *it=catalog.row;
    trim_label(15,77,290,it->name,1,white);
    box(12,92,100,96,13,tile);
    if(catalog.thumb){
        for(int y=max(104,base);y<min(base+BAND,184);y++)for(int x=0;x<EDGE;x++)
            dot(x+22,y,catalog.tiledata[(y-104)*EDGE+x]);
    }else{
        layer(62,129,19,themeId?ice:RGB(0x258c82));layer(62,122,19,mint);
        mid(62,167,"No image",0,dim);
    }
    const char *labels[]={using_card()?"Size":"Est. time","Layers",ready?"Estimate":using_card()?"Storage":"Filament"};
    char estimate[16];
    if(checked)duration_label(estimate,info.stats.seconds);
    const char *values[]={it->duration,checked?num(info.stats.layers):ready?"150":it->layers,
        checked?estimate:ready?"1h 11m 48s":it->filament};
    for(int i=0;i<3;i++){
        int y=113+i*35;
        label(125,y,labels[i],0,dim);
        const char *v=values[i][0]?values[i]:"--";
        int w=width(v,0);
        trim_label(max(193,303-w),y,110,v,0,white);
    }
    if(using_card()){
        box(10,191,300,47,10,blend(ink,mint,3));
        mid(160,222,job.phase!=JOB_IDLE?"View status":"Print",1,mint);
    }else mid(160,222,"Saved on laptop",1,mint);
}
void accept_catalog(const Catalog *incoming){
    catalog=*incoming;
    ui.index=catalog.index;
    if(ui.screen==DETAIL && !catalog.detail){ui.screen=FILES;ui.file[0]=0;}
}
static void row(int y,const char *key,const char *val){
    label(20,y,key,0,dim);right(299,y,val,1,white);
    box(20,y+11,280,1,0,tile);
}
static void network(void){
    heading("Network");
    if(net.signal)signal_icon(271,37,ice);
    row(76,"Printer IP",net.ip[0]?net.ip:"Waiting");
    row(108,"Laptop","192.0.2.10");
    row(140,"Wi-Fi (dBm)",net.signal?num(net.signal):"--");
    row(172,"Replies",num(net.checks));
    box(8,190,304,44,12,tile);
    mid(160,218,net.state==ONLINE?"Bridge online":"Waiting for Bridge",1,net.state==ONLINE?mint:amber);
}
static void info(void){
    heading("Device info");
    // Known primaries independent of theme. The letters identify the
    // expected channels even on panels wired in the opposite order.
    static const Color primary[]={RGB(0xff0000),RGB(0x00ff00),RGB(0x0000ff)};
    static const char *const channel[]={"R","G","B"};
    for(int i=0;i<3;i++){
        int x=214+32*i;
        box(x,13,28,27,6,primary[i]);
        mid(x+14,32,channel[i],0,i==2?RGB(0xffffff):RGB(0x000000));
    }
    row(76,"Firmware","Alpha Link 0.9.21-p5");
    row(109,"SD free (MiB)",sdConnected?num(sdFree):"Offline");
    row(142,"Controller","ESP32-D0WD");
    row(175,"Touch map",ui.saved?"Saved":ui.custom?"This session":"Default");
    mid(160,217,"Touch start only",1,amber);
}
static const int tx[]={40,280,280,40},ty[]={78,78,200,200};
static const int cx[]={28,291,291,28},cy[]={28,28,211,211};
static void touch(void){
    heading("Touch test");
    right(303,32,ui.saved?"Saved":ui.custom?"Session":"Default",0,dim);
    for(int i=0;i<4;i++){
        if(ui.hits&(1<<i)){disc(tx[i],ty[i],22,mint);check(tx[i],ty[i],ink);}
        else target(tx[i],ty[i],21,ink,ice);
    }
    if(ui.hits==15)mid(160,90,"Passed",3,mint);
    else mid(160,87,"Tap all 4 targets",1,white);
    if(ui.lastx<0)mid(160,133,"Press, then release",0,dim);
    else{
        label(100,135,"X",0,dim);right(146,135,num(ui.lastx),1,white);
        label(172,135,"Y",0,dim);right(220,135,num(ui.lasty),1,white);
        target(ui.lastx,ui.lasty,7,ink,amber);
    }
    box(82,174,156,53,14,tile);mid(160,206,"Calibrate",1,mint);
}
static void calibrate(void){
    int i=ui.step;
    target(cx[i],cy[i],17,ink,mint);
    mid(160,77,ui.invalid?"Try again":"Calibrate touch",2,white);
    mid(160,111,"Tap the crosshair",1,mint);
    const char* stages[]={"1 of 4","2 of 4","3 of 4","4 of 4"};
    mid(160,139,stages[i],1,white);
    mid(160,173,"Wait 25s to cancel",0,dim);
}
static void setup_screen(void){
    const char *title=net.setup==3?"Connected":net.setup==2?"Connecting...":net.setup==4?"Try again":net.setup==5?"Save failed":"Wi-Fi setup";
    label(12,24,title,2,white);
    right(306,24,"Use a browser",0,ice);
    if(net.setup==3){
        box(12,64,296,114,12,tile);
        mid(160,96,"Printer IP",1,dim);
        mid(160,131,net.ip,2,mint);
        mid(160,161,"Closing setup network",0,white);
        return;
    }
    box(10,37,300,89,10,tile);
    label(20,60,"Join",0,dim);right(298,60,net.hotspot,1,white);
    label(20,87,"Open",0,dim);right(298,87,"https://192.168.4.1",1,white);
    label(20,114,"Setup code",0,dim);right(298,114,net.code,2,mint);
    mid(160,146,"Check certificate SHA-256",0,ice);
    for(int j=0;j<4;j++)mid(160,166+j*19,net.fingerprint[j],0,white);
}
void render(int band){
    base=band;
    for(int i=0;i<W*BAND;i++)pixels[i]=ink;
    if(net.setup){setup_screen();return;}
    switch(ui.screen){
        case FILES: files();break;
        case DETAIL: detail();break;
        case HOME: home();break;
        case PRINT_STATUS: print_status();break;
        case NETWORK: network();break;
        case INFO: info();break;
        case TOUCH: touch();break;
        case CAL: calibrate();break;
    }
}

// The same bounds guard both new fits and records loaded after a reset.
Mapping map={300,300,3600,3600,1};
bool valid_map(const Mapping *m){
    if(m->swap!=0 && m->swap!=1)return false;
    if(m->x0 < -1200 || m->x0>5200 || m->y0 < -1200 || m->y0>5200)return false;
    if(m->dx < -5100 || m->dx>5100 || m->dy < -5400 || m->dy>5400)return false;
    return mag(m->dx)>=1700 && mag(m->dy)>=1600 &&
        m->x0+m->dx>=-1200 && m->x0+m->dx<=5200 &&
        m->y0+m->dy>=-1200 && m->y0+m->dy<=5200;
}
bool apply_map(const Mapping *m){
    if(!valid_map(m))return false;
    map=*m;ui.custom=ui.saved=1;return true;
}
static int raw[4][2];
static bool fit(void){
    Mapping m;
    m.swap=mag(raw[1][1]-raw[0][1])>mag(raw[1][0]-raw[0][0]);
    int a=m.swap,b=1-a;
    int l=(raw[0][a]+raw[3][a])/2,r=(raw[1][a]+raw[2][a])/2;
    int t=(raw[0][b]+raw[1][b])/2,d=(raw[2][b]+raw[3][b])/2;
    if(mag(r-l)<1500 || mag(d-t)<1300)return false;
    m.dx=(r-l)*319/263;m.dy=(d-t)*239/183;
    m.x0=l-m.dx*28/319;m.y0=t-m.dy*28/239;
    for(int i=0;i<4;i++){
        if(mag((raw[i][a]-m.x0)*319/m.dx-cx[i])>17 ||
           mag((raw[i][b]-m.y0)*239/m.dy-cy[i])>16)return false;
    }
    if(!valid_map(&m))return false;
    map=m;ui.custom=1;ui.saved=0;ui.pending=1;return true;
}
static void go(int screen,uint32_t now){
    plate_page=plate_arm=0;panel_menu=MENU_ROOT;
    tuning_open=tuning_press=live_z_open=false;
    confirming=arming=false;tools_prompt=0;mac_mode=MAC_NONE;present_prompt=present_press=false;
    if(screen!=DETAIL)ui.file[0]=0;
    ui.screen=screen;ui.step=0;ui.invalid=0;ui.hits=0;ui.lastx=-1;
    ui.limit=now+25000;
}
static bool tap(int a,int b,uint32_t now){
    int x=clamp(((map.swap?b:a)-map.x0)*319/map.dx,0,319);
    int y=clamp(((map.swap?a:b)-map.y0)*239/map.dy,0,239);
    ui.taps=(ui.taps+1)%1000000;
    if(ui.screen==CAL){
        raw[ui.step][0]=a;raw[ui.step][1]=b;
        ui.invalid=0;ui.limit=now+25000;
        if(++ui.step==4){
            if(fit())go(TOUCH,now);
            else {ui.step=0;ui.invalid=1;}
        }
        return true;
    }
    if(ui.screen==DETAIL && arming){
        if((int32_t)(confirm_until-now)>19000 && x>=153 && y>=180)return true;
        arming=false;
        if(y>=180 && y<232 && x>=153 && x<312 && (int32_t)(confirm_until-now)>0 &&
           using_card() && catalog.detail && job.phase==JOB_IDLE &&
           job_command(JOB_START,job.seq,ui.file))go(PRINT_STATUS,now);
    }else if(ui.screen==PRINT_STATUS){
        status_tap(x,y,now);
    }else if(ui.screen==HOME){
        menu_tap(x,y,now);
    }else if(x<67 && y<51){
        bool settings=ui.screen==NETWORK || ui.screen==TOUCH || ui.screen==INFO;
        go(settings?PRINT_STATUS:ui.screen==DETAIL?FILES:HOME,now);
        if(settings)panel_menu=MENU_SETUP;
    }else if(ui.screen==DETAIL && y>=191 && y<238 && x>=10 && x<310 && using_card() && catalog.detail){
        if(job.phase==JOB_IDLE && job_prepared(ui.file)){
            arming=true;confirm_until=now+20000;
        }else if(job.phase!=JOB_IDLE || job_command(JOB_OPEN,job.seq,ui.file))go(PRINT_STATUS,now);
    }else if(ui.screen==FILES && sdConnected && y>=3 && y<51 && x>=183 && x<314){
        laptop=!laptop;ui.index=0;ui.file[0]=0;
    }else if(ui.screen==FILES && files_ready() && !catalog.detail && catalog.index==ui.index){
        if(y>=192 && y<238){
            if(x>=8 && x<113 && ui.index)ui.index--;
            if(x>=207 && x<312 && 3*(ui.index+1)<catalog.total)ui.index++;
        }else if(y>=52 && y<190 && x>=8 && x<312 && (y-52)%46>=2 && (y-52)%46<45){
            int i=(y-52)/46;
            if(i<3 && 3*ui.index+i<catalog.total){
                for(int k=0;k<16;k++)ui.file[k]=catalog.row[i].id[k];
                ui.file[16]=0;go(DETAIL,now);
            }
        }
    }else if(ui.screen==TOUCH){
        ui.lastx=x;ui.lasty=y;
        if(y>=170 && x>=80 && x<240)go(CAL,now);
        else for(int i=0;i<4;i++)
            if(sq(x-tx[i])+sq(y-ty[i])<=sq(34))ui.hits|=1<<i;
    }
    return true;
}
bool tick_ui(uint32_t ms,bool down,int rawx,int rawy){
    static int n,up,x,y;
    static unsigned start_phase,start_screen;
    static bool held;
    if(present_prompt && (mac_seq!=job.seq || !present_ready() || (int32_t)(ms-confirm_until)>=0)){
        n=0;held=down;present_prompt=present_press=false;if(present_direct)mac_mode=MAC_NONE;return true;
    }
    if(mac_mode==MAC_REVIEW && (int32_t)(ms-confirm_until)>=0){
        n=0;held=down;mac_press=false;mac_mode=MAC_NONE;return true;
    }
    if(net.setup){tuning_open=tuning_press=false;present_prompt=present_press=false;mac_mode=MAC_NONE;arming=confirming=false;tools_prompt=0;step_on_press=false;return false;}
    if((confirming || arming || tools_prompt) && (int32_t)(ms-confirm_until)>=0){n=0;held=down;arming=confirming=false;tools_prompt=0;return true;}
    if(plate_arm && (int32_t)(ms-plate_until)>=0){plate_arm=0;n=0;held=down;return true;}
    static uint32_t start;
    if(ui.screen==CAL && (int32_t)(ms-ui.limit)>=0){
        go(HOME,ms);n=0;held=down;return true;
    }
    if(down){
        up=0;
        if(held)return false;
        if(!n || (n==1 && (mag(rawx-x)>170 || mag(rawy-y)>170))){
            start_phase=job.phase;start_screen=ui.screen;
            plate_press=plate_page && job.phase==JOB_IDLE;plate_seq=job.seq;
            present_press=present_prompt && mac_seq==job.seq && present_ready() && (int32_t)(confirm_until-ms)<=19000;
            mac_press=mac_mode==MAC_REVIEW && (int32_t)(confirm_until-ms)<=19000 &&
                macro_ready(panel_bank.items[mac_index].steps[mac_step]);
            step_on_press=ui.screen==PRINT_STATUS && can_step();press_session=job.seq;
            scan_press=ui.screen==PRINT_STATUS && scan_ready() && scan_released;
            tuning_press=tuning_open;
            x=rawx;y=rawy;start=ms;n=1;
        }else if(n<5){
            x=(x*n+rawx)/(n+1);y=(y*n+rawy)/(n+1);n++;
        }
        if(!plate_page && ui.screen!=CAL && !confirming && !arming && !tools_prompt && !mac_mode && job.phase==JOB_IDLE && ms-start>=2000 && n>=2){
            go(CAL,ms);held=true;n=0;return true;
        }
        return false;
    }
    if(!n && !held && ui.screen==PRINT_STATUS && scan_ready())scan_released=true;
    if(up<2)up++;
    if(up<2)return false;
    held=false;
    int was=n;n=0;
    if(tuning_press && !tuning_open){tuning_press=false;return false;}
    // A single key may switch between Pause and Resume during a touch.
    if(was>=2 && (start_phase!=job.phase || start_screen!=ui.screen || press_session!=job.seq))return false;
    return was>=2 && tap(x,y,ms);
}
#ifdef PREVIEW
static uint16_t frame[W*H];
uintptr_t artwork(void){
    for(int i=0;i<60;i+=BAND){
        base=i;for(int j=0;j<W*BAND;j++)pixels[j]=ink;
        if(themeId==THEME_RIOT)riot_banner();
        else if(themeId>=25)cyber_motif(themeId);else motif(themeId);
        for(int j=0;j<W*BAND;j++)frame[i*W+j]=pixels[j];
    }
    return (uintptr_t)frame;
}
uintptr_t screen(void){
    for(int i=0;i<H;i+=BAND){
        render(i);
        for(int j=0;j<W*BAND;j++)frame[i*W+j]=pixels[j];
    }
    return (uintptr_t)frame;
}
uintptr_t input_frame(void){return (uintptr_t)&catalog;}
int request_index(void){return ui.index;}
uintptr_t request_id(void){return (uintptr_t)ui.file;}
void online(int value){net.state=value?ONLINE:OFFLINE;}
int reload_map(int valid){Mapping stored=map;ui.custom=ui.saved=0;if(!valid)stored.dx=0;return apply_map(&stored);}
int page(void){return ui.screen;}
int hits(void){return ui.hits;}
int calibrated(void){return ui.custom;}
void preview(void){
    net.state=ONLINE;net.signal=-54;net.checks=17;
    const char *p="192.0.2.20";
    for(int i=0;p[i];i++)net.ip[i]=p[i];
}
#endif
