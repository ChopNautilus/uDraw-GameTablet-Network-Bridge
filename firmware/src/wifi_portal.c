#include "wifi_portal.h"
#include "wifi_config.h"
#include "dhcp_server.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/watchdog.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define AP_SSID "uDraw-Pico-Setup"
#define AP_PASSWORD "udrawsetup"
static const char page[]="HTTP/1.1 200 OK\r\nContent-Type:text/html; charset=utf-8\r\nConnection:close\r\n\r\n<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'><title>uDraw Pico Setup</title><style>body{font-family:system-ui;background:#071728;color:#eef;margin:0;padding:24px}main{max-width:480px;margin:auto;background:#0d2944;padding:24px;border-radius:16px}input,button{box-sizing:border-box;width:100%;padding:13px;margin:7px 0;border-radius:8px;border:1px solid #28a9ff}button{background:#0797e8;color:white;font-weight:bold}small{color:#9bd5ff}</style><main><h1>uDraw Pico Wi-Fi Setup</h1><p>Enter the 2.4 GHz Wi-Fi network used by the PC or PS Vita sender.</p><form method=POST action=/save><label>Wi-Fi name (SSID)</label><input name=ssid maxlength=32 required><label>Password</label><input name=password type=password maxlength=63><button>Save and restart</button></form><small>The password is stored only in Pico flash.</small></main>";
static const char saved[]="HTTP/1.1 200 OK\r\nContent-Type:text/html; charset=utf-8\r\nConnection:close\r\n\r\n<!doctype html><meta name=viewport content='width=device-width'><body style='font-family:system-ui;background:#071728;color:white;padding:30px'><h1>Saved</h1><p>The Pico will restart and connect to the configured network.</p></body>";
static volatile bool restart_pending;
static int hexv(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
static void decode(char*d,size_t cap,const char*s,size_t n){size_t j=0;for(size_t i=0;i<n&&j+1<cap;i++){if(s[i]=='+')d[j++]=' ';else if(s[i]=='%'&&i+2<n){int a=hexv(s[i+1]),b=hexv(s[i+2]);if(a>=0&&b>=0){d[j++]=(char)((a<<4)|b);i+=2;}else d[j++]=s[i];}else d[j++]=s[i];}d[j]=0;}
static bool field(const char*body,const char*name,char*out,size_t cap){char key[24];snprintf(key,sizeof(key),"%s=",name);const char*p=strstr(body,key);if(!p)return false;p+=strlen(key);const char*e=strchr(p,'&');decode(out,cap,p,e?(size_t)(e-p):strlen(p));return true;}
static err_t sent_cb(void*arg,struct tcp_pcb*pcb,u16_t len){(void)arg;(void)len;tcp_close(pcb);return ERR_OK;}
static err_t recv_cb(void*arg,struct tcp_pcb*pcb,struct pbuf*p,err_t err){(void)arg;if(!p){tcp_close(pcb);return ERR_OK;}char req[768];size_t n=p->tot_len<sizeof(req)-1?p->tot_len:sizeof(req)-1;pbuf_copy_partial(p,req,n,0);req[n]=0;tcp_recved(pcb,p->tot_len);pbuf_free(p);const char*response=page;if(!strncmp(req,"POST /save ",11)){char ssid[33]={0},password[64]={0};char*body=strstr(req,"\r\n\r\n");if(body&&field(body+4,"ssid",ssid,sizeof(ssid))&&field(body+4,"password",password,sizeof(password))&&wifi_config_save(ssid,password)){response=saved;restart_pending=true;}}tcp_write(pcb,response,strlen(response),TCP_WRITE_FLAG_COPY);tcp_output(pcb);tcp_sent(pcb,sent_cb);return ERR_OK;}
static err_t accept_cb(void*arg,struct tcp_pcb*client,err_t err){(void)arg;if(err!=ERR_OK)return err;tcp_recv(client,recv_cb);return ERR_OK;}
bool wifi_portal_run(void){restart_pending=false;cyw43_arch_enable_ap_mode(AP_SSID,AP_PASSWORD,CYW43_AUTH_WPA2_AES_PSK);ip4_addr_t ip,mask,lease;IP4_ADDR(&ip,192,168,4,1);IP4_ADDR(&mask,255,255,255,0);IP4_ADDR(&lease,192,168,4,2);cyw43_arch_lwip_begin();netif_set_addr(&cyw43_state.netif[CYW43_ITF_AP],&ip,&mask,&ip);dhcp_server_t dhcp;bool dhcp_ok=dhcp_server_init(&dhcp,&ip,&lease);struct tcp_pcb*server=tcp_new_ip_type(IPADDR_TYPE_V4);bool http_ok=server&&tcp_bind(server,IP_ANY_TYPE,80)==ERR_OK;if(http_ok){server=tcp_listen_with_backlog(server,2);tcp_accept(server,accept_cb);}cyw43_arch_lwip_end();if(!dhcp_ok||!http_ok)return false;while(!restart_pending){sleep_ms(50);tight_loop_contents();}sleep_ms(1200);watchdog_reboot(0,0,0);while(true)tight_loop_contents();}
