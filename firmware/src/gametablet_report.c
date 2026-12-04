#include "gametablet_report.h"
#include <string.h>
static void le(uint8_t*b,int o,uint16_t v){b[o]=v;b[o+1]=v>>8;}
void gametablet_build_report(const pen_state_t*s,bool t,uint8_t n,uint8_t b[27]){memset(b,0,27);b[2]=0x0f;b[3]=b[4]=b[5]=b[6]=0x80;b[13]=0x72;if(!t&&s&&s->pen_present){uint16_t x=s->x^(n&1),y=s->y^(n&1);b[11]=0x40;b[13]=s->tip_down?0xbb:0x72;b[15]=x>>8;b[16]=y>>8;b[17]=x;b[18]=y;}else{b[15]=b[16]=0x0f;b[17]=b[18]=0xff;}le(b,19,0x0200);le(b,21,0x0200);le(b,23,0x0200);le(b,25,0x0200);}
