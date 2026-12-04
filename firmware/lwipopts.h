#pragma once
#define NO_SYS 1
#define LWIP_SOCKET 0
#define LWIP_NETCONN 0
#define LWIP_UDP 1
#define LWIP_DHCP 1
#define LWIP_DNS 1
#define LWIP_TCP 1
#define MEMP_NUM_TCP_PCB 6
#define TCP_MSS 1460
#define TCP_SND_BUF 2920
#define TCP_WND 2920
#define MEM_ALIGNMENT 4
#define MEM_SIZE 4000
#define MEMP_NUM_UDP_PCB 4
#define PBUF_POOL_SIZE 16
#define LWIP_CHKSUM_ALGORITHM 3
#define LWIP_DHCP_DOES_ACD_CHECK 0
