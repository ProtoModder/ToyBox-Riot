// 320 x 240 read-only status page. History only contains received samples.
static PrintView reading;
static int trend[60];
static unsigned trend_count;

bool ui_readings(PrintView v) {
    bool valid=v.state==MON_LIVE||v.state==MON_TEMP;
    bool changed=reading.state!=v.state || reading.samples!=v.samples;
    if(!valid)trend_count=0;
    if(valid && (reading.samples!=v.samples||!trend_count)){
        if(trend_count&&v.samples!=reading.samples+1)trend_count=0;
        if(trend_count==60){
            for(int i=1;i<60;i++)trend[i-1]=trend[i];
            trend_count--;
        }
        trend[trend_count++]=v.temp;
    }
    reading=v;
    return changed && ui.screen==PRINT_STATUS && !net.setup;
}
static char *pair_digit(char *p,unsigned n){
    *p++=(char)('0'+(n/10)%10);*p++=(char)('0'+n%10);return p;
}
static void duration_label(char *s,unsigned seconds){
    unsigned h=seconds/3600;
    if(h>999){
        const char *a="999h+";
        while(*a)*s++=*a++;
    }else{
        if(h>=100)*s++=(char)('0'+h/100);
        s=pair_digit(s,h);*s++=':';
        s=pair_digit(s,(seconds/60)%60);*s++=':';
        s=pair_digit(s,seconds%60);
    }
    *s=0;
}
static void temperature_label(char *s,int centi){
    int v=(mag(centi)+5)/10;
    if(centi<0&&v)*s++='-';
    const char *a=num(v/10);
    while(*a)*s++=*a++;
    *s++='.';*s++=(char)('0'+v%10);*s=0;
}
static void nozzle(int x,int y,Color c,Color bg){
    box(x-5,y-9,11,3,1,c);box(x-3,y-6,7,3,0,c);
    box(x-8,y-3,17,7,1,c);box(x-4,y-1,4,2,0,bg);
    for(int i=0;i<5;i++)box(x-5+i,y+4+i,11-2*i,1,0,c);
}
static void clock_icon(int x,int y,Color c,Color bg){
    ring(x,y,9,c,bg);stroke(x,y,x,y-4,1,c);stroke(x,y,x+3,y+2,1,c);
}
static void status_strip(int y){
    box(10,y,300,26,6,blend(ink,mint,2));
    clock_icon(29,y+13,mint,blend(ink,mint,2));
    label(48,y+18,"Print status",0,mint);
    right(279,y+18,"View only",0,white);chev(291,y+13,1,mint);
}
static void temperature_trend(void){
    int x0=71,y0=142,w=226,h=29;
    label(22,161,"60 s",0,dim);
    line(60,142,60,170,blend(tile,dim,4));
    Color grid=blend(tile,dim,4);
    for(int i=0;i<3;i++)for(int j=0;j<w;j+=5)box(x0+j,y0+i*14,2,1,0,grid);
    if(!trend_count)return;
    int low=trend[0],high=low;
    for(unsigned i=1;i<trend_count;i++){low=min(low,trend[i]);high=max(high,trend[i]);}
    int span=max(1000,high-low+300);
    low=(low+high-span)/2;
    int x=0,y=0;
    for(unsigned i=0;i<trend_count;i++){
        int px=x0+(60-(int)trend_count+(int)i)*(w-1)/59;
        int py=y0+h-1-(trend[i]-low)*(h-1)/span;
        if(i){
            for(int j=x;j<px;j++){
                int yy=y+(py-y)*(j-x)/(px-x);
                box(j,yy,1,y0+h-yy,0,blend(tile,mint,2));
            }
            stroke(x,y,px,py,1,mint);
        }
        x=px;y=py;
    }
    disc(x,y,4,mint);disc(x,y,1,tile);
}
static void print_status(void){
    bool thermal=reading.state==MON_LIVE||reading.state==MON_TEMP;
    bool clock=reading.state==MON_LIVE;
    const char *state=clock?"Live":thermal?"Temp only":reading.state==MON_FAULT?"Fault":
        reading.state==MON_LOST?"Offline":"Waiting";
    Color led=clock?mint:amber;
    layer(23,26,13,ice);layer(23,22,13,ink);layer(23,19,13,mint);
    label(45,31,"Print status",2,white);
    int sw=width(state,0)+34;
    box(309-sw,9,sw,28,14,blend(ink,led,2));
    disc(322-sw,23,4,led);right(297,28,state,0,led);
    box(10,45,300,136,15,tile);
    box(158,59,1,64,0,blend(tile,dim,4));
    nozzle(31,65,mint,tile);label(47,71,"Hotend",1,white);
    clock_icon(181,65,ice,tile);label(198,71,"Print time",1,white);
    char t[18]="--",elapsed[16]="--:--:--";
    if(thermal)temperature_label(t,reading.temp);
    if(clock)duration_label(elapsed,reading.seconds);
    int font=width(t,3)<100?3:2;
    label(21,103,t,font,thermal?mint:dim);
    int deg=21+width(t,font)+6;
    ring(deg,87,3,thermal?mint:dim,tile);label(deg+4,102,"C",1,thermal?mint:dim);
    // Fixed cell widths keep seconds and separators stationary as digits change.
    int dx=170;
    for(const char *digit=elapsed;*digit;digit++){
        char c[2]={*digit,0};
        int cell=*digit==':'?8:15;
        mid(dx+cell/2,103,c,2,clock?ice:dim);
        dx+=cell;
    }
    if(!thermal)label(22,124,"Target  --",0,dim);
    else if(!reading.target)label(22,124,"Target off",0,dim);
    else{
        temperature_label(t,reading.target);
        label(22,124,"Target",0,dim);label(76,124,t,0,dim);
        int d=79+width(t,0);ring(d,114,2,dim,tile);label(d+3,124,"C",0,dim);
    }
    label(171,124,"Printing disabled",0,dim);
    if(thermal)temperature_trend();
    else mid(160,161,reading.state==MON_FAULT?"Controller fault":reading.state==MON_LOST?"Controller disconnected":"Connecting to controller",0,amber);
    for(int i=0;i<2;i++){
        int x=i?164:10;
        box(x,189,146,43,12,i?blend(ink,ice,3):blend(ink,mint,3));
        if(i)folder(x+27,201,ice);
        else for(int j=0;j<3;j++)box(x+25,202+7*j,22,3,1,mint);
        mid(x+88,217,i?"Files":"Menu",1,white);
    }
}
