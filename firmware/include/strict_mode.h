#pragma once
#include <stdbool.h>
#include <stdint.h>
void strict_mode_init(void);
void strict_mode_on_set_report(uint8_t report_id, uint8_t report_type, const uint8_t *data, uint16_t length);
bool strict_mode_host_ready(void);
void strict_mode_build_report(uint8_t report[27]);
uint16_t strict_mode_get_report(uint8_t report_id, uint8_t report_type, uint8_t *buffer, uint16_t requested_length);
