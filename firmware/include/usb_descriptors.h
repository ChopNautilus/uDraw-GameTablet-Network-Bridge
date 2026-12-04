#pragma once
#include <stdbool.h>
void usb_udraw_init(void);bool usb_udraw_send_report(const uint8_t r[27]);void usb_diag_periodic(void);
