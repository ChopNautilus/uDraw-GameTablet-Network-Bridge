#include "dhcp_server.h"
#include "lwip/udp.h"
#include "lwip/pbuf.h"
#include <string.h>
#define DHCP_SERVER_PORT 67
#define DHCP_CLIENT_PORT 68
#define OPT_MSG_TYPE 53
#define OPT_REQ_IP 50
#define OPT_SERVER_ID 54
#define DHCP_DISCOVER 1
#define DHCP_OFFER 2
#define DHCP_REQUEST 3
#define DHCP_ACK 5
#pragma pack(push,1)
typedef struct{uint8_t op,htype,hlen,hops;uint32_t xid;uint16_t secs,flags;uint32_t ciaddr,yiaddr,siaddr,giaddr;uint8_t chaddr[16],sname[64],file[128];uint32_t cookie;uint8_t options[312];} dhcp_msg_t;
#pragma pack(pop)
static uint8_t opt_type(const dhcp_msg_t*m,size_t n){size_t i=0;while(i+1<n){uint8_t o=m->options[i++];if(o==255)break;if(o==0)continue;uint8_t l=m->options[i++];if(i+l>n)break;if(o==OPT_MSG_TYPE&&l==1)return m->options[i];i+=l;}return 0;}
static void reply(dhcp_server_t*s,struct udp_pcb*pcb,const dhcp_msg_t*req,uint8_t type){dhcp_msg_t r;memset(&r,0,sizeof(r));r.op=2;r.htype=1;r.hlen=6;r.xid=req->xid;r.flags=req->flags;r.yiaddr=ip4_addr_get_u32(&s->lease);r.siaddr=ip4_addr_get_u32(&s->server);memcpy(r.chaddr,req->chaddr,16);r.cookie=PP_HTONL(0x63825363);uint8_t*o=r.options;*o++=53;*o++=1;*o++=type;*o++=54;*o++=4;memcpy(o,&s->server.addr,4);o+=4;*o++=51;*o++=4;uint32_t lease=PP_HTONL(86400);memcpy(o,&lease,4);o+=4;*o++=1;*o++=4;uint32_t mask=PP_HTONL(0xFFFFFF00);memcpy(o,&mask,4);o+=4;*o++=3;*o++=4;memcpy(o,&s->server.addr,4);o+=4;*o++=6;*o++=4;memcpy(o,&s->server.addr,4);o+=4;*o++=255;size_t len=(uint8_t*)o-(uint8_t*)&r;struct pbuf*p=pbuf_alloc(PBUF_TRANSPORT,len,PBUF_RAM);if(!p)return;memcpy(p->payload,&r,len);ip_addr_t bcast;IP_ADDR4(&bcast,255,255,255,255);udp_sendto(pcb,p,&bcast,DHCP_CLIENT_PORT);pbuf_free(p);}
static void recv_cb(void*arg,struct udp_pcb*pcb,struct pbuf*p,const ip_addr_t*a,u16_t port){(void)a;(void)port;dhcp_server_t*s=arg;if(!p||p->tot_len<240){if(p)pbuf_free(p);return;}dhcp_msg_t m;memset(&m,0,sizeof(m));size_t n=p->tot_len>sizeof(m)?sizeof(m):p->tot_len;pbuf_copy_partial(p,&m,n,0);pbuf_free(p);if(m.cookie!=PP_HTONL(0x63825363))return;uint8_t t=opt_type(&m,n-240);if(t==DHCP_DISCOVER)reply(s,pcb,&m,DHCP_OFFER);else if(t==DHCP_REQUEST)reply(s,pcb,&m,DHCP_ACK);}
bool dhcp_server_init(dhcp_server_t*s,const ip4_addr_t*server,const ip4_addr_t*lease){memset(s,0,sizeof(*s));s->server=*server;s->lease=*lease;s->pcb=udp_new_ip_type(IPADDR_TYPE_V4);if(!s->pcb)return false;if(udp_bind(s->pcb,IP_ANY_TYPE,DHCP_SERVER_PORT)!=ERR_OK){udp_remove(s->pcb);s->pcb=NULL;return false;}udp_recv(s->pcb,recv_cb,s);return true;}
void dhcp_server_deinit(dhcp_server_t*s){if(s&&s->pcb){udp_remove(s->pcb);s->pcb=NULL;}}
