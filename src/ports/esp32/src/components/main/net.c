#include "t3/esp32/core.h"
#include "esp_wifi.h"
#include "t3/hal/net.h"



code_t hal_wifi_scanner_init(wifi_scanner_t *scanner) {
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    
    try_raise(esp_wifi_init(&cfg));

    esp_wifi_set_mode(WIFI_MODE_AP);
}

code_t hal_wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner));

code_t hal_wifi_scanner_stop(wifi_scanner_t *scanner);

code_t hal_wifi_scanner_update(wifi_scanner_t *scanner);