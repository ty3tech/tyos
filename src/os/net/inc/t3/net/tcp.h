#pragma once

#include "t3/net/core.h"
#include "t3/core/stream.h"


#if OS_CAPS(NET_TCP)


#define TCP_CONN_DEF_TIMEOUT_MS 10000


void tcp_conn_init(tcp_conn_t *conn);
code_t tcp_conn_connect_to(tcp_conn_t *self, char_t *ip_or_hostname, net_port_t port);
code_t tcp_conn_connect(tcp_conn_t *conn);
code_t tcp_conn_send(tcp_conn_t *conn, void *buf, len_t len);
code_t tcp_conn_update(tcp_conn_t *conn);
code_t tcp_conn_disconnect(tcp_conn_t *conn);
void tcp_conn_set_state(tcp_conn_t *conn, tcp_conn_state_t state);

#endif