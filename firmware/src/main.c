#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "tusb.h"
#include "app_config.h"
#include "udp_receiver.h"
#include "gametablet_report.h"
#include "diag_udp.h"
#include "usb_descriptors.h"
#include "ep0_diag.h"
#include "strict_mode.h"
#include "wifi_config.h"
#include "wifi_portal.h"
#ifndef UDRAW_REPORT_INTERVAL_US
#define UDRAW_REPORT_INTERVAL_US 6000u
#endif
int main(){if(cyw43_arch_init())return 1;wifi_credentials_t wifi={0};bool configured=wifi_config_load(&wifi);if(configured){cyw43_arch_enable_sta_mode();if(cyw43_arch_wifi_connect_timeout_ms(wifi.ssid,wifi.password,wifi.password[0]?CYW43_AUTH_WPA2_AES_PSK:CYW43_AUTH_OPEN,15000)!=0)configured=false;}if(!configured){wifi_portal_run();return 2;}cyw43_arch_lwip_begin();bool a=udp_receiver_init(31337),d=diag_udp_init(31338);cyw43_arch_lwip_end();if(!a||!d)return 3;diag_log("BOOT firmware=HID-V17.1-LIVE-SENDER-DIAG");usb_udraw_init();strict_mode_init();pen_state_t s={0};uint8_t r[27],noise=0;absolute_time_t nx=get_absolute_time();while(1){tud_task();ep0_diag_periodic();usb_diag_periodic();uint32_t loop_now=to_ms_since_boot(get_absolute_time());udp_receiver_diag_periodic(loop_now);uint32_t v,b,l,last;bool h=udp_receiver_read_latest(&s,&v,&b,&l,&last);uint32_t now=to_ms_since_boot(get_absolute_time());bool t=!h||(now-last)>INPUT_TIMEOUT_MS;if(absolute_time_diff_us(get_absolute_time(),nx)<=0){strict_mode_build_report(r);gametablet_build_report(&s,t,noise,r);if(!t&&s.pen_present)noise^=1;uint8_t gb0=0,gb1=0,gd=0x0F;udp_receiver_get_gamepad(&gb0,&gb1,&gd);r[0]|=gb0;r[1]|=gb1;r[2]=gd;uint16_t motion[3];udp_receiver_get_accel(motion);for(int j=0;j<3;j++){r[19+j*2]=(uint8_t)motion[j];r[20+j*2]=(uint8_t)(motion[j]>>8);}usb_udraw_send_report(r);nx=delayed_by_us(get_absolute_time(),UDRAW_REPORT_INTERVAL_US);}tight_loop_contents();}}
