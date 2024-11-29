#pragma once

#include "t3/net/core.h"
#include "t3/net/tcp.h"
#include "t3/core/events.h"


#if OS_CAPS(NET_WIFI_CLIENT)


#define DEF_WIFI_JOIN_TIMEOUT_MS 10000

typedef enum {
    WIFI_EVENT_CONNECTED,
    WIFI_EVENT_DISCONNECTED,
} wifi_client_event_t;

typedef enum {
    WIFI_FAILURE_DISCONNECTED,
    WIFI_FAILURE_AUTH_EXPIRED,
    WIFI_FAILURE_TIMEOUT,
    WIFI_FAILURE_UNKNOWN,
} wifi_client_failure_reason_t;

typedef struct {
    wifi_client_event_t event;
    wifi_client_failure_reason_t reason;
    void *args;
} wifi_client_failure_t;


void wifi_client_init(wifi_client_t *client);
code_t wifi_client_update(wifi_client_t *self);
code_t wifi_client_join(wifi_client_t *self, str_t *ssid, str_t *password, wifi_auth_caps_t auth_caps);
code_t wifi_client_join_ap(wifi_client_t *self, wifi_access_point_t *ap, str_t *pwd);
void wifi_client_leave(wifi_client_t *self);
void wifi_client_dispose(wifi_client_t *self);

#endif