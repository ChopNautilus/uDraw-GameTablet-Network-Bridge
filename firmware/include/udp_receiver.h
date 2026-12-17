#pragma once
#include "protocol.h"
#include <stdbool.h>
#include <stdint.h>
bool udp_receiver_init(uint16_t port);
bool udp_receiver_read_latest(pen_state_t*out,uint32_t*v,uint32_t*b,uint32_t*l,uint32_t*last);
void udp_receiver_get_gamepad(uint8_t *buttons0,uint8_t *buttons1,uint8_t *dpad);
void udp_receiver_diag_periodic(uint32_t now_ms);

void udp_receiver_get_accel(uint16_t out[3]);
