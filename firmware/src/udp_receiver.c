#include "udp_receiver.h"
#include "diag_udp.h"
#include "pico/stdlib.h"
#include "lwip/udp.h"
#include <string.h>
static pen_state_t s;static volatile bool has;static uint32_t vc,bc,lc,lr;static bool hs;static uint16_t ls;
static volatile uint8_t gp_b0,gp_b1,gp_dpad=0x0F;static volatile uint32_t pen_packets,key_packets,key_last_ms;static bool pen_announced,key_announced;
static volatile uint16_t accel[3]={0x0200,0x0200,0x0200};static volatile uint32_t accel_last_ms;static volatile bool accel_seen;
static const uint8_t ping_packet[8]={'U','D','P','I','N','G','0','1'};
static const uint8_t pong_packet[8]={'U','D','P','O','N','G','0','1'};
static void send_pong(struct udp_pcb*p,const ip_addr_t*i,u16_t port){struct pbuf*r=pbuf_alloc(PBUF_TRANSPORT,sizeof(pong_packet),PBUF_RAM);if(!r)return;memcpy(r->payload,pong_packet,sizeof(pong_packet));udp_sendto(p,r,i,port);pbuf_free(r);}
static void cb(void*a,struct udp_pcb*p,struct pbuf*b,const ip_addr_t*i,u16_t port){
 (void)a;uint32_t now=to_ms_since_boot(get_absolute_time());
 if(b&&b->tot_len==8){uint8_t q[8];if(pbuf_copy_partial(b,q,8,0)==8&&memcmp(q,ping_packet,8)==0){send_pong(p,i,port);pbuf_free(b);return;}}
 if(b&&b->tot_len==8){uint8_t q[8];if(pbuf_copy_partial(b,q,8,0)==8&&q[0]=='A'&&q[1]=='M'){for(int j=0;j<3;j++)accel[j]=(uint16_t)q[2+j*2]|((uint16_t)q[3+j*2]<<8);accel_last_ms=now;accel_seen=true;pbuf_free(b);return;}}
   if(b&&b->tot_len==5){uint8_t k[5];if(pbuf_copy_partial(b,k,5,0)==5&&k[0]=='K'&&k[1]=='Y'){gp_b0=k[2];gp_b1=k[3];gp_dpad=k[4]&0x0F;key_packets++;key_last_ms=now;if(!key_announced){key_announced=true;diag_log("V17.1 UDP KEY FIRST b0=%02X b1=%02X dpad=%X",gp_b0,gp_b1,gp_dpad);}else{diag_log("V17.1 UDP KEY n=%lu b0=%02X b1=%02X dpad=%X",(unsigned long)key_packets,gp_b0,gp_b1,gp_dpad);}pbuf_free(b);return;}}
 uint8_t d[16];pen_state_t x;bool ok=b&&b->tot_len==16&&pbuf_copy_partial(b,d,16,0)==16&&protocol_decode(d,16,&x);
 if(ok){if(hs){uint16_t e=ls+1,q=x.sequence-e;if(x.sequence!=e&&q<0x8000)lc+=q;}ls=x.sequence;hs=true;s=x;lr=now;vc++;pen_packets++;has=true;if(!pen_announced){pen_announced=true;diag_log("V17.1 UDP PEN FIRST seq=%u x=%u y=%u flags=%02X pressure=%02X",x.sequence,x.x,x.y,x.flags,x.pressure);}}else bc++;if(b)pbuf_free(b);
}
bool udp_receiver_init(uint16_t port){struct udp_pcb*p=udp_new_ip_type(IPADDR_TYPE_ANY);if(!p)return false;if(udp_bind(p,IP_ANY_TYPE,port)!=ERR_OK)return false;udp_recv(p,cb,NULL);return true;}
bool udp_receiver_read_latest(pen_state_t*out,uint32_t*v,uint32_t*b,uint32_t*l,uint32_t*last){if(v)*v=vc;if(b)*b=bc;if(l)*l=lc;if(last)*last=lr;if(!has)return false;*out=s;return true;}
void udp_receiver_get_gamepad(uint8_t*b0,uint8_t*b1,uint8_t*dpad){uint32_t now=to_ms_since_boot(get_absolute_time());if(key_packets&&now-key_last_ms>1500u){gp_b0=gp_b1=0;gp_dpad=0x0F;}if(b0)*b0=gp_b0;if(b1)*b1=gp_b1;if(dpad)*dpad=gp_dpad;}
void udp_receiver_diag_periodic(uint32_t now){static uint32_t next;if((int32_t)(now-next)<0)return;next=now+2000u;diag_log("V17.1 UDP STATUS pen=%lu key=%lu bad=%lu last_pen_age=%lu",(unsigned long)pen_packets,(unsigned long)key_packets,(unsigned long)bc,(unsigned long)(has?now-lr:0));}

void udp_receiver_get_accel(uint16_t out[3]){uint32_t now=to_ms_since_boot(get_absolute_time());bool fresh=accel_seen&&(uint32_t)(now-accel_last_ms)<=500u;for(int j=0;j<3;j++)out[j]=fresh?accel[j]:0x0200;}
