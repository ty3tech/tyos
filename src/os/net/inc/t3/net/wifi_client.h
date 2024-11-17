#pragma once

#include "t3/net/core.h"
#include "t3/net/tcp.h"
#include "t3/core/events.h"


#if OS_CAPS(NET_WIFI_CLIENT)


#define DEF_WIFI_JOIN_TIMEOUT_MS 10000



void wifi_client_init(wifi_client_t *client);
code_t wifi_client_update(wifi_client_t *self);
code_t wifi_client_join(wifi_client_t *self, str_t *ssid, str_t *password, wifi_auth_caps_t auth_caps);
code_t wifi_client_join_ap(wifi_client_t *self, wifi_access_point_t *ap, str_t *pwd);

#endif