#pragma once
#include <stdbool.h>
#include <stddef.h>
#define WIFI_CONFIG_SSID_MAX 32
#define WIFI_CONFIG_PASSWORD_MAX 63
typedef struct {char ssid[WIFI_CONFIG_SSID_MAX+1];char password[WIFI_CONFIG_PASSWORD_MAX+1];} wifi_credentials_t;
bool wifi_config_load(wifi_credentials_t *out);
bool wifi_config_save(const char *ssid,const char *password);
