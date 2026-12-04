#pragma once
#include <stdbool.h>
#include "lwip/ip4_addr.h"
#include "lwip/udp.h"
typedef struct dhcp_server dhcp_server_t;
struct dhcp_server {struct udp_pcb*pcb;ip4_addr_t server,lease;};
bool dhcp_server_init(dhcp_server_t*s,const ip4_addr_t*server,const ip4_addr_t*lease);
void dhcp_server_deinit(dhcp_server_t*s);
