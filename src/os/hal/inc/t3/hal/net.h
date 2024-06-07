#pragma once

#include "t3/hal/core.h"


#if HAL_CAPS_WIFI


#ifndef TCP_BUF_SIZE
#define TCP_BUF_SIZE 2048
#endif

#ifndef TCP_POLL_TIME_S
#define TCP_POLL_TIME_S 5
#endif


//======== WIFI_GENERAL =========//
typedef enum {
    WIFI_UPDATE_MODE_IRQ = 0,
    WIFI_UPDATE_MODE_POLL = 1,
} wifi_update_mode_t;

typedef enum { ///< wifi auth mode \ref CYW43_AUTH_
    WIFI_AUTH_CAPS_OPEN = 0,
    WIFI_AUTH_CAPS_WEP_PSK = 1,
    WIFI_AUTH_CAPS_WPA = 2,
    WIFI_AUTH_CAPS_WPA2 = 4,
} wifi_auth_caps_t;


typedef char wifi_ssid_t[32];
// TODO: make this more sophisticated to support encryption/secrets/etc.?
typedef char wifi_password_t[64];

#ifndef IP_ADDR_T
typedef unsigned int ip_addr_t;
#endif



//======== WIFI_SCANNER =========//
typedef enum {
    WIFI_SCAN_STATE_IDLE = 0,
    WIFI_SCAN_STATE_START_REQUESTED = 1,
    WIFI_SCAN_STATE_SCANNING = 2,
    WIFI_SCAN_STATE_STOP_REQUESTED = 3,
} wifi_scan_state_t;

typedef enum {
    WIFI_SCAN_TYPE_ACTIVE = 0,
    WIFI_SCAN_TYPE_PASSIVE = 1,
} wifi_scan_type_t;

typedef struct {
    wifi_scan_type_t scan_type;
    str_t ssid;
    wifi_update_mode_t update_mode;
} wifi_scan_config_t;

typedef struct {
    unsigned char bssid[6];   ///< access point mac address
    str_t ssid;   ///< wlan access point name
    unsigned short channel;   ///< wifi channel
    wifi_auth_caps_t auth_caps;  ///< wifi auth mode \ref CYW43_AUTH_
    unsigned short rssi;       ///< signal strength
} wifi_access_point_t;

typedef struct {
    wifi_scan_config_t config;
    wifi_scan_state_t state;
    void *impl; 
} wifi_scanner_t;


extern code_t hal_wifi_scanner_init(wifi_scanner_t *scanner);
extern code_t hal_wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_scanner_t *scanner));
extern code_t hal_wifi_scanner_stop(wifi_scanner_t *scanner);
extern code_t hal_wifi_scanner_update(wifi_scanner_t *scanner);




//======== WIFI_CLIENT =========//
typedef struct {
    ticks_t connect_timeout;
} wifi_client_config_t;


typedef struct {
    wifi_client_config_t config;
    wifi_access_point_t *ap;
    event_t on_connected;
    event_t on_disconnected;
    event_t on_sent;
    event_t on_received;
    event_t on_polled;
    unsigned remote_addr;
    unsigned remote_port;
    uint8_t buffer[TCP_BUF_SIZE];
    int buffer_len;
    int sent_len;
    bool complete;
    int run_count;
    bool connected;
    void *impl;
} wifi_client_t;


extern void hal_wifi_client_init(wifi_client_t *client);
extern code_t hal_wifi_client_join(wifi_client_t *client, wifi_access_point_t *ap, str_t pwd);
extern code_t hal_wifi_client_connect(wifi_client_t *client, str_t ip_or_hostname, unsigned port);





#endif