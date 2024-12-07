#pragma once


#include "t3/net/wifi.h"


#if OS_CAPS(NET_WIFI_CLIENT)


typed_array_def(wifi_ap, wifi_access_point);


code_t wifi_ap_scanner_init(wifi_ap_scanner_t *scanner);
#if OS_CAPS(CORE_EVENTS)
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner);
#else
code_t wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_results)(wifi_ap_scanner_t *scaner, wifi_ap_array_t *results), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner));
#endif
code_t wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner);
code_t wifi_ap_scanner_update(wifi_ap_scanner_t *scanner);

#endif