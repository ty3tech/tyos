#pragma once

#include "t3/hal/core.h"


#if HAL_CAPS_WIFI

typedef enum {
    SCAN_TYPE_ACTIVE = 0,
    SCAN_TYPE_PASSIVE = 1,
} wifi_scan_type_t;

typedef enum {
    WIFI_UPDATE_MODE_IRQ = 0,
    WIFI_UPDATE_MODE_POLL = 1,
} wifi_update_mode_t;


typedef enum { ///< wifi auth mode \ref CYW43_AUTH_
    WIFI_AUTH_OPEN = 0,
    WIFI_AUTH_WPA_TKIP_PSK = 0x00200002,
    WIFI_AUTH_WPA2_AES_PSK = 0x00400004,
    WIFI_AUTH_WPA2_MIXED_PSK = 0x00400006,
} wifi_auth_mode_t;

typedef char wifi_ssid_t[32];

typedef struct {
    wifi_scan_type_t scan_type;
    len_t ssid_len;          ///< ssid length, 0=all
    wifi_ssid_t ssid;
    wifi_update_mode_t update_mode;
} wifi_scan_config_t;


typedef struct {
    unsigned char bssid[6];   ///< access point mac address
    len_t ssid_len;   ///< length of wlan access point name
    wifi_ssid_t ssid[32];   ///< wlan access point name
    unsigned short channel;   ///< wifi channel
    wifi_auth_mode_t auth_mode;  ///< wifi auth mode \ref CYW43_AUTH_
    unsigned short rssi;       ///< signal strength
} wifi_scan_result_t;


typedef struct {
    wifi_scan_config_t config;
    bool scan_in_progress;
    void *impl; 
} wifi_scanner_t;


extern code_t hal_wifi_scanner_init(wifi_scanner_t *scanner);
extern code_t hal_wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_scan_result_t *result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner));
extern code_t hal_wifi_scanner_stop(wifi_scanner_t *scanner);
extern code_t hal_wifi_scanner_update(wifi_scanner_t *scanner);

#endif