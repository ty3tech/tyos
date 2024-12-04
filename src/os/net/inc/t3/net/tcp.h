#pragma once


#include "t3/net/ip.h"
#include "t3/core/stream.h"


#if OS_CAPS(NET_TCP)


#define TCP_CONN_DEF_TIMEOUT_MS 10000


void tcp_client_init(tcp_client_t *conn);
code_t tcp_client_connect_to(tcp_client_t *self, char_t *ip_or_hostname, net_port_t port);
code_t tcp_client_connect(tcp_client_t *conn);
code_t tcp_client_send(tcp_client_t *conn, void *buf, len_t len);
code_t tcp_client_update(tcp_client_t *conn);
code_t tcp_client_disconnect(tcp_client_t *conn);
void tcp_client_set_state(tcp_client_t *conn, ip_conn_state_t state);

#endif