#include "t3/net/wifi_scan.h"
#include "t3/log.h"


#if OS_CAPS(NET_WIFI_CLIENT)


code_t wifi_ap_scanner_init(wifi_ap_scanner_t *scanner) {
    scanner->config = WIFI_AP_SCAN_CONFIG_DEFAULT();
    scanner->impl = NULL;
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;
#if OS_CAPS(CORE_EVENTS)
    event_init(&scanner->on_scan_result);
    event_init(&scanner->on_scan_finished);
#endif

    return hal_wifi_ap_scanner_init(scanner);
}

#if OS_CAPS(CORE_EVENTS)
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner) {
#else
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_result)(wifi_ap_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner)) {
    validate(on_scan_result != NULL);
#endif

    validate(scanner != NULL);
    validate(scanner->state == WIFI_AP_SCAN_STATE_IDLE);
    scanner->state = WIFI_AP_SCAN_STATE_START_REQUESTED;

#if OS_CAPS(CORE_EVENTS)
    return hal_wifi_ap_scanner_start(scanner);
#else
    return hal_wifi_ap_scanner_start(scanner, on_scan_result, on_scan_finished);
#endif
}

code_t wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    validate(scanner != NULL);

    if (scanner->state == WIFI_AP_SCAN_STATE_START_REQUESTED) {
        // simply cancel the start request
        scanner->state = WIFI_AP_SCAN_STATE_IDLE;
    } else if (scanner->state != WIFI_AP_SCAN_STATE_SCANNING) {
        return error(CODE_INVALID_STATE, "scanner must be in scanning state to stop");
    }

    scanner->state = WIFI_AP_SCAN_STATE_STOP_REQUESTED;

    return hal_wifi_ap_scanner_stop(scanner);
}

code_t wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    validate(scanner != NULL);

    return hal_wifi_ap_scanner_update(scanner);
}

#endif // NET_WIFI