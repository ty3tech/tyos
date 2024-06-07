#include "t3/net/scan.h"
#include "t3/log.h"


static void __default_config(wifi_scan_config_t *config) {
    config->scan_type = SCAN_TYPE_ACTIVE;
    config->ssid_len = 0;
    config->ssid[0] = '\0';
    config->update_mode = WIFI_UPDATE_MODE_IRQ;
}


code_t wifi_scanner_init(wifi_scanner_t *scanner) {
    __default_config(&scanner->config);
    scanner->impl = NULL;
    scanner->scan_in_progress = false;

    hal_wifi_scanner_init(scanner);
}

code_t wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_scan_result_t *result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner)) {
    if (scanner == NULL || on_scan_result == NULL) {
        return error(CODE_REQUIRED, "scanner and on_scan_result are required");
    }

    code_t result = hal_wifi_scanner_start(scanner, on_scan_result, on_scan_finished);

    if (result == CODE_SUCCESS) {
        // make sure this gets set in case the hal layer doesn't do it
        scanner->scan_in_progress = true;
    }

    return result;
}

code_t wifi_scanner_stop(wifi_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_REQUIRED, "scanner is required");
    }

    code_t result = hal_wifi_scanner_stop(scanner);

    if (result == CODE_SUCCESS) {
        // make sure this gets set in case the hal layer doesn't do it
        scanner->scan_in_progress = false;
    }
    
    return result;
}

code_t wifi_scanner_update(wifi_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_REQUIRED, "scanner is required");
    }

    return hal_wifi_scanner_update(scanner);
}