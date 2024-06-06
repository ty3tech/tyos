#pragma once

#include "t3/hal/core.h"


typedef enum {
    SCAN_TYPE_ACTIVE = 0,
    SCAN_TYPE_PASSIVE = 1,
} wifi_scan_type_t;

typedef enum {
    WIFI_UPDATE_MODE_IRQ = 0,
    WIFI_UPDATE_MODE_POLL = 1,
} wifi_update_mode_t;

typedef char wifi_ssid_t[32];

typedef struct {
    wifi_scan_type_t scan_type;
    len_t ssid_len;          ///< ssid length, 0=all
    wifi_ssid_t ssid;
    wifi_update_mode_t update_mode;
} wifi_scan_config_t;


typedef struct {
    unsigned int _0[5];
    unsigned char bssid[6];   ///< access point mac address
    unsigned short _1[2];
    len_t ssid_len;   ///< length of wlan access point name
    wifi_ssid_t ssid[32];   ///< wlan access point name
    unsigned int _2[5];
    unsigned short channel;   ///< wifi channel
    unsigned short _3;
    unsigned char auth_mode;  ///< wifi auth mode \ref CYW43_AUTH_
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