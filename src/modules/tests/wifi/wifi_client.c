#include "t3/modules/tests/wifi/module.h"
#include "t3/str.h"



#if TEST_ENABLE_WIFI_CLIENT


wifi_client_t wifi_client = {0};
len_t __wifi_connect_retry_count = 0;
id32_t __reconnect_func_id = 0;


static void *__wifi_client_connected(event_t *event, void *sender, void *args, void *state) {
    wifi_client_t *client = sender;
    debug("wifi client connected!");

    os_clear_timed_funcs();

#if TEST_ENABLE_HTTP_CLIENT
    start_http_client_test();
#endif

#if TEST_ENABLE_HTTP_SERVER
    start_http_server_test();
#endif
    return NULL;
}

void wifi_client_test_connect() {
    str_t ssid = str(WIFI_SSID, false);
    str_t pwd = str(WIFI_PWD, false);
    wifi_client_join(&wifi_client, &ssid, &pwd, WIFI_AUTH_CAPS_WPA2);
}

code_t wifi_client_test_join_ap(wifi_access_point_t *ap) {
    code_t result = CODE_INVALID_STATE;

    if (wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED) {
        os_clear_timed_funcs();

        str_t pwd = str(WIFI_PWD, false);
        result = wifi_client_join_ap(&wifi_client, ap, &pwd);

        if (SUCCESS) {
            debug("wifi_client_join_ap success");
        } else {
            error(result, "failed to connect to wifi_access_point %s with error %d, retrying in %i sec", ap->ssid.text, result, TIMED_FUNC_DELAY_SEC);
        }
    }
    return result;
}

static void *__wifi_client_reconnect(event_t *event, void *sender, void *args, void *state) {
    wifi_client_failure_t *failure = args;

    if (failure->event == WIFI_EVENT_DISCONNECTED) {
        error(CODE_NETWORK_ERROR, "wifi client failed to connect, reason=%i", failure->reason);
        
        if (__wifi_connect_retry_count >= WIFI_CONNECT_RETRY_ATTEMPTS) {
            error(CODE_NETWORK_ERROR, "failed to connect to wifi after %u attempts, restarting in 5 seconds", WIFI_CONNECT_RETRY_ATTEMPTS);
            __wifi_connect_retry_count = 0;
            __reconnect_func_id = os_rereg_timed_func(__reconnect_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, wifi_client_test_connect, NULL);
        } else {
            __wifi_connect_retry_count++;
            error(CODE_NETWORK_ERROR, "failed to connect to wifi %u times, retrying...", __wifi_connect_retry_count);
            wifi_client_test_connect();
        }
    } else {
        error(CODE_NETWORK_ERROR, "wifi client failure: event=%i, reason=%i", failure->event, failure->reason);
    }
    
    return NULL;
}


void init_wifi_client_test() {
    debug("initializing network components");
    wifi_client_init(&wifi_client);
    event_subscribe(&wifi_client.on_connected, __wifi_client_connected, NULL);
    event_subscribe(&wifi_client.on_disconnected, __wifi_client_reconnect, NULL);
    event_subscribe(&wifi_client.on_failure, __wifi_client_reconnect, NULL);
}

void update_wifi_client_test() {
    if (wifi_client.state > WIFI_CLIENT_STATE_DISCONNECTED) {
        wifi_client_update(&wifi_client);
    }
}

#endif
