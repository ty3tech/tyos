#include "t3/net/wifi_client.h"
#include "t3/core/time.h"


#if OS_CAPS(NET_WIFI_CLIENT)

static void __default_config(wifi_client_config_t *config) {
    config->connect_timeout = to_ticks(DEF_WIFI_JOIN_TIMEOUT_MS, TIME_PREC_MS);
}

static void __wifi_client_reset(wifi_client_t *self) {
    self->state = WIFI_CLIENT_STATE_DISCONNECTED;
    self->aid = WIFI_AUTH_ID_NONE;
    self->ip_binding = (ipv4_binding_t){0};
    self->ap = NULL;
    self->impl = NULL;
}

void wifi_client_init(wifi_client_t *client) {
    __wifi_client_reset(client);
    __default_config(&client->config);
    event_init(&client->on_connected);
    event_init(&client->on_disconnected);
    event_init(&client->on_failure);
    hal_wifi_client_init(client);
}

code_t wifi_client_update(wifi_client_t *self) {
    return hal_wifi_client_update(self);
}

code_t wifi_client_join(wifi_client_t *self, str_t *ssid, str_t *password, wifi_auth_caps_t auth_caps) {
    // TODO: auto scan for ssid and attempt to join. provide callback functions
    // for success/failure/timeout?
    code_t result = hal_wifi_client_join(self, ssid, password, auth_caps);

    if (!FAILURE) {
        if (result != CODE_IN_PROGRESS) {
            // in progress indicates that the connection is still being established asynchronously
            self->state = WIFI_CLIENT_STATE_CONNECTED;
#if OS_CAPS(CORE_EVENTS)
            event_emit(&self->on_connected, self, ssid);
#endif
        }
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

void wifi_client_leave(wifi_client_t *self) {
    if (self->ap != NULL) {
        if (self->state != WIFI_CLIENT_STATE_CONNECTED) {
            // warn but try to disconnect anyway?
            warn("wifi_client_leave: wifi client is not in a connected state: %i", self->state);
        }
        self->state = WIFI_CLIENT_STATE_DISCONNECTING;
        hal_wifi_client_leave(self);
        mem->try_free(self->ap); // TODO: try_free? or leave that to outer scope?
        self->ap = NULL; 
    }

    self->state = WIFI_CLIENT_STATE_DISCONNECTED;
}

void wifi_client_dispose(wifi_client_t *self) {
    wifi_client_leave(self);
    hal_wifi_client_dispose(self);
    __wifi_client_reset(self);
}


#endif