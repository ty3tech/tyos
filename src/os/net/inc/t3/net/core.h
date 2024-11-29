#pragma once


#include "t3/core.h"
#include "t3/hal/net.h"


#if OS_CAPS(NET_IP)

code_t ip_addr_parse(str_t ip_str, unsigned *addr);
char *ip_addr_print(ipv4_addr_t addr);
int ip_addr_print_to(ipv4_addr_t addr, ipv4_addr_str_t str);

#endif