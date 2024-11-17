#include "t3/net/wifi_client.h"
#include "t3/core/time.h"


#if OS_CAPS(NET_WIFI_CLIENT)

static void __default_config(wifi_client_config_t *config) {
    config->connect_timeout = to_ticks(DEF_WIFI_JOIN_TIMEOUT_MS, TIME_PREC_MS);
}

void wifi_client_init(wifi_client_t *client) {
    __default_config(&client->config);
    client->impl = NULL;
    event_init(&client->on_connected);
    event_init(&client->on_disconnected);
    event_init(&client->on_failure);
    client->ip_binding = (ipv4_binding_t){0};
    client->state = WIFI_CLIENT_STATE_DISCONNECTED;
}

code_t wifi_client_update(wifi_client_t *self) {
    return hal_wifi_client_update(self);
}

code_t wifi_client_join(wifi_client_t *self, str_t *ssid, str_t *password, wifi_auth_caps_t auth_caps) {
    // TODO: auto scan for ssid and attempt to join. provide callback functions
    // for success/failure/timeout?
    code_t result = hal_wifi_client_join(self, ssid, password, auth_caps);

    if (result == CODE_SUCCESS) {
        self->state = WIFI_CLIENT_STATE_CONNECTED;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_connected, self, ssid);
#endif
    } else {
        self->state = WIFI_CLIENT_STATE_DISCONNECTED;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_failure, self, ssid);
#endif
    }

    return result;
}

code_t wifi_client_join_ap(wifi_client_t *self, wifi_access_point_t *ap, str_t *pwd) {
    if (self->state != WIFI_CLIENT_STATE_DISCONNECTED) {
        return error(CODE_INVALID_STATE, "wifi_client_join_ap: wifi client is not in a disconnected state: %i", self->state);
    }
    self->state = WIFI_CLIENT_STATE_CONNECTING;
    code_t result = hal_wifi_client_join_ap(self, ap, pwd);
    
    if (FAILURE) {
        self->state = WIFI_CLIENT_STATE_DISCONNECTED;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_failure, self, ap);
#endif
    }

    return result;
}

#endif