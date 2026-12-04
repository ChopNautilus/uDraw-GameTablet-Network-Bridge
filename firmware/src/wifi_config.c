#include "wifi_config.h"
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include <string.h>
#define CFG_MAGIC 0x55445746u
#define CFG_VERSION 1u
#define CFG_OFFSET (PICO_FLASH_SIZE_BYTES-FLASH_SECTOR_SIZE)
typedef struct {uint32_t magic,version,crc;char ssid[33];char password[64];uint8_t reserved[FLASH_PAGE_SIZE-12-33-64];} record_t;
_Static_assert(sizeof(record_t)==FLASH_PAGE_SIZE,"wifi record must be one flash page");
static uint32_t crc32(const uint8_t*d,size_t n){uint32_t c=0xFFFFFFFFu;while(n--){c^=*d++;for(int k=0;k<8;k++)c=(c>>1)^(0xEDB88320u&-(int32_t)(c&1));}return ~c;}
bool wifi_config_load(wifi_credentials_t*out){if(!out)return false;const record_t*r=(const record_t*)(XIP_BASE+CFG_OFFSET);if(r->magic!=CFG_MAGIC||r->version!=CFG_VERSION)return false;record_t t=*r;uint32_t c=t.crc;t.crc=0;if(c!=crc32((const uint8_t*)&t,sizeof(t))||!t.ssid[0])return false;memset(out,0,sizeof(*out));strncpy(out->ssid,t.ssid,WIFI_CONFIG_SSID_MAX);strncpy(out->password,t.password,WIFI_CONFIG_PASSWORD_MAX);return true;}
bool wifi_config_save(const char*ssid,const char*password){if(!ssid||!ssid[0]||strlen(ssid)>WIFI_CONFIG_SSID_MAX||!password||strlen(password)>WIFI_CONFIG_PASSWORD_MAX)return false;record_t r;memset(&r,0xFF,sizeof(r));r.magic=CFG_MAGIC;r.version=CFG_VERSION;r.crc=0;memset(r.ssid,0,sizeof(r.ssid));memset(r.password,0,sizeof(r.password));strncpy(r.ssid,ssid,WIFI_CONFIG_SSID_MAX);strncpy(r.password,password,WIFI_CONFIG_PASSWORD_MAX);r.crc=crc32((const uint8_t*)&r,sizeof(r));uint32_t ints=save_and_disable_interrupts();flash_range_erase(CFG_OFFSET,FLASH_SECTOR_SIZE);flash_range_program(CFG_OFFSET,(const uint8_t*)&r,FLASH_PAGE_SIZE);restore_interrupts(ints);return true;}
