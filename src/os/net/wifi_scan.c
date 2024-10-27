#include "t3/net/wifi_scan.h"
#include "t3/log.h"


#if HAL_CAPS(WIFI)
#if SYS_CAPS(NET_WIFI_CLIENT)


static void __default_config(wifi_scan_config_t *config) {
    config->scan_type = WIFI_SCAN_TYPE_ACTIVE;
    config->ssid = EMPTY_STR;
    config->update_mode = WIFI_UPDATE_MODE_IRQ;
}


code_t wifi_scanner_init(wifi_scanner_t *scanner) {
    __default_config(&scanner->config);
    scanner->impl = NULL;
    scanner->state = WIFI_SCAN_STATE_IDLE;

    hal_wifi_scanner_init(scanner);
}

code_t wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner)) {
    if (scanner == NULL || on_scan_result == NULL) {
        return error(CODE_REQUIRED, "scanner and on_scan_result are required");
    }

    if (scanner->state != WIFI_SCAN_STATE_IDLE) {
        return error(CODE_INVALID_STATE, "scanner must be in idle state to start, state=%i", scanner->state);
    }

    scanner->state = WIFI_SCAN_STATE_START_REQUESTED;

    return hal_wifi_scanner_start(scanner, on_scan_result, on_scan_finished);
}

code_t wifi_scanner_stop(wifi_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_REQUIRED, "scanner is required");
    }

    if (scanner->state == WIFI_SCAN_STATE_START_REQUESTED) {
        // simply cancel the start request
        scanner->state = WIFI_SCAN_STATE_IDLE;
    } else if (scanner->state != WIFI_SCAN_STATE_SCANNING) {
        return error(CODE_INVALID_STATE, "scanner must be in scanning state to stop");
    }

    scanner->state = WIFI_SCAN_STATE_STOP_REQUESTED;

    return hal_wifi_scanner_stop(scanner);
}

code_t wifi_scanner_update(wifi_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_REQUIRED, "scanner is required");
    }

    return hal_wifi_scanner_update(scanner);
}

#endif // NET_WIFI
#endif // NET_WIFI