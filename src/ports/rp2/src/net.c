#include "t3/rp2/net.h"
#include "t3/log.h"
#include "pico/cyw43_arch.h"

code_t rp2_net_init() {
    int err = cyw43_arch_init();

    if (err) {
        return error(CODE_ERROR, "cyw43 failed to initialise with err: %i", err);
    }

    cyw43_arch_enable_sta_mode();

    debug("cyw43_arch initialized");
    
    return CODE_SUCCESS;
}

code_t rp2_net_deinit() {
    cyw43_arch_deinit();
    return CODE_SUCCESS;
}


static void(*__on_scan_result_callback)(wifi_scanner_t *scanner, wifi_scan_result_t *result) = NULL;
static void(*__on_scan_finished_callback)(wifi_scanner_t *scanner) = NULL;

static int __on_wifi_scan_result(void *env, const cyw43_ev_scan_result_t *result) {
    wifi_scanner_t *scanner = env;
    wifi_scan_result_t scan_result = {
        .rssi = result->rssi,
        .channel = result->channel,
        .auth_mode = result->auth_mode,
        .ssid_len = result->ssid_len,
    };
    memcpy(scan_result.ssid, result->ssid, result->ssid_len);
    memcpy(scan_result.bssid, result->bssid, 6);

    if (__on_scan_result_callback != NULL) {
        __on_scan_result_callback(scanner, &scan_result);
    } else {
        error(CODE_INVALID_STATE, "no scan result callback set");
        hal_wifi_scanner_stop(scanner);
    }
}

code_t hal_wifi_scanner_init(wifi_scanner_t *scanner) {
    scanner->impl = &cyw43_state;

#if PICO_CYW43_ARCH_POLL
    scanner->config.update_mode = WIFI_UPDATE_MODE_POLL;
#else
    scanner->config.update_mode = WIFI_UPDATE_MODE_IRQ;
#endif
    return CODE_SUCCESS;
}

code_t hal_wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scanner, wifi_scan_result_t *result),
    void(*on_scan_finished)(wifi_scanner_t *scanner)) {
    hal_wifi_scanner_update(scanner);
    
    // if (scanner->scan_in_progress && !cyw43_wifi_scan_active(&cyw43_state)) {
    //     scanner->scan_in_progress = false;
    //     __on_scan_result_callback = NULL;
    //     __on_scan_finished_callback = NULL;
    // }
    
    if (!scanner->scan_in_progress) {
        __on_scan_result_callback = on_scan_result;
        __on_scan_finished_callback = on_scan_finished;

        cyw43_wifi_scan_options_t scan_options = {0};
        scan_options.scan_type = scanner->config.scan_type;
        scan_options.ssid_len = scanner->config.ssid_len;
        memcpy(scan_options.ssid, scanner->config.ssid, scanner->config.ssid_len);

        int err = cyw43_wifi_scan(&cyw43_state, &scan_options, scanner, &__on_wifi_scan_result);
        if (err == 0) {
            scanner->scan_in_progress = true;
            return CODE_SUCCESS;
        } else {
            __on_scan_result_callback = NULL;
            __on_scan_finished_callback = NULL;
            return error(CODE_ERROR, "failed to start scan with err: %i", err);
        }
    } else {
        return error(CODE_INVALID_STATE, "wifi scan already in progress");
    }
}

code_t hal_wifi_scanner_update(wifi_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_NULL_REF, "scanner is NULL");
    }

    if (scanner->config.update_mode == WIFI_UPDATE_MODE_POLL) {
        cyw43_arch_poll();
        // you can poll as often as you like, however if you have nothing else to do you can
        // choose to sleep until either a specified time, or cyw43_arch_poll() has work to do:
        // cyw43_arch_wait_for_work_until(scan_time);
    }

    bool was_scan_in_progress = scanner->scan_in_progress;
    scanner->scan_in_progress = cyw43_wifi_scan_active(&cyw43_state);

    if (!scanner->scan_in_progress) {
        __on_scan_result_callback = NULL;
        if (was_scan_in_progress && __on_scan_finished_callback != NULL) {
            __on_scan_finished_callback(scanner);
        }
        __on_scan_finished_callback = NULL;
    }
    
    return CODE_SUCCESS;
}


code_t hal_wifi_scanner_stop(wifi_scanner_t *scanner) {
    // not sure if explicit cancelation is possible?
    __on_scan_result_callback = NULL;
    cyw43_wifi_scan(&cyw43_state, NULL, NULL, NULL);
}