#include "t3/modules/tests/wifi/module.h"
#include "t3/net/http.h"


#if TEST_ENABLE_HTTP_SERVER

static http_server_t __http_server;

static void __http_server_on_client_connect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_connect");
}

static void __http_server_on_client_disconnect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_disconnect");
}

static void __http_server_on_req(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_req");
}

void init_http_server_test() {
    http_server_config_t config = HTTP_SERVER_CONFIG_DEF();
    config.on_client_connect = __http_server_on_client_connect;
    config.on_client_disconnect = __http_server_on_client_disconnect;
    config.on_req = __http_server_on_req;
    http_server_init(&__http_server, &wifi_client.ip_binding, &config);
}

void start_http_server_test() {
    if (__http_server.state == HTTP_SERVER_STATE_STOPPED) {
        http_server_start(&__http_server);
    } else {
        info("http server already started");
    }
}

void update_http_server_test() {
    http_server_update(&__http_server);
}

#endif