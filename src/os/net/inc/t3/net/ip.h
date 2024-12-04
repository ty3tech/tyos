#pragma once


#include "t3/core.h"
#include "t3/hal/net.h"

#if OS_CAPS(NET_IP)

code_t ip_addr_parse(str_t ip_str, unsigned *addr);
char *ip_addr_print(ipv4_addr_t *addr);
int ip_addr_print_to(ipv4_addr_t *addr, ipv4_addr_str_t *str);

void ipv4_conn_init(ipv4_conn_t *self, ipv4_binding_t *local_binding);
void ipv4_conn_connect_to(ipv4_conn_t *self, net_port_t local_port, ipv4_addr_t remote_addr, net_port_t remote_port);
void ipv4_conn_disconnect(ipv4_conn_t *self);
bool ipv4_conn_is_connected(ipv4_conn_t *self);

net_port_t net_port_for_scheme(net_scheme_t scheme);

#endif