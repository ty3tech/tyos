#include "t3/net/wifi_client.h"
#include "t3/time.h"


static void __default_config(wifi_client_config_t *config) {
    config->connect_timeout = to_ticks(DEF_WIFI_JOIN_TIMEOUT_MS, TIME_PREC_MS);
}

void wifi_client_init(wifi_client_t *client) {
    __default_config(&client->config);
    client->impl = NULL;
    event_init(&client->on_connected);
    event_init(&client->on_disconnected);
    event_init(&client->on_sent);
    event_init(&client->on_received);
    event_init(&client->on_polled);
    client->remote_addr = 0;
    client->remote_port = 0;
}

code_t wifi_client_join(wifi_client_t *self, str_t ssid, str_t password) {
    // TODO: auto scan for ssid and attempt to join. provide callback functions
    // for success/failure/timeout

    return CODE_UNIMPLEMENTED;
}

code_t wifi_client_join_ap(wifi_client_t *self, wifi_access_point_t *ap, str_t pwd) {
    return hal_wifi_client_join(self, ap, pwd);
}

code_t wifi_client_connect_to(wifi_client_t *self, str_t ip_or_hostname, unsigned port) {
    return hal_wifi_client_connect(self, ip_or_hostname, port);
}