#include "t3/esp32/core.h"
#include "t3/esp32/net.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "t3/hal/net.h"


static wifi_scan_config_t __esp_scan_cfg = WIFI_SCAN_PARAMS_DEFAULT_CONFIG();
static void(*__scan_result_callback)(wifi_ap_scanner_t *scanner, wifi_access_point_t result) = NULL;
static void(*__scan_finished_callback)(wifi_ap_scanner_t *scanner) = NULL;
static wifi_access_point_t __ap_result;
static wifi_ap_record_t __esp_ap_result;
static wifi_ap_scanner_t *__active_scanner;

static void __wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    wifi_event_t event = (wifi_event_t)event_id;
    if (event == WIFI_EVENT_SCAN_DONE) {
        if (__scan_finished_callback) {
            __scan_finished_callback(NULL);
        }
    } 
}

void t3_esp32_init_networking() {
    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, __wifi_event_handler, NULL, NULL);
}


static wifi_scan_type_t __translate_scan_type(wifi_ap_scan_type_t type) {

    
    switch (type) {
        case WIFI_AP_SCAN_TYPE_ACTIVE:
            return WIFI_SCAN_TYPE_ACTIVE;
        case WIFI_AP_SCAN_TYPE_PASSIVE:
            return WIFI_SCAN_TYPE_PASSIVE;
        default:
            return WIFI_SCAN_TYPE_ACTIVE;
    }
}

static void __translate_wifi_scan_config(wifi_ap_scan_config_t *config) {
    __esp_scan_cfg.show_hidden = config->show_hidden;
    __esp_scan_cfg.scan_type = __translate_scan_type(config->scan_type);
    __esp_scan_cfg.ssid = (uint8_t *)config->ssid.text;
    __esp_scan_cfg.channel = config->channel;
}


code_t hal_wifi_ap_scanner_init(wifi_ap_scanner_t *scanner) {
    // wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    // try_raise(esp_wifi_init(&cfg));

    scanner->impl = NULL;
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;

    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_EVENTS)
code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner) {
#else
code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_result)(wifi_ap_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner)) {
        __scan_result_callback = on_scan_result;
        __scan_finished_callback = on_scan_finished;
#endif
    __translate_wifi_scan_config(&scanner->config);

    hal_try_fail(esp_wifi_scan_start(&__esp_scan_cfg, scanner->config.update_mode == WIFI_UPDATE_MODE_BLOCK));

    return CODE_SUCCESS;
}

code_t hal_wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    return hal_try(esp_wifi_scan_stop());
}

code_t hal_wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    uint16_t count = 1;
    wifi_access_point_t ap;
    
    wifi_ap_record_t esp_ap;
    hal_try_fail(esp_wifi_scan_get_ap_records(&count, &__esp_ap_result));

    if (count == 1) {
        
    }
    
    return CODE_SUCCESS;
}