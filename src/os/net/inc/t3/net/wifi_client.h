#pragma once

#include "t3/net/core.h"
#include "t3/events.h"

#define DEF_WIFI_JOIN_TIMEOUT_MS 10000



void wifi_client_init(wifi_client_t *client);
code_t wifi_client_join_ap(wifi_client_t *client, wifi_access_point_t *ap, str_t pwd);
code_t wifi_client_join(wifi_client_t *client, str_t ssid, str_t password);
code_t wifi_client_connect_to(wifi_client_t *client, str_t ip_or_hostname, unsigned port);