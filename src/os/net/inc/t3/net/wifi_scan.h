#pragma once

#include "t3/net/core.h"


#if OS_CAPS(NET_WIFI_CLIENT)


code_t wifi_ap_scanner_init(wifi_ap_scanner_t *scanner);
#if OS_CAPS(CORE_EVENTS)
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner);
#else
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_result)(wifi_ap_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner));
#endif
code_t wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner);
code_t wifi_ap_scanner_update(wifi_ap_scanner_t *scanner);

#endif