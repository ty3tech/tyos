#pragma once


#include "t3/core.h"
#include "t3/hal/net.h"
#include "lwipopts.h"
#include "lwip/apps/http_client.h"


#if HAL_CAPS(NET_WIFI_CLIENT, NET_HTTP)


#define IP_ADDR_T 1

typedef enum {
    HTTP_EVENT_NONE = 0,
    HTTP_EVENT_HEADERS_RECEIVED = 1,
    HTTP_EVENT_CONTENT_RECEIVED = 2,
    HTTP_EVENT_REQ_COMPLETED = 4,
} rp2_http_pending_events_t;

typedef struct {
    http_client_t *base;
    httpc_connection_t settings;
    httpc_state_t *connection;
    rp2_http_pending_events_t pending_events;
} rp2_http_client_t;

typedef enum {
    DNS_CALLBACK_TCP_CONN = 0,
    DNS_CALLBACK_HTTP_GET = 1,
} dns_callback_types_t;

typedef struct {
    dns_callback_types_t type;
    void *args;
} rp2_dns_callback_t;


code_t rp2_net_init();
code_t rp2_net_deinit();

#endif