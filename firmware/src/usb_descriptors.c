#include <string.h>
#include "pico/stdlib.h"
#include "tusb.h"
#include "diag_udp.h"
#include "strict_mode.h"
static uint32_t at,se,nr,sn,gn,beat,completed,bad_complete,set_changes;static bool lm,first_in_logged,have_set;static uint8_t last_set[64];static uint16_t last_set_len;static uint8_t const rd[0x89]={0x05,0x01,0x09,0x05,0xA1,0x01,0x15,0x00,0x25,0x01,0x35,0x00,0x45,0x01,0x75,0x01,0x95,0x0D,0x05,0x09,0x19,0x01,0x29,0x0D,0x81,0x02,0x95,0x03,0x81,0x01,0x05,0x01,0x25,0x07,0x46,0x3B,0x01,0x75,0x04,0x95,0x01,0x65,0x14,0x09,0x39,0x81,0x42,0x65,0x00,0x95,0x01,0x81,0x01,0x26,0xFF,0x00,0x46,0xFF,0x00,0x09,0x30,0x09,0x31,0x09,0x32,0x09,0x35,0x75,0x08,0x95,0x04,0x81,0x02,0x06,0x00,0xFF,0x09,0x20,0x09,0x21,0x09,0x22,0x09,0x23,0x09,0x24,0x09,0x25,0x09,0x26,0x09,0x27,0x09,0x28,0x09,0x29,0x09,0x2A,0x09,0x2B,0x95,0x0C,0x81,0x02,0x0A,0x21,0x26,0x95,0x08,0xB1,0x02,0x0A,0x21,0x26,0x91,0x02,0x26,0xFF,0x03,0x46,0xFF,0x03,0x09,0x2C,0x09,0x2D,0x09,0x2E,0x09,0x2F,0x75,0x10,0x95,0x04,0x81,0x02,0xC0};_Static_assert(sizeof(rd)==137,"137");
tusb_desc_device_t const dd={sizeof(tusb_desc_device_t),TUSB_DESC_DEVICE,0x0200,0,0,0,8,0x20D6,0xCB17,0x0108,1,2,0,1};uint8_t const*tud_descriptor_device_cb(void){
    uint8_t const*d=(uint8_t const*)&dd;
    diag_log("DESC device");
    diag_log("DEVICE RAW len=18 data=%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],d[8],d[9],d[10],d[11],d[12],d[13],d[14],d[15],d[16],d[17]);
    return d;
}
static uint8_t const cd[41] = {
    // Configuration descriptor (9)
    0x09, 0x02, 0x29, 0x00, 0x01, 0x01, 0x00, 0x80, 0x32,
    // Interface descriptor (9): HID, subclass 0, protocol 0, 2 endpoints
    0x09, 0x04, 0x00, 0x00, 0x02, 0x03, 0x00, 0x00, 0x00,
    // HID descriptor (9): HID 1.10, one Report descriptor, 0x0089 bytes
    0x09, 0x21, 0x10, 0x01, 0x00, 0x01, 0x22, 0x89, 0x00,
    // Endpoint IN 0x83, Interrupt, 64 bytes, interval 10
    0x07, 0x05, 0x83, 0x03, 0x40, 0x00, 0x0A,
    // Endpoint OUT 0x04, Interrupt, 64 bytes, interval 10
    0x07, 0x05, 0x04, 0x03, 0x40, 0x00, 0x0A
};
_Static_assert(sizeof(cd) == 41, "RPCS3 configuration descriptor must be exactly 41 bytes");
uint8_t const*tud_descriptor_configuration_cb(uint8_t i){diag_log("DESC config index=%u len=41 hid_len=137",i);return cd;}uint8_t const*tud_hid_descriptor_report_cb(uint8_t i){diag_log("DESC HID report instance=%u len=137",i);return rd;}
static char const*st[]={(const char[]){9,4},"THQ Inc","THQ uDraw Game Tablet for PS3"};static uint16_t sb[32];uint16_t const*tud_descriptor_string_cb(uint8_t i,uint16_t l){uint8_t n;diag_log("DESC string index=%u lang=%04X",i,l);if(!i){memcpy(&sb[1],st[0],2);n=1;}else{if(i>=3)return NULL;n=strlen(st[i]);if(n>31)n=31;for(int j=0;j<n;j++)sb[1+j]=st[i][j];}sb[0]=(TUSB_DESC_STRING<<8)|(2*n+2);return sb;}
void tud_mount_cb(void){diag_log("USB MOUNT");}void tud_umount_cb(void){diag_log("USB UNMOUNT");}void tud_suspend_cb(bool e){diag_log("USB SUSPEND remote=%u",e);}void tud_resume_cb(void){diag_log("USB RESUME");}
void tud_hid_set_report_cb(uint8_t i,uint8_t id,hid_report_type_t t,uint8_t const*b,uint16_t z){sn++;strict_mode_on_set_report(id,(uint8_t)t,b,z);bool ch=!have_set||z!=last_set_len||(z<=64&&memcmp(last_set,b,z));if(z<=64){memcpy(last_set,b,z);last_set_len=z;have_set=true;}if(ch){set_changes++;char h[220];size_t p=0;for(uint16_t j=0;j<z&&j<48&&p+4<sizeof(h);j++)p+=(size_t)snprintf(h+p,sizeof(h)-p,"%02X ",b[j]);h[p]=0;diag_log("HID SET_REPORT CHANGE total=%lu changes=%lu id=%u type=%u len=%u data=%s",(unsigned long)sn,(unsigned long)set_changes,id,(unsigned)t,z,h);}}
uint16_t tud_hid_get_report_cb(uint8_t i,uint8_t id,hid_report_type_t t,uint8_t*b,uint16_t z){gn++;uint16_t n=strict_mode_get_report(id,(uint8_t)t,b,z);diag_log("HID GET_REPORT n=%lu i=%u id=%u type=%u req=%u ret=%u",(unsigned long)gn,i,id,t,z,n);return n;}
void usb_udraw_init(void){
    diag_log("TinyUSB init HID-V17.1 device_raw18=1 live_sender_keyboard=1 udp_diag=1 original_hid137=1 exact_config41=1 hid_bcd=0110 input=27 output=8 feature=8");
    diag_log("CONFIG RAW len=41 data=09 02 29 00 01 01 00 80 32 09 04 00 00 02 03 00 00 00 09 21 10 01 00 01 22 89 00 07 05 83 03 40 00 0A 07 05 04 03 40 00 0A");
    tusb_init();
}bool usb_udraw_send_report(const uint8_t*r){at++;if(!tud_hid_ready()){nr++;return false;}bool o=tud_hid_report(0,r,27);if(o){se++;if(!first_in_logged){first_in_logged=true;diag_log("HID IN FIRST len=27 data=%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",r[0],r[1],r[2],r[3],r[4],r[5],r[6],r[7],r[8],r[9],r[10],r[11],r[12],r[13],r[14],r[15],r[16],r[17],r[18],r[19],r[20],r[21],r[22],r[23],r[24],r[25],r[26]);}}return o;}
void tud_hid_report_complete_cb(uint8_t i,uint8_t const*r,uint16_t z){(void)i;completed++;if(z!=27){bad_complete++;diag_log("HID IN COMPLETE bad_len=%u",z);}else if(completed<=3)diag_log("HID IN COMPLETE n=%lu len=27 tail=%02X %02X %02X %02X",(unsigned long)completed,r[23],r[24],r[25],r[26]);}
void usb_diag_periodic(void){uint32_t n=to_ms_since_boot(get_absolute_time());bool m=tud_mounted();if(m!=lm){diag_log("STATE mounted=%u",m);lm=m;}if(n-beat>=1000){beat=n;diag_log("HEARTBEAT mounted=%u ready=%u interval_us=%u attempts=%lu queued=%lu completed=%lu bad_complete=%lu notready=%lu set_total=%lu set_changes=%lu last_led=%02X get=%lu",m,tud_hid_ready(),(unsigned)UDRAW_REPORT_INTERVAL_US,(unsigned long)at,(unsigned long)se,(unsigned long)completed,(unsigned long)bad_complete,(unsigned long)nr,(unsigned long)sn,(unsigned long)set_changes,(have_set&&last_set_len>2)?last_set[2]:0,(unsigned long)gn);}}
