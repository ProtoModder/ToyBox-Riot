// Host-only, simulated UART. Run from this directory.
#define main bench_main
#include "../LinkFix/bench.c"
#undef main
#include "home_json.h"
static void replay(const char *wire,const char *expected,unsigned left){
    strcpy(home,wire);
    us=ix=unread=0;
    v.seq++;
    bool ok=send_line("G28");
    assert(ok==!strcmp(expected,"accepted"));
    assert(!strcmp(saved_home.result,expected)&&saved_home.job_seq==v.seq);
    assert(saved_home.written==4&&saved_home.pending==(int)left&&unread==left);
    assert(saved_home.received==strlen(wire)-left);
    assert(!memcmp(saved_home.raw,wire,saved_home.received));
    char json[2048];
    size_t used=home_json(json,sizeof(json),&saved_home);
    assert(used>0 && used==strlen(json));
    puts(json);
}
int main(void){
    char captured[256],s[256],out[2048];
    assert(home_json(out,sizeof(out),&saved_home)>0&&!strcmp(out,"{\"result\":null}"));
    // Rejected 0.8.5 prefix. The pending 12 bytes were never captured.
    const char rejected[]="echo:busy: processing\r\necho:busy: processing\r\nX:80.00 Y:80.00 Z:0.00 E:1.03 Count X:7529 Y:7529 Z:0\r\n";
    replay(rejected,"timeout",0);
    strcpy(s,rejected);strcat(s,"ok P15 B31\r\n"); // simulated acknowledgment
    replay(s,"accepted",0);
    assert(saved_home.acknowledged && saved_home.reported);
    strcpy(s,rejected);strcat(s,"Error: halted\r\n");
    replay(s,"controller_error",0);
    assert(!reset_report(strstr(rejected,"X:80.")));
    const char *fields[]={"-0.80","27.56","0.00","1.03","-0.81","27.57","1.0","1.030","01.03","1e03","1.03X","-","1.","NaN","1.03 ok"};
    for(unsigned i=0;i<sizeof(fields)/sizeof(*fields);i++){
        snprintf(s,sizeof(s),"X:80.00 Y:80.00 Z:0.00 E:%s Count X:7529 Y:7529 Z:0\r\n",fields[i]);
        assert(home_report(s)==(i<4));
    }
    strcpy(s,rejected);strstr(s,"X:80")[2]='7';strcat(s,"ok P15 B31\r\n");
    replay(s,"position_mismatch",12);
    fixture("G28.reply",captured);
    replay(captured,"accepted",0);
    assert(saved_home.lines==5&&saved_home.busy==3&&saved_home.reported&&saved_home.acknowledged);
    HomeTrace copy=saved_home;
    assert(send_line("G90")&&!memcmp(&copy,&saved_home,sizeof(copy)));
    strcpy(s,captured);strstr(s,"7529")[3]='8';
    replay(s,"position_mismatch",12);
    replay("ok P15 B31\r\n","ack_without_position",0);
    replay("Error: Homing failed\r\n","controller_error",0);
    replay("ok P15\r\n","invalid_ack",0);
    replay("Resend: 2\r\n","unexpected_line",0);
    strcpy(s,captured);strcat(s,"ok\r\n");
    replay(s,"after_ack_not_idle",4);
    assert(saved_home.acknowledged&&saved_home.reported);
    assert(!send_line("G28")&&!strcmp(saved_home.result,"before_not_idle")&&saved_home.written==-1);
    strcpy(s,captured);strcpy(strstr(s,"ok "),strstr(captured,"X:"));
    replay(s,"duplicate_position",12);
    replay("","timeout",0);
    assert(saved_home.elapsed_ms>=20000);
    memset(s,'A',160);s[160]=0;
    replay(s,"line_too_long",0);
    strcpy(home,captured);ix=unread=0;
    inject_event=1;
    assert(!send_line("G28")&&saved_home.event==3&&!strcmp(saved_home.result,"before_uart_event"));
    inject_event=2;
    assert(!send_line("G28")&&saved_home.event==3&&!strcmp(saved_home.result,"rx_uart_event"));
    assert(saved_home.received==1&&saved_home.raw[0]=='e');
    inject_event=0;ix=unread=0;inject_short=1;
    assert(!send_line("G28")&&saved_home.written==1&&!strcmp(saved_home.result,"short_write"));
    inject_short=0;inject_read=1;
    assert(!send_line("G28")&&!strcmp(saved_home.result,"read_error"));
    ix=unread=0;inject_read=0;inject_nul=1;
    assert(!send_line("G28")&&saved_home.received==1&&saved_home.raw[0]==0&&!strcmp(saved_home.result,"nul_byte"));
    inject_nul=0;
    memset(saved_home.raw,255,HOME_BYTES);
    saved_home.received=HOME_BYTES+1;saved_home.lines=HOME_LINES+1;
    memset(saved_home.line_ms,255,sizeof(saved_home.line_ms));
    assert(!home_json(out,16,&saved_home));
    assert(home_json(out,sizeof(out),&saved_home)>0);
    puts(out);
    return 0;
}
