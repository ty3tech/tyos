#include "t3/modules/tests/wifi/module.h"



#if TEST_ENABLE_AP_SCAN

static wifi_ap_scanner_t __wifi_scanner;
wifi_ap_array_t *__last_results = NULL;
static bool __new_result = false;
static id32_t __restart_func_id = 0;

//======== WIFI_SCANNER/CLIENT ========//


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
        if (wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED) {
            
            if (!strcmp(ap->ssid.text, WIFI_SSID)) {
                if (ap->rssi >= WIFI_CONNECT_RSSI_MIN) {
                    debug("found whatamesh network with rssi=%i", ap->rssi);
                    if (best_option == NULL) {
                        best_option = ap;
                    } else {
                        if (ap->rssi > best_option->rssi) {
                            best_option = ap;
                        }
                    }
                } else {
                    warn("found whatamesh network with rssi=%i, but below threshold %i", ap->rssi, WIFI_CONNECT_RSSI_MIN);
                }
            }
        }
#endif
    }

#if TEST_ENABLE_WIFI_CLIENT
    if (best_option != NULL) {
        // TODO: see if there are any other results with higher rssi?
        debug("found whatamesh network, joining access point with rssi=%i...", best_option->rssi);

        if (__wifi_scanner.state == WIFI_AP_SCAN_STATE_SCANNING) {
            wifi_ap_scanner_stop(&__wifi_scanner);
        }

        code_t result = wifi_client_test_join_ap(best_option);

        if (!SUCCESS) {
            if (__wifi_scanner.state == WIFI_AP_SCAN_STATE_IDLE) {
                __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, start_wifi_scan, &__wifi_scanner);
            }
        }
    }
#else
    __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, start_wifi_scan, &__wifi_scanner);
#endif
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
    if (wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTED ||
        wifi_client.state == WIFI_CLIENT_STATE_DISCONNECTING) {
        debug("scan finished, restarting in 5 seconds");
        __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, start_wifi_scan, &__wifi_scanner);
    }
}

static void *__wifi_scan_finished_handler(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_scanner_t *scanner = sender;
    __on_wifi_scan_finished(scanner);
    return NULL;
}

void start_wifi_scan(void *state) {
    info("starting wifi scan");
#if OS_CAPS(CORE_EVENTS)
    code_t result = wifi_ap_scanner_start(&__wifi_scanner);
#else
    code_t result = wifi_ap_scanner_start(&__wifi_scanner, __on_wifi_scan_results, __on_wifi_scan_finished);
#endif
    if (result != CODE_SUCCESS) {
        error(result, "failed to start wifi scan");
        __restart_func_id = os_rereg_timed_func(__restart_func_id, to_ticks(TIMED_FUNC_DELAY_SEC, TIME_PREC_S), 0, start_wifi_scan, &__wifi_scanner);
    }
}

void init_ap_scan_test() {
    wifi_ap_scanner_init(&__wifi_scanner);
    event_subscribe(&__wifi_scanner.on_scan_results, __wifi_scan_results_handler, NULL);
    event_subscribe(&__wifi_scanner.on_scan_finished, __wifi_scan_finished_handler, NULL);
    __wifi_scanner.config.scan_type = WIFI_AP_SCAN_TYPE_ACTIVE;
    __wifi_scanner.config.update_mode = WIFI_UPDATE_MODE_POLL;
}

void update_ap_scan_test() {
    if (__new_result) {
        __new_result = false;
        __handle_scan_results(&__wifi_scanner, __last_results);
    }

    if (__wifi_scanner.state > WIFI_AP_SCAN_STATE_IDLE) {
        wifi_ap_scanner_update(&__wifi_scanner);
    }
}

#endif

