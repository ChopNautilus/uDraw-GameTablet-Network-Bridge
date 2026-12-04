#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct{uint16_t sequence,x,y;uint8_t flags,buttons,pressure;bool in_surface,pen_present,tip_down;}pen_state_t;
bool protocol_decode(const uint8_t*d,unsigned n,pen_state_t*out);
