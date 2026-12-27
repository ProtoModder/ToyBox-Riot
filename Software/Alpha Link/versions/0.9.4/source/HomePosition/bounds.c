#define main bench_main
#include "../LinkFix/bench.c"
#undef main
int main(void) {
 char s[120];
 unsigned good=0,bad=0;
 for(int i=-10000; i<=10000; ++i){
    unsigned n=i<0?-i:i;
    snprintf(s,sizeof s,"X:80.00 Y:80.00 Z:0.00 E:%s%u.%02u Count X:7529 Y:7529 Z:0\r\n",i<0?"-":"",n/100,n%100);
    assert(home_report(s)==(i>=-80 && i<=2756));
    assert(reset_report(s)==(i==0));
    if(home_report(s))good++;else bad++;
 }
 const char *ok="X:80.00 Y:80.00 Z:0.00 E:1.03 Count X:7529 Y:7529 Z:0\r\n";
 assert(home_report(ok));
 for(int i=0; i<strlen(ok); ++i){
    strcpy(s,ok);s[i]=0;assert(!home_report(s));
    if(i>=25&&i<=28)continue;
    strcpy(s,ok);s[i]=s[i]=='0'?'1':'0';assert(!home_report(s));
 }
 printf("PASS 20001 E reports (%u inside, %u outside), reset E, altered coordinates and step counts, truncation\n",good,bad);
 return 0;
}
