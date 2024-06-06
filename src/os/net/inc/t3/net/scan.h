#pragma once

#include "t3/core.h"
#include "t3/hal/net.h"



code_t wifi_scanner_init(wifi_scanner_t *scanner);
code_t wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_scan_result_t *result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner));
code_t wifi_scanner_stop(wifi_scanner_t *scanner);
code_t wifi_scanner_update(wifi_scanner_t *scanner);