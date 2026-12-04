#include "diag_udp.h"
#include "pico/cyw43_arch.h"
#include "lwip/udp.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
static struct udp_pcb*q;static ip_addr_t dst;static uint16_t port;static uint32_t seq;
bool diag_udp_init(uint16_t p){q=udp_new_ip_type(IPADDR_TYPE_V4);port=p;if(!q)return false;IP4_ADDR(ip_2_ip4(&dst),255,255,255,255);ip_set_option(q,SOF_BROADCAST);return true;}
void diag_log(const char*f,...){char b[240];int n=snprintf(b,sizeof(b),"UDRAWDBG %lu ",(unsigned long)seq++);va_list a;va_start(a,f);vsnprintf(b+n,sizeof(b)-n,f,a);va_end(a);size_t z=strnlen(b,sizeof(b));struct pbuf*p=pbuf_alloc(PBUF_TRANSPORT,z,PBUF_RAM);if(!p)return;memcpy(p->payload,b,z);cyw43_arch_lwip_begin();udp_sendto(q,p,&dst,port);cyw43_arch_lwip_end();pbuf_free(p);}
