#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/motion.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <psp2/ime_dialog.h>
#include <psp2/apputil.h>
#include <psp2/common_dialog.h>
#include <vita2d.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#define PORT 31337
#define CONFIG_PATH "ux0:data/udraw-vita/config.txt"
#define NET_MEM_SIZE (1*1024*1024)
#define TOUCH_W 1920
#define TOUCH_H 1088
typedef enum {SCREEN_MENU,SCREEN_IP,SCREEN_HELP,SCREEN_LIVE} screen_t;
static screen_t screen=SCREEN_MENU;static char pico_ip[16]="192.168.1.100";static int selected,sockfd=-1;static struct sockaddr_in dst;static uint16_t seq;static void*net_mem;static vita2d_pgf*font;static vita2d_texture*help_texture;static FILE*startup_log;static int vita2d_ok,net_ok;static bool pico_alive;static uint64_t last_ping_ms,last_pong_ms;static uint16_t ime_input[32],ime_initial[32],ime_title[32];static int ime_active;static int ime_option;static int tilt_speed=1;
static void log_step(const char*m){if(!startup_log){sceIoMkdir("ux0:data/udraw-vita",0777);startup_log=fopen("ux0:data/udraw-vita/startup.log","a");}if(startup_log){fprintf(startup_log,"%s\n",m);fflush(startup_log);}}
static void log_code(const char*n,int c){if(!startup_log)log_step("00 log opened");if(startup_log){fprintf(startup_log,"%s: 0x%08X\n",n,(unsigned)c);fflush(startup_log);}}
static uint16_t crc16(const uint8_t*d,size_t n){uint16_t c=0xFFFF;for(size_t i=0;i<n;i++){c^=(uint16_t)d[i]<<8;for(int j=0;j<8;j++)c=(c&0x8000)?(uint16_t)((c<<1)^0x1021):(uint16_t)(c<<1);}return c;}

static uint64_t now_ms(void){return sceKernelGetProcessTimeWide()/1000u;}
static void service_pico_ping(void){
 if(sockfd<0||!net_ok){pico_alive=false;return;}
 uint64_t now=now_ms();
 if(now-last_ping_ms>=500u){static const char ping[8]={'U','D','P','I','N','G','0','1'};sendto(sockfd,ping,sizeof(ping),0,(struct sockaddr*)&dst,sizeof(dst));last_ping_ms=now;}
 for(;;){char reply[16];struct sockaddr_in from;socklen_t from_len=sizeof(from);int n=recvfrom(sockfd,reply,sizeof(reply),MSG_DONTWAIT,(struct sockaddr*)&from,&from_len);if(n<=0)break;if(n==8&&memcmp(reply,"UDPONG01",8)==0&&from.sin_addr.s_addr==dst.sin_addr.s_addr){last_pong_ms=now;pico_alive=true;}}
 if(now-last_pong_ms>1500u)pico_alive=false;
}
static void send_pen(uint16_t x,uint16_t y,uint8_t flags,uint8_t pressure){
 if(sockfd<0)return;
 uint8_t b[16]={0};
 b[0]='U';b[1]='D';b[2]=1;b[3]=1;
 b[4]=(uint8_t)(seq>>8);b[5]=(uint8_t)seq;
 b[6]=flags;b[7]=0;
 b[8]=(uint8_t)(x>>8);b[9]=(uint8_t)x;
 b[10]=(uint8_t)(y>>8);b[11]=(uint8_t)y;
 b[12]=pressure;b[13]=0;
 uint16_t c=crc16(b,14);b[14]=(uint8_t)(c>>8);b[15]=(uint8_t)c;
 seq++;sendto(sockfd,b,16,0,(struct sockaddr*)&dst,sizeof(dst));
}
static void send_keys(uint8_t b0,uint8_t b1,uint8_t dpad){if(sockfd<0)return;uint8_t k[5]={'K','Y',b0,b1,(uint8_t)(dpad&0x0F)};sendto(sockfd,k,5,0,(struct sockaddr*)&dst,sizeof(dst));}
/* v1.3: four user-selectable tilt sensitivities, v1.2 orientation. */
static const float tilt_scales[4]={8.0f,16.0f,24.0f,32.0f};
static float motion_filtered[3];static bool motion_filter_valid=false;
static uint16_t motion_axis(float g){float n=512.0f+g*tilt_scales[tilt_speed-1];if(!(n>=0.0f))return 0;if(n>1023.0f)return 1023;return (uint16_t)(n+0.5f);}
static void send_motion(void){if(sockfd<0)return;SceMotionState m;if(sceMotionGetState(&m)<0)return;float a[3]={-m.acceleration.x,-m.acceleration.y,m.acceleration.z};uint8_t pkt[8]={'A','M',0,0,0,0,0,0};for(int i=0;i<3;i++){if(!motion_filter_valid)motion_filtered[i]=a[i];else motion_filtered[i]=motion_filtered[i]*0.8f+a[i]*0.2f;uint16_t value=motion_axis(motion_filtered[i]);pkt[2+i*2]=(uint8_t)value;pkt[3+i*2]=(uint8_t)(value>>8);}motion_filter_valid=true;sendto(sockfd,pkt,sizeof(pkt),0,(struct sockaddr*)&dst,sizeof(dst));}
static void save_ip(void){sceIoMkdir("ux0:data/udraw-vita",0777);FILE*f=fopen(CONFIG_PATH,"w");if(f){fprintf(f,"%s\n",pico_ip);fclose(f);}}
static void load_ip(void){FILE*f=fopen(CONFIG_PATH,"r");if(f){if(fgets(pico_ip,sizeof(pico_ip),f))pico_ip[strcspn(pico_ip,"\r\n")]=0;fclose(f);}}
static int net_init_safe(void){int rc=sceSysmoduleLoadModule(SCE_SYSMODULE_NET);log_code("04 load NET",rc);if(rc<0)return rc;net_mem=memalign(4096,NET_MEM_SIZE);if(!net_mem)return-1;memset(net_mem,0,NET_MEM_SIZE);SceNetInitParam p={.memory=net_mem,.size=NET_MEM_SIZE,.flags=0};rc=sceNetInit(&p);log_code("06 sceNetInit",rc);if(rc<0)return rc;rc=sceNetCtlInit();log_code("07 sceNetCtlInit",rc);if(rc<0)return rc;sockfd=socket(AF_INET,SOCK_DGRAM,0);log_code("08 socket",sockfd);if(sockfd<0)return sockfd;net_ok=1;return 0;}
static void set_dst(void){memset(&dst,0,sizeof(dst));dst.sin_family=AF_INET;dst.sin_port=htons(PORT);inet_pton(AF_INET,pico_ip,&dst.sin_addr);}
static void ascii_to_u16(const char*s,uint16_t*d,size_t m){size_t i=0;for(;s[i]&&i+1<m;i++)d[i]=(uint8_t)s[i];d[i]=0;}
static void u16_to_ascii(const uint16_t*s,char*d,size_t m){size_t i=0;for(;s[i]&&i+1<m;i++)d[i]=(s[i]<128)?(char)s[i]:'?';d[i]=0;}
static bool valid_ipv4(const char*ip){struct in_addr a;return ip&&*ip&&inet_pton(AF_INET,ip,&a)==1;}
static int open_ip_ime(void){
 if(ime_active)return 0;
 memset(ime_title,0,sizeof(ime_title));
 memset(ime_initial,0,sizeof(ime_initial));
 memset(ime_input,0,sizeof(ime_input));
 ascii_to_u16("Change IP",ime_title,32);
 ascii_to_u16(pico_ip,ime_initial,32);
 SceImeDialogParam p;
 sceImeDialogParamInit(&p);
 p.supportedLanguages=0x0001FFFF;
 p.languagesForced=SCE_TRUE;
 p.type=SCE_IME_TYPE_EXTENDED_NUMBER;
 p.option=0;
 p.textBoxMode=SCE_IME_DIALOG_TEXTBOX_MODE_DEFAULT;
 p.title=ime_title;
 p.maxTextLength=15;
 p.initialText=ime_initial;
 p.inputTextBuffer=ime_input;
 log_step("17 IME VitaShell literal");
 int rc=sceImeDialogInit(&p);
 log_code("17 IME init",rc);
 if(rc>=0){ime_active=1;ime_option=p.option;}
 return rc;
}
static void update_ip_ime(void){
 if(!ime_active)return;
 SceCommonDialogStatus status=sceImeDialogGetStatus();
 if(status==SCE_COMMON_DIALOG_STATUS_FINISHED){
  SceImeDialogResult r;
  memset(&r,0,sizeof(r));
  sceImeDialogGetResult(&r);
  if((ime_option==SCE_IME_OPTION_MULTILINE&&r.button==SCE_IME_DIALOG_BUTTON_CLOSE)||(ime_option!=SCE_IME_OPTION_MULTILINE&&r.button==SCE_IME_DIALOG_BUTTON_ENTER)){
   char c[16];u16_to_ascii(ime_input,c,sizeof(c));
   if(valid_ipv4(c)){strncpy(pico_ip,c,15);pico_ip[15]=0;save_ip();set_dst();pico_alive=false;last_pong_ms=0;log_step("18 IP updated");}
   else log_step("18 invalid IP");
  }else log_step("18 IME canceled");
  sceImeDialogTerm();
  ime_active=0;
  screen=SCREEN_MENU;
 }
}
static void text(float x,float y,unsigned color,float scale,const char*s){if(font)vita2d_pgf_draw_text(font,x,y,color,scale,s);}
static void label_line(float x1,float y1,float x2,float y2,unsigned c){vita2d_draw_line(x1,y1,x2,y2,c);vita2d_draw_fill_circle(x1,y1,3,c);}
static void draw_help_map(unsigned fg,unsigned dim,unsigned accent){
 text(36,56,fg,1.28f,"CONTROL MAP");
 text(36,84,dim,.68f,"uDraw Vita Sender");
 unsigned panel=RGBA8(28,34,46,255),edge=RGBA8(94,111,132,255),soft=RGBA8(52,63,82,255);
 vita2d_draw_rectangle(285,145,390,230,panel);
 vita2d_draw_rectangle(310,165,340,190,soft);
 vita2d_draw_rectangle(250,160,35,190,panel);vita2d_draw_rectangle(675,160,35,190,panel);
 vita2d_draw_line(285,145,675,145,edge);vita2d_draw_line(285,375,675,375,edge);
 vita2d_draw_line(250,160,285,145,edge);vita2d_draw_line(250,350,285,375,edge);
 vita2d_draw_line(675,145,710,160,edge);vita2d_draw_line(675,375,710,350,edge);
 vita2d_draw_fill_circle(270,244,19,soft);vita2d_draw_fill_circle(690,244,19,soft);
 vita2d_draw_fill_circle(688,200,7,accent);vita2d_draw_fill_circle(674,214,7,accent);vita2d_draw_fill_circle(702,214,7,accent);vita2d_draw_fill_circle(688,228,7,accent);
 vita2d_draw_rectangle(258,198,24,7,accent);vita2d_draw_rectangle(266,190,7,24,accent);
 text(443,260,RGBA8(86,101,122,255),.72f,"TOUCH");
 label_line(330,176,195,118,accent);text(35,109,fg,.67f,"FRONT TOUCH");text(35,130,dim,.57f,"Move stylus / cursor");
 label_line(286,153,190,170,accent);text(35,171,fg,.67f,"L OR R + TOUCH");text(35,192,dim,.57f,"Click and draw");
 label_line(380,145,185,226,accent);text(35,227,fg,.67f,"UPPER REAR TOUCH");text(35,248,dim,.57f,"Press + front touch");
 label_line(687,214,770,136,accent);text(780,137,fg,.67f,"X OR TRIANGLE");text(780,158,dim,.57f,"uDraw buttons");
 label_line(270,199,770,198,accent);text(780,199,fg,.67f,"D-PAD");text(780,220,dim,.57f,"uDraw D-pad");
 label_line(655,350,770,260,accent);text(780,261,fg,.67f,"START / SELECT");text(780,282,dim,.57f,"uDraw buttons");
 label_line(620,154,770,322,accent);text(780,323,fg,.67f,"L + R");text(780,344,dim,.57f,"PS button");
 text(35,505,dim,.66f,"CIRCLE: BACK");
}
static void draw(void){vita2d_start_drawing();vita2d_clear_screen();unsigned fg=RGBA8(235,240,246,255),dim=RGBA8(155,170,188,255),accent=RGBA8(0,214,204,255),bg=RGBA8(20,24,34,255);vita2d_draw_rectangle(0,0,960,544,bg);text(38,55,fg,1.4f,"uDraw Vita Sender");if(screen==SCREEN_MENU){char l[64];snprintf(l,sizeof(l),"Pico IP: %s     UDP: 31337",pico_ip);text(40,100,dim,.9f,l);const char*i[]={"CONNECT","CHANGE IP","HELP","TILT SPEED","EXIT"};for(int n=0;n<5;n++){if(n==3){char speed[48];snprintf(speed,sizeof(speed),"TILT SPEED: < %d >",tilt_speed);text(85,185+n*62,n==selected?accent:fg,1.2f,speed);}else text(85,185+n*62,n==selected?accent:fg,1.2f,i[n]);}}else if(screen==SCREEN_IP){text(40,110,fg,1.f,"Edit the IP using the system keyboard");text(40,155,accent,1.1f,pico_ip);}else if(screen==SCREEN_HELP){if(help_texture)vita2d_draw_texture(help_texture,0,0);else draw_help_map(fg,dim,accent);}else{text(430,55,accent,.95f,"LIVE");vita2d_draw_fill_circle(493,47,7,pico_alive?RGBA8(50,220,90,255):RGBA8(235,65,65,255));text(520,55,dim,.72f,"START+SELECT : BACK TO MENU");vita2d_draw_rectangle(35,72,890,433,RGBA8(30,35,48,255));text(320,315,RGBA8(80,95,115,255),1.1f,"TOUCH AREA");}vita2d_end_drawing();vita2d_common_dialog_update();vita2d_swap_buffers();}
int main(void){log_step("01 start");SceAppUtilInitParam ai={0};SceAppUtilBootParam ab={0};int rc=sceAppUtilInit(&ai,&ab);log_code("01b apputil",rc);SceCommonDialogConfigParam dc={0};sceCommonDialogConfigParamInit(&dc);rc=sceCommonDialogSetConfigParam(&dc);log_code("01c dialog",rc);rc=vita2d_init();log_code("02 vita2d",rc);if(rc<0)return rc;vita2d_ok=1;vita2d_set_clear_color(RGBA8(20,24,34,255));font=vita2d_load_default_pgf();help_texture=vita2d_load_PNG_file("app0:assets/help.png");load_ip();rc=net_init_safe();if(net_ok)set_dst();sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK,SCE_TOUCH_SAMPLING_STATE_START);bool motion_ok=(sceMotionStartSampling()==0);SceCtrlData old={0};for(;;){SceCtrlData c={0};sceCtrlPeekBufferPositive(0,&c,1);uint32_t down=c.buttons&~old.buttons;if(screen==SCREEN_MENU){if(down&SCE_CTRL_UP)selected=(selected+4)%5;if(down&SCE_CTRL_DOWN)selected=(selected+1)%5;if(selected==3){if(down&SCE_CTRL_LEFT)tilt_speed=tilt_speed>1?tilt_speed-1:4;if(down&SCE_CTRL_RIGHT)tilt_speed=tilt_speed<4?tilt_speed+1:1;}if(down&SCE_CTRL_CROSS){if(selected==0){if(!net_ok)rc=net_init_safe();if(net_ok){set_dst();screen=SCREEN_LIVE;}}else if(selected==1){screen=SCREEN_IP;open_ip_ime();}else if(selected==2)screen=SCREEN_HELP;else if(selected==3)tilt_speed=tilt_speed<4?tilt_speed+1:1;else break;}}else if(screen==SCREEN_IP)update_ip_ime();else if(screen==SCREEN_HELP){if(down&SCE_CTRL_CIRCLE)screen=SCREEN_MENU;}else if((c.buttons&(SCE_CTRL_START|SCE_CTRL_SELECT))==(SCE_CTRL_START|SCE_CTRL_SELECT)){send_keys(0,0,0x0F);screen=SCREEN_MENU;}else{service_pico_ping();SceTouchData f={0},b={0};sceTouchPeek(SCE_TOUCH_PORT_FRONT,&f,1);sceTouchPeek(SCE_TOUCH_PORT_BACK,&b,1);uint8_t flags=0,pressure=0x72;uint16_t x=0x0FFF,y=0x0FFF;
if(f.reportNum){
 flags=0x03; /* in_surface + pen_present: move/hover exactly like PC mouse */
 x=(uint16_t)((uint32_t)f.report[0].x*1919/(TOUCH_W-1));
 y=(uint16_t)((uint32_t)f.report[0].y*1079/(TOUCH_H-1));
 bool rear_strong=false;
 for(unsigned i=0;i<b.reportNum;i++){int rx=b.report[i].x,ry=b.report[i].y;if(ry<TOUCH_H*40/100&&(rx<TOUCH_W*40/100||rx>TOUCH_W*60/100)){rear_strong=true;break;}}
 bool shoulder_click=(c.buttons&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))!=0;
 if(rear_strong){flags=0x07;pressure=0xFF;} /* rear top = hard pen pressure */
 else if(shoulder_click){flags=0x07;pressure=0xBB;} /* L or R = PC left click */
}
send_pen(x,y,flags,pressure);uint8_t b0=0,b1=0,dpad=0x0F;if(c.buttons&SCE_CTRL_CROSS)b0|=2;if(c.buttons&SCE_CTRL_TRIANGLE)b0|=8;if(c.buttons&SCE_CTRL_CIRCLE)b0|=4;if(c.buttons&SCE_CTRL_SQUARE)b0|=1;if(c.buttons&SCE_CTRL_SELECT)b1|=1;if(c.buttons&SCE_CTRL_START)b1|=2;if((c.buttons&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))b1|=0x10;bool u=c.buttons&SCE_CTRL_UP,r=c.buttons&SCE_CTRL_RIGHT,d=c.buttons&SCE_CTRL_DOWN,l=c.buttons&SCE_CTRL_LEFT;if(u&&r)dpad=1;else if(r&&d)dpad=3;else if(d&&l)dpad=5;else if(l&&u)dpad=7;else if(u)dpad=0;else if(r)dpad=2;else if(d)dpad=4;else if(l)dpad=6;send_keys(b0,b1,dpad);if(motion_ok)send_motion();}draw();old=c;sceKernelDelayThread(8000);}if(motion_ok)sceMotionStopSampling();if(sockfd>=0)close(sockfd);if(net_ok){sceNetCtlTerm();sceNetTerm();}if(net_mem)free(net_mem);if(help_texture)vita2d_free_texture(help_texture);if(font)vita2d_free_pgf(font);if(vita2d_ok)vita2d_fini();if(startup_log)fclose(startup_log);sceAppUtilShutdown();sceKernelExitProcess(0);return 0;}
