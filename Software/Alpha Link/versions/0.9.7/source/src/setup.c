// Temporary onboarding. The open AP never hosts the normal file API.
// Setup runs before the station worker starts Moonraker or contacts the laptop.
#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
#include <stdlib.h>
#include "setup.h"
#include "ui.h"
#include "provision.h"
#include "setup_page.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_https_server.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_rom_uart.h"
#include "nvs.h"
#include "lwip/sockets.h"
#include "mbedtls/pk.h"
#include "mbedtls/oid.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/sha256.h"
#include "mbedtls/platform_util.h"

#define AP_ADDR "192.168.4.1"
#define ORIGIN "https://" AP_ADDR
#define MINUTE 60000000LL
#define BOOT_CMD "ALPHA-WIFI-SETUP\n"
#define CLEAR(x) mbedtls_platform_zeroize(&(x),sizeof(x))
enum { IDLE, WAITING, TESTING, FAILED, NOSAVE, SAVED, CANCEL };
static Net banner;
static bool attempted;
static atomic_int state;
static atomic_bool acquired;
static int64_t deadline, blocked;
static unsigned misses;
static Profile candidate;
static esp_netif_t *ap;
static httpd_handle_t landing,tls;

static bool read_saved(Profile *p){
    nvs_handle_t n;
    if(nvs_open("alphawifi",NVS_READONLY,&n)!=ESP_OK)return false;
    size_t size=sizeof(*p);
    bool ok=nvs_get_blob(n,"profile1",p,&size)==ESP_OK && size==sizeof(*p) && profile_valid(p);
    nvs_close(n);
    return ok;
}
static bool persist(void){
    Profile checked={0};
    nvs_stats_t stats;
    nvs_handle_t n;
    bool ok=nvs_get_stats(NULL,&stats)==ESP_OK && stats.free_entries>=80 &&
        nvs_open("alphawifi",NVS_READWRITE,&n)==ESP_OK;
    if(ok){
        ok=nvs_set_blob(n,"profile1",&candidate,sizeof(candidate))==ESP_OK && nvs_commit(n)==ESP_OK;
        nvs_close(n);
        ok=ok && read_saved(&checked) && memcmp(&checked,&candidate,sizeof(candidate))==0;
    }
    CLEAR(checked);
    return ok;
}
static bool select_profile(const Profile *p){
    wifi_config_t c={0};
    memcpy(c.sta.ssid,p->ssid,p->len);
    memcpy(c.sta.password,p->password,p->passlen);
    c.sta.threshold.authmode=p->open?WIFI_AUTH_OPEN:WIFI_AUTH_WPA2_PSK;
    c.sta.pmf_cfg.capable=true;
    c.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
    bool ok=esp_wifi_set_config(WIFI_IF_STA,&c)==ESP_OK;
    CLEAR(c);
    return ok;
}
void wifi_select_saved(void){
    Profile p={0};
    if(read_saved(&p))select_profile(&p);
    CLEAR(p);
}

// Each provisioning session creates its own P-256 certificate after Wi-Fi
// has started. No signing key is stored in the application or on the SD card.
static int rng(void *ctx,unsigned char *buf,size_t n){
    esp_fill_random(buf,n);return 0;
}
static bool start_tls(void){
    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    mbedtls_x509write_cert cert;
    mbedtls_x509write_crt_init(&cert);
    unsigned char der[1024],priv[384],hash[32],serial[16];
    esp_fill_random(serial,sizeof(serial));serial[0]=(serial[0]&0x3f)|0x40;
    const unsigned char san[]={0x30,0x06,0x87,0x04,192,168,4,1};
    const char *subject="CN=Alpha Link Setup";
    bool ok=false;
    if(mbedtls_pk_setup(&key,mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY))||
       mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1,mbedtls_pk_ec(key),rng,NULL))goto done;
    mbedtls_x509write_crt_set_version(&cert,MBEDTLS_X509_CRT_VERSION_3);
    mbedtls_x509write_crt_set_subject_key(&cert,&key);
    mbedtls_x509write_crt_set_issuer_key(&cert,&key);
    mbedtls_x509write_crt_set_md_alg(&cert,MBEDTLS_MD_SHA256);
    if(mbedtls_x509write_crt_set_serial_raw(&cert,serial,sizeof(serial)) ||
       mbedtls_x509write_crt_set_subject_name(&cert,subject) ||
       mbedtls_x509write_crt_set_issuer_name(&cert,subject) ||
       mbedtls_x509write_crt_set_validity(&cert,"20250101000000","20491231235959") ||
       mbedtls_x509write_crt_set_basic_constraints(&cert,0,-1) ||
       mbedtls_x509write_crt_set_extension(&cert,MBEDTLS_OID_SUBJECT_ALT_NAME,MBEDTLS_OID_SIZE(MBEDTLS_OID_SUBJECT_ALT_NAME),0,san,sizeof(san)))goto done;
    int k=mbedtls_pk_write_key_der(&key,priv,sizeof(priv));
    int c=mbedtls_x509write_crt_der(&cert,der,sizeof(der),rng,NULL);
    if(k<=0||c<=0||mbedtls_sha256(der+sizeof(der)-c,c,hash,0))goto done;
    for(int i=0;i<32;i++)snprintf(banner.fingerprint[i/8]+(i%8)*2,3,"%02X",hash[i]);
    httpd_ssl_config_t cfg=HTTPD_SSL_CONFIG_DEFAULT();
    cfg.httpd.max_open_sockets=1;
    cfg.httpd.max_uri_handlers=2;
    cfg.httpd.stack_size=14336;
    cfg.httpd.lru_purge_enable=true;
    cfg.httpd.recv_wait_timeout=4;
    cfg.httpd.send_wait_timeout=4;
    cfg.httpd.uri_match_fn=httpd_uri_match_wildcard;
    cfg.servercert=der+sizeof(der)-c;
    cfg.servercert_len=c;
    cfg.prvtkey_pem=priv+sizeof(priv)-k;
    cfg.prvtkey_len=k;
    ok=httpd_ssl_start(&tls,&cfg)==ESP_OK;
done:
    CLEAR(priv);
    mbedtls_pk_free(&key);
    mbedtls_x509write_crt_free(&cert);
    return ok;
}

static bool from_ap(httpd_req_t *r){
    int fd=httpd_req_to_sockfd(r);
    struct sockaddr_in local={0},peer={0};socklen_t n=sizeof(local);
    return !getsockname(fd,(struct sockaddr*)&local,&n) && local.sin_addr.s_addr==inet_addr(AP_ADDR) &&
        !getpeername(fd,(struct sockaddr*)&peer,&n) && (ntohl(peer.sin_addr.s_addr)>>8)==0xc0a804;
}
static esp_err_t send_result(httpd_req_t *r,const char *status,const char *type,const char *data){
    httpd_resp_set_status(r,status);
    httpd_resp_set_type(r,type);
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"Referrer-Policy","no-referrer");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'none'; connect-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; form-action 'none'; frame-ancestors 'none'; base-uri 'none'");
    if(strcmp(status,"200 OK"))httpd_resp_set_hdr(r,"Connection","close");
    esp_err_t sent=httpd_resp_sendstr(r,data);
    return strcmp(status,"200 OK")?ESP_FAIL:sent;
}
#define TEXT(code,msg) send_result(r,code,"text/plain; charset=utf-8",msg)
static bool header(httpd_req_t *r,const char *name,const char *expected){
    char buf[80];
    return httpd_req_get_hdr_value_str(r,name,buf,sizeof(buf))==ESP_OK && !strcmp(buf,expected);
}
static esp_err_t intro(httpd_req_t *r){
    if(!from_ap(r)||!header(r,"Host",AP_ADDR))return ESP_FAIL;
    // Never receive settings on plaintext HTTP.
    return send_result(r,"200 OK","text/html; charset=utf-8",
        "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<body style='font:18px/1.5 system-ui;background:#091622;color:#f1f6fb;padding:8%'>"
        "<h2>Alpha Link</h2>Use the HTTPS address shown on the printer. "
        "Compare the certificate SHA-256 fingerprint with the printer display before continuing."
        "<p><a style='color:#6cf5ca' href='" ORIGIN "/'>Open Wi-Fi setup</a></p>");
}
static esp_err_t scan(httpd_req_t *r){
    int s=atomic_load(&state);
    if(s==TESTING||s==WAITING||s==SAVED||s==CANCEL)return TEXT("409 Conflict","busy");
    wifi_scan_config_t cfg={.scan_time.active={.min=50,.max=110}};
    if(esp_wifi_scan_start(&cfg,true)!=ESP_OK)return TEXT("503 Unavailable","scan");
    uint16_t n=18;
    wifi_ap_record_t *rows=calloc(n,sizeof(*rows));
    char *out=calloc(1,2050);
    if(!rows||!out||esp_wifi_scan_get_ap_records(&n,rows)!=ESP_OK){
        esp_wifi_clear_ap_list();free(rows);free(out);return TEXT("503 Unavailable","scan");
    }
    // Hex for untrusted SSID bytes prevents script, markup or JSON injection.
    unsigned pos=0;
    for(int i=0;i<n;i++){
        wifi_ap_record_t *a=rows+i;
        if(!a->ssid[0])continue;
        unsigned mode=2;
        if(a->authmode==WIFI_AUTH_OPEN)mode=0;
        if(a->authmode==WIFI_AUTH_WPA2_PSK || a->authmode==WIFI_AUTH_WPA_WPA2_PSK ||
           a->authmode==WIFI_AUTH_WPA3_PSK || a->authmode==WIFI_AUTH_WPA2_WPA3_PSK)mode=1;
        pos+=snprintf(out+pos,18,"%d %u ",a->rssi,mode);
        for(int j=0;j<32&&a->ssid[j];j++)pos+=snprintf(out+pos,3,"%02x",a->ssid[j]);
        out[pos++]='\n';
    }
    esp_err_t sent=TEXT("200 OK",out);
    free(rows);free(out);return sent;
}

static esp_err_t serve(httpd_req_t *r){
    int64_t now=esp_timer_get_time();
    if(!from_ap(r)||!header(r,"Host",AP_ADDR)||now>=deadline)return ESP_FAIL;
    if(r->method==HTTP_GET){
        if(strcmp(r->uri,"/"))return TEXT("404 Not Found","missing");
        return send_result(r,"200 OK","text/html; charset=utf-8",portal_page);
    }
    if(!header(r,"Origin",ORIGIN)||httpd_req_get_hdr_value_len(r,"Transfer-Encoding")||
       httpd_req_get_hdr_value_len(r,"Content-Encoding"))return TEXT("403 Forbidden","denied");
    if(now<blocked)return TEXT("429 Too Many Requests","slow");
    if(!header(r,"X-Setup-Code",banner.code)){
        if(++misses>=5){blocked=now+30000000LL;misses=0;}
        return TEXT("403 Forbidden","code");
    }
    misses=0;
    int s=atomic_load(&state);
    if(!strcmp(r->uri,"/scan")&&!r->content_len)return scan(r);
    if(!strcmp(r->uri,"/status")&&!r->content_len){
        if(s==SAVED){
            char reply[36];
            snprintf(reply,sizeof(reply),"saved %s",banner.ip);
            return TEXT("200 OK",reply);
        }
        return TEXT("200 OK",s==FAILED?"failed":s==NOSAVE?"nosave":s==IDLE?"idle":"testing");
    }
    if(s==TESTING||s==WAITING||s==SAVED||s==CANCEL)return TEXT("409 Conflict","busy");
    if(!strcmp(r->uri,"/cancel")&&!r->content_len){
        atomic_store(&state,CANCEL);
        return TEXT("200 OK","cancelled");
    }
    if(strcmp(r->uri,"/connect")||!header(r,"Content-Type","application/octet-stream")||
       r->content_len<4||r->content_len>98||deadline-now<35000000LL)
        return TEXT("400 Bad Request","invalid");
    uint8_t data[98];
    size_t off=0;
    while(off<r->content_len){
        int n=httpd_req_recv(r,(char*)data+off,r->content_len-off);
        if(n<=0){CLEAR(data);return ESP_FAIL;}
        off+=n;
    }
    bool ok=unpack_profile(&candidate,data,off);
    CLEAR(data);
    if(!ok){CLEAR(candidate);return TEXT("400 Bad Request","invalid");}
    atomic_store(&state,WAITING);
    return TEXT("200 OK","testing");
}
static bool routes(void){
    httpd_uri_t req={.uri="/*",.handler=serve,.method=HTTP_GET};
    if(httpd_register_uri_handler(tls,&req)!=ESP_OK)return false;
    req.method=HTTP_POST;
    if(httpd_register_uri_handler(tls,&req)!=ESP_OK)return false;
    httpd_config_t plain=HTTPD_DEFAULT_CONFIG();
    plain.stack_size=4096;
    plain.lru_purge_enable=true;plain.max_open_sockets=1;
    plain.recv_wait_timeout=2;plain.send_wait_timeout=2;
    req=(httpd_uri_t){.uri="/",.handler=intro,.method=HTTP_GET};
    if(httpd_start(&landing,&plain)==ESP_OK)httpd_register_uri_handler(landing,&req);
    return true;
}
static void got_ip(void *ctx,esp_event_base_t base,int32_t id,void *data){
    ip_event_got_ip_t *ev=data;
    if(ev && ev->esp_netif==ctx && ev->ip_info.ip.addr)atomic_store(&acquired,true);
}
static bool confirmed(esp_netif_t *station){
    wifi_ap_record_t record={0};
    esp_netif_ip_info_t ip={0};
    if(!atomic_load(&acquired)||!esp_netif_is_netif_up(station)||
       esp_netif_get_ip_info(station,&ip)!=ESP_OK||!ip.ip.addr||
       esp_wifi_sta_get_ap_info(&record)!=ESP_OK||
       strnlen((char*)record.ssid,32)!=candidate.len||
       memcmp(record.ssid,candidate.ssid,candidate.len)||
       ((record.authmode==WIFI_AUTH_OPEN)!=(bool)candidate.open))return false;
    snprintf(banner.ip,sizeof(banner.ip),IPSTR,IP2STR(&ip.ip));
    return true;
}
static void run_setup(esp_netif_t *station,QueueHandle_t updates,bool usb){
    attempted=true;
    esp_event_handler_instance_t handler=NULL;
    wifi_config_t original={0},options={0};
    if(esp_wifi_get_config(WIFI_IF_STA,&original)!=ESP_OK)return;
    esp_wifi_disconnect();
    esp_wifi_stop();
    ap=esp_netif_create_default_wifi_ap();
    if(!ap)goto out;
    options.ap.authmode=WIFI_AUTH_OPEN;
    options.ap.max_connection=1;
    options.ap.channel=6;
    options.ap.beacon_interval=100;
    options.ap.ssid_len=snprintf((char*)options.ap.ssid,32,"AlphaLink-%04X",(unsigned)(esp_random()&65535));
    memcpy(banner.hotspot,options.ap.ssid,options.ap.ssid_len);
    banner.state=JOIN;banner.setup=1;
    if(esp_wifi_set_mode(WIFI_MODE_APSTA)!=ESP_OK||
       esp_wifi_set_config(WIFI_IF_AP,&options)!=ESP_OK||esp_wifi_start()!=ESP_OK)goto out;
    if(esp_event_handler_instance_register(IP_EVENT,IP_EVENT_STA_GOT_IP,got_ip,station,&handler)!=ESP_OK)goto out;
    snprintf(banner.code,sizeof(banner.code),"%08u",(unsigned)(esp_random()%100000000u));
    deadline=esp_timer_get_time()+10*MINUTE;
    if(!start_tls()||!routes())goto out;
    printf("Alpha WiFi | setup ready | printing disabled\n");
    // USB recovery requires the exact startup command. Automatic setup never
    // puts the code on serial. No Wi-Fi credential is sent over USB.
    if(usb){
        printf("ALPHA-LOCAL %s %s %s%s%s%s\n",banner.hotspot,banner.code,
               banner.fingerprint[0],banner.fingerprint[1],banner.fingerprint[2],banner.fingerprint[3]);
        fflush(stdout);
    }
    int64_t join_until=0,finish=0;
    int was=-1;
    while(esp_timer_get_time()<deadline){
        int64_t now=esp_timer_get_time();
        int s=atomic_load(&state);
        if(s!=was){
            banner.setup=s==SAVED?3:s==TESTING?2:s==FAILED?4:s==NOSAVE?5:1;
            xQueueOverwrite(updates,&banner);
            was=s;
        }
        if(s==CANCEL){vTaskDelay(pdMS_TO_TICKS(900));break;}
        if(s==WAITING){
            atomic_store(&acquired,false);
            bool ok=select_profile(&candidate) && esp_wifi_connect()==ESP_OK;
            if(!ok)CLEAR(candidate);
            join_until=now+22000000LL;
            atomic_store(&state,ok?TESTING:FAILED);
        }else if(s==TESTING){
            if(confirmed(station)){
                bool saved=persist();
                CLEAR(candidate);
                if(!saved)esp_wifi_disconnect();
                finish=now+9000000LL;
                atomic_store(&state,saved?SAVED:NOSAVE);
            }else if(now>=join_until){
                esp_wifi_disconnect();CLEAR(candidate);
                atomic_store(&state,FAILED);
            }
        }else if(s==SAVED && now>=finish)break;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
out:
    // Remove the radio first so no client can hold the portal open on timeout.
    esp_wifi_stop();
    if(landing)httpd_stop(landing);
    if(tls)httpd_ssl_stop(tls);
    if(handler)esp_event_handler_instance_unregister(IP_EVENT,IP_EVENT_STA_GOT_IP,handler);
    if(ap)esp_netif_destroy_default_wifi(ap);
    CLEAR(candidate);CLEAR(banner);
    bool saved=atomic_load(&state)==SAVED;
    printf("Alpha WiFi | setup closed | %s\n",saved?"saved":"unchanged");
    if(esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK)esp_restart();
    {
        esp_wifi_set_config(WIFI_IF_STA,&original);
        if(saved)wifi_select_saved();
    }
    CLEAR(original);
    if(esp_wifi_start()!=ESP_OK)esp_restart();
    Net n={.state=JOIN};
    xQueueOverwrite(updates,&n);
}

void wifi_boot_setup(esp_netif_t *station,QueueHandle_t updates){
    wifi_config_t c={0};
    bool saved=esp_wifi_get_config(WIFI_IF_STA,&c)==ESP_OK && c.sta.ssid[0];
    CLEAR(c);
    // UART0 is the local USB bridge. Only the boot window accepts this
    // exact command and no parameters. It cannot supply a network or password.
    int match=0;
    bool requested=false;
    printf("Alpha WiFi | boot window\n");fflush(stdout);
    for(int i=0;saved&&i<105&&!requested;i++){
        uint8_t ch;
        for(int j=0;j<64 && !esp_rom_output_rx_one_char(&ch);j++){
            if(ch==BOOT_CMD[match])match++;
            else match=(ch=='A');
            if(!BOOT_CMD[match]){requested=true;break;}
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    if(setup_due(saved,requested,attempted,false,0))run_setup(station,updates,requested);
}
void wifi_unreachable_setup(esp_netif_t *station,QueueHandle_t updates){
    if(setup_due(true,false,attempted,false,60))run_setup(station,updates,false);
}
