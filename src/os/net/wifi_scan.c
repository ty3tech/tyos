#include "t3/net/wifi_scan.h"
#include "t3/core/log.h"


#if OS_CAPS(NET_WIFI_CLIENT)


typed_array_impl(wifi_ap, wifi_access_point);



typedef void(*wifi_ap_scanner_event_handler_t)(wifi_ap_scanner_t *scanner);


#if OS_CAPS(CORE_EVENTS)
static void *__wifi_scan_finished_handler(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_scanner_t *scanner = sender;
    wifi_access_point_t *result = args;
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;
    return NULL;
}
#else
static wifi_ap_scanner_event_handler_t __on_scan_finished_callback = NULL;
static void *__on_scan_finished(wifi_ap_scanner_t *scanner) {
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;
    __on_scan_finished_callback = NULL;
}
#endif

code_t wifi_ap_scanner_init(wifi_ap_scanner_t *scanner) {
    scanner->config = WIFI_AP_SCAN_CONFIG_DEFAULT();
    scanner->impl = NULL;
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;
#if OS_CAPS(CORE_EVENTS)
    event_init(&scanner->on_scan_results);
    event_init(&scanner->on_scan_finished);

    event_subscribe(&scanner->on_scan_finished, __wifi_scan_finished_handler, NULL);
#endif

    return hal_wifi_ap_scanner_init(scanner);
}

#if OS_CAPS(CORE_EVENTS)
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner) {
#else
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_results)(wifi_ap_scanner_t *scaner, wifi_ap_array_t *results), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner)) {
    validate(on_scan_results != NULL);
#endif

    validate(scanner != NULL);
    validate(scanner->state == WIFI_AP_SCAN_STATE_IDLE);
    scanner->state = WIFI_AP_SCAN_STATE_START_REQUESTED;

    code_t result = CODE_SUCCESS;

#if OS_CAPS(CORE_EVENTS)
    result = hal_wifi_ap_scanner_start(scanner);
#else
    __on_scan_finished_callback = on_scan_finished;
    result = hal_wifi_ap_scanner_start(scanner, on_scan_results, on_scan_finished);
#endif

    if (result == CODE_SUCCESS) {
        scanner->state = WIFI_AP_SCAN_STATE_SCANNING;
    } else {
        scanner->state = WIFI_AP_SCAN_STATE_IDLE;
    }

    return result;
}

code_t wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    validate(scanner != NULL);

    if (scanner->state == WIFI_AP_SCAN_STATE_START_REQUESTED || 
        scanner->state == WIFI_AP_SCAN_STATE_SCANNING) {
        scanner->state = WIFI_AP_SCAN_STATE_STOP_REQUESTED;
        return hal_wifi_ap_scanner_stop(scanner);
    } else {
        return error(CODE_INVALID_STATE, "scanner must be in scanning state to stop");
    }
}

code_t wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    validate(scanner != NULL);

    return hal_wifi_ap_scanner_update(scanner);
}

#endif // NET_WIFI