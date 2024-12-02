#include "t3/modules/tests/wifi/module.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/net/wifi_scan.h"
#include "t3/net/wifi_client.h"
#include "t3/net/http.h"
#include "t3/sys/actors.h"

#define TIMED_FUNC_DELAY_SEC 3


#if TEST_ENABLE_AP_SCAN
static void __start_wifi_scan(void *state);
#endif


static wifi_ap_scanner_t __wifi_scanner;
static wifi_client_t __wifi_client;
static tcp_conn_t __conn;
static http_client_t __http_client;
wifi_ap_array_t *__last_results = NULL;
static bool __new_result = false;
id32_t __restart_func_id = 0;
len_t __wifi_connect_retry_count = 0;
len_t __mem_available_prev = 0;



#if TEST_ENABLE_HTTP_CLIENT

//======== HTTP_CLIENT ========//
static void __make_http_req(void *state) {
    code_t result = CODE_UNHANDLED;
    __mem_available_prev = mem_available();
    if (__http_client.req.url.host == NULL) { // TODO: url_is_empty()
        result = http_client_get(&__http_client, WIFI_TEST_SRV_URL);
    } else {
        http_client_reset(&__http_client, false);
        result = http_client_send(&__http_client);
    }

    if (FAILURE) {
        error(CODE_ERROR, "failed to make http request: %i, retrying in 5 seconds...", result);
        // os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    }
}

static void *__on_http_headers_received(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    http_header_t *header = args;
    debug("__on_http_headers_received name=%s, value=%s", header->name, header->value);
    return NULL;
}

static void *__on_http_content_received(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    bytes_t content = {0};
    len_t len = __http_client.rsp.content.read_to_end(&__http_client.rsp.content, content.ibuf);
    debug("http request completed with content:\n%s", content.buf);
    debug("__on_http_content_received len=%d", http_get_content_len(&client->rsp.content));
    
    return NULL;
}

static void *__on_http_req_completed(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    debug("__on_http_req_completed response_code=%d, err=%d", client->rsp.status_code, client->req.error);
    http_client_end_req(&__http_client, true);

    len_t available = mem_available();
    if (available != __mem_available_prev) {
        info("__on_http_req_completed: mem available changed by %d from %d to %d", 
        __mem_available_prev - available, __mem_available_prev, available);
    }
    __mem_available_prev = available;
    
    os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    return NULL;
}

#endif


#if TEST_ENABLE_AP_SCAN

//======== WIFI_SCANNER/CLIENT ========//
#if TEST_ENABLE_WIFI_CLIENT
static void __join_wifi_ap(wifi_access_point_t *ap) {
    if (__wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED) {
        os_clear_timed_funcs();

        if (__wifi_scanner.state == WIFI_AP_SCAN_STATE_SCANNING) {
            wifi_ap_scanner_stop(&__wifi_scanner);
        }

        str_t pwd = str(WIFI_PWD, false);
        code_t result = wifi_client_join_ap(&__wifi_client, ap, &pwd);

        if (SUCCESS) {
            debug("wifi_client_join_ap success");
        } else {
            error(CODE_ERROR, "failed to connect to wifi_access_point %s, retrying in %i sec", ap->ssid.text, TIMED_FUNC_DELAY_SEC);

            if (__wifi_scanner.state == WIFI_AP_SCAN_STATE_IDLE) {
                __restart_func_id = os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
            }
        }
    }
}
#endif

static void __handle_scan_results(wifi_ap_scanner_t *scanner, wifi_ap_array_t *results) {
    wifi_access_point_t *best_option = NULL;

    for (int i = 0; i < results->get_count(results); i++) {
        wifi_access_point_t *ap = wifi_ap_array_get(results, i);

        debug("[scan result] ssid: %s rssi: %4d chan: %3d mac: %02x:%02x:%02x:%02x:%02x:%02x sec: %u",
            ap->ssid.text, ap->rssi, ap->channel,
            ap->bssid[0], ap->bssid[1], ap->bssid[2], 
            ap->bssid[3], ap->bssid[4], ap->bssid[5],
            ap->auth_caps);

#if TEST_ENABLE_WIFI_CLIENT
        if (__wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED) {
            
            if (!strcmp(ap->ssid.text, WIFI_SSID)) {
                debug("found whatamesh network with rssi=%i", ap->rssi);
                if (best_option == NULL) {
                    best_option = ap;
                } else {
                    if (ap->rssi > best_option->rssi) {
                        best_option = ap;
                    }
                }
            }
        }
#endif
    }

    if (best_option != NULL) {
        // TODO: see if there are any other results with higher rssi?
        debug("found whatamesh network, joining access point with rssi=%i...", best_option->rssi);

        __join_wifi_ap(best_option);
    }
}

static void __on_wifi_scan_results(wifi_ap_scanner_t *scanner, wifi_ap_array_t *results) {
    __last_results = results;
    if (scanner->config.update_mode == WIFI_UPDATE_MODE_IRQ) {
        // in IRQ mode we need to notify the main thread to handle the result
        // so we don't try doing too much from an interrupt
        __new_result = true;
    } else {
        // otherwise we can handle the result immediately
        __handle_scan_results(scanner, results);
    }
}

static void *__wifi_scan_results_handler(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_scanner_t *scanner = sender;
    wifi_ap_array_t *results = args;
    __on_wifi_scan_results(scanner, results);
    return NULL;
}

static void __on_wifi_scan_finished(wifi_ap_scanner_t *scanner) {
    if (__wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED ||
        __wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTING) {
        debug("scan finished, restarting in 5 seconds");
        os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
    }
}

static void *__wifi_scan_finished_handler(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_scanner_t *scanner = sender;
    __on_wifi_scan_finished(scanner);
    return NULL;
}

static void __start_wifi_scan(void *state) {
    info("starting wifi scan");
#if OS_CAPS(CORE_EVENTS)
    code_t result = wifi_ap_scanner_start(&__wifi_scanner);
#else
    code_t result = wifi_ap_scanner_start(&__wifi_scanner, __on_wifi_scan_results, __on_wifi_scan_finished);
#endif
    if (result != CODE_SUCCESS) {
        error(result, "failed to start wifi scan");
        os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
    }
}

#endif

#if TEST_ENABLE_WIFI_CLIENT

static void *__wifi_client_connected(event_t *event, void *sender, void *args, void *state) {
    wifi_client_t *client = sender;
    debug("wifi client connected!");

    os_clear_timed_funcs();

#if TEST_ENABLE_HTTP_CLIENT
    __make_http_req(&__http_client);
#endif
    return NULL;
}

static void __wifi_client_connect() {
    str_t ssid = str(WIFI_SSID, false);
    str_t pwd = str(WIFI_PWD, false);
    wifi_client_join(&__wifi_client, &ssid, &pwd, WIFI_AUTH_CAPS_WPA2);
}

static void *__wifi_client_reconnect(event_t *event, void *sender, void *args, void *state) {
    wifi_client_failure_t *failure = args;
    error(CODE_NETWORK_ERROR, "wifi client failed to connect, reason=%i", failure->reason);

    if (__wifi_connect_retry_count >= WIFI_CONNECT_RETRY_ATTEMPTS) {
        error(CODE_NETWORK_ERROR, "failed to connect to wifi after %u attempts, restarting in 5 seconds", WIFI_CONNECT_RETRY_ATTEMPTS);
        __wifi_connect_retry_count = 0;
        os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __wifi_client_connect, NULL);
    } else {
        __wifi_connect_retry_count++;
        error(CODE_NETWORK_ERROR, "failed to connect to wifi %u times, retrying...", __wifi_connect_retry_count);
        __wifi_client_connect();
    }
    return NULL;
}

#endif


#if TEST_ENABLE_TCP_CLIENT

//======== TCP_CONNECTION ========//
static void __start_tcp_connection(void *state) {
    tcp_conn_t *conn = state;
    code_t result = tcp_conn_connect(&__conn);

    if (result != CODE_SUCCESS) {
        error(result, "failed to connect to remote host");
        __restart_func_id = os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_tcp_connection, conn);
    }
}

static void *__tcp_conn_state_changed(event_t *event, void *sender, void *args, void *state) {
    tcp_conn_t *conn = sender;
    tcp_conn_state_t prev_state = *(tcp_conn_state_t*)args;
    debug("tcp connection state changed from %i to %i", prev_state, conn->state);

    if (conn->state == TCP_CONN_STATE_DISCONNECTED) {
        __restart_func_id = os_reg_timed_func(to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, __start_tcp_connection, conn);
    }
    return NULL;
}

static void *__tcp_conn_connected(event_t *event, void *sender, void *args, void *state) {
    tcp_conn_t *conn = sender;
    debug("tcp connection established!");

    tcp_conn_disconnect(conn);
    return NULL;
}

#endif



//======== MODULE ========//
static void *__init_syscomm() {
    // TODO: init comm components, messages, etc.
    return NULL;
}

#if TEST_ENABLE_MOTION_SENSOR
static void *__motion_sensor_activated(event_t *event, void *sender, void *args, void *state) {
    sensor_t *sensor = args;
    debug("sensor activated!");
    return NULL;
}

static void *__motion_sensor_deactivated(event_t *event, void *sender, void *args, void *state) {
    sensor_t *sensor = args;
    debug("sensor deactivated!");
    return NULL;
}
#endif

code_t wifi_init() {
    __init_syscomm();

#if TEST_ENABLE_MOTION_SENSOR
    debug("initializing sensors");
    sensor_config_t config = {
        .trigger_pin = board_claim_pin(sys.board, 15),
        .deactivate_delay = to_ticks(1, TIME_PREC_S)
    };
    sensor_init(&wifi_module.motion_sensor, config);
    event_subscribe(&wifi_module.motion_sensor.on_activated, &__motion_sensor_activated, NULL);
    event_subscribe(&wifi_module.motion_sensor.on_deactivated, &__motion_sensor_deactivated, NULL);
#endif

#if TEST_ENABLE_WIFI_CLIENT
    debug("initializing network components");
    wifi_client_init(&__wifi_client);
    event_subscribe(&__wifi_client.on_connected, __wifi_client_connected, NULL);
    event_subscribe(&__wifi_client.on_disconnected, __wifi_client_reconnect, NULL);
    event_subscribe(&__wifi_client.on_failure, __wifi_client_reconnect, NULL);
#endif

#if TEST_ENABLE_TCP_CLIENT
    tcp_conn_init(&__conn);
    event_subscribe(&__conn.on_state_changed, __tcp_conn_state_changed, NULL);
    event_subscribe(&__conn.on_connected, __tcp_conn_connected, NULL);
#endif


#if TEST_ENABLE_HTTP_CLIENT
    http_client_init(&__http_client);
    http_headers_set(&__http_client.req.headers, "Authorization", "Bearer "HA_API_TOKEN);
    http_headers_set(&__http_client.req.headers, "Content-Type", "application/json");
    event_subscribe(&__http_client.on_headers_received, __on_http_headers_received, NULL);
    event_subscribe(&__http_client.on_content_received, __on_http_content_received, NULL);
    event_subscribe(&__http_client.on_req_completed, __on_http_req_completed, NULL);
#endif

#if TEST_ENABLE_AP_SCAN
    wifi_ap_scanner_init(&__wifi_scanner);
    event_subscribe(&__wifi_scanner.on_scan_results, __wifi_scan_results_handler, NULL);
    event_subscribe(&__wifi_scanner.on_scan_finished, __wifi_scan_finished_handler, NULL);
    __wifi_scanner.config.scan_type = WIFI_AP_SCAN_TYPE_ACTIVE;
    __wifi_scanner.config.update_mode = WIFI_UPDATE_MODE_POLL;
#endif

    // irq_t *irq = board_get_irq_type(sys.board, IRQ_TYPE_GPIO, 15);
    // actor_queue_t *queue;
    // actor_queue_add_irq(irq, IRQ_PRIORITY_USER_DEF, queue);

    return CODE_SUCCESS;
}

code_t wifi_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_SUCCESS;
}

code_t wifi_start() {
    

#if TEST_ENABLE_WIFI_CLIENT && !TEST_ENABLE_AP_SCAN
    __wifi_client_connect();
#elif TEST_ENABLE_AP_SCAN
    __start_wifi_scan(&__wifi_scanner);
#else
#error "no wifi test enabled"
#endif
    // TODO: called on first frame when the module should start functioning


    return CODE_SUCCESS;
}

code_t wifi_update() {
    // TODO: called every frame while the module is still running
#if TEST_ENABLE_MOTION_SENSOR
    sensor_update(&wifi_module.motion_sensor);
#endif

#if TEST_ENABLE_AP_SCAN
    if (__new_result) {
        __new_result = false;
        __handle_scan_results(&__wifi_scanner, __last_results);
    }

    if (__wifi_scanner.state > WIFI_AP_SCAN_STATE_IDLE) {
        wifi_ap_scanner_update(&__wifi_scanner);
    }
#endif

#if TEST_ENABLE_TCP_CLIENT
    if (__conn.state > TCP_CONN_STATE_DISCONNECTED) {
        tcp_conn_update(&__conn);
    }
#endif

#if TEST_ENABLE_WIFI_CLIENT
    if (__wifi_client.state > WIFI_CLIENT_STATE_DISCONNECTED) {
        wifi_client_update(&__wifi_client);
    }
#endif

#if TEST_ENABLE_HTTP_CLIENT
    if (__http_client.req.state > HTTP_REQ_STATE_UNSENT) {
        http_client_update(&__http_client);
    }
#endif

    // if (__http_client.req.state == HTTP_REQ_STATE_COMPLETED) {
        
    //     debug("http request completed with content:\n%s", __http_client.rsp.content.read_to_end(&__http_client.rsp.content));
    //     http_client_reset(&__http_client, false);
    //     os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    // }

    return CODE_SUCCESS;
}

code_t wifi_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}