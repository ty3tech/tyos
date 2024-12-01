#pragma once

#include "t3/hal/core.h"
#include "t3/hal/stream.h"
#include "t3/core/containers/hashtable.h"
#include "t3/containers/array.h"


#if HAL_CAPS(WIFI)


#ifndef TCP_BUF_SIZE
#define TCP_BUF_SIZE 2048
#endif

#ifndef TCP_POLL_TIME_S
#define TCP_POLL_TIME_S 5
#endif

#define IP4ADDR_STRLEN_MAX 16

//======== WIFI_GENERAL =========//
typedef unsigned short net_port_t;
typedef unsigned int ipv4_addr_t;
typedef char ipv4_addr_str_t[IP4ADDR_STRLEN_MAX];
typedef uint8_t mac_addr_t[6];
typedef uint8_t wifi_channel_t;

typedef struct {
    ipv4_addr_t ip;
    ipv4_addr_t gw;
    ipv4_addr_t netmask;
    mac_addr_t mac;
} ipv4_binding_t;

#define IP_ADDR_EMPTY 0



//======== WIFI_SCANNER =========//

typedef enum {
    WIFI_UPDATE_MODE_IRQ = 0,
    WIFI_UPDATE_MODE_POLL = 1,
    WIFI_UPDATE_MODE_BLOCK = 2,
} wifi_update_mode_t;

typedef enum { ///< wifi auth mode \ref CYW43_AUTH_
    WIFI_AUTH_CAPS_OPEN = 0,
    WIFI_AUTH_CAPS_WEP_PSK = 1,
    WIFI_AUTH_CAPS_WPA = 2,
    WIFI_AUTH_CAPS_WPA2 = 4,
    WIFI_AUTH_CAPS_WPA3 = 8,
    WIFI_AUTH_CAPS_ENTERPRISE = 16,
    WIFI_AUTH_CAPS_WAPI = 32,
    WIFI_AUTH_CAPS_OWE = 64,
    WIFI_AUTH_CAPS_DPP = 128,
    WIFI_AUTH_CAPS_MAX = 256,
} wifi_auth_caps_t;


typedef char wifi_ssid_t[32];
// TODO: make this more sophisticated to support encryption/secrets/etc.?
typedef char wifi_password_t[64];

typedef enum {
    // WIFI_AP_SCAN_STATE_UNINITIALIZED = 0,
    WIFI_AP_SCAN_STATE_IDLE = 0,
    WIFI_AP_SCAN_STATE_START_REQUESTED = 1,
    WIFI_AP_SCAN_STATE_SCANNING = 2,
    WIFI_AP_SCAN_STATE_STOP_REQUESTED = 3,
} wifi_ap_scan_state_t;

typedef enum {
    WIFI_AP_SCAN_TYPE_ACTIVE = 0,
    WIFI_AP_SCAN_TYPE_PASSIVE = 1,
} wifi_ap_scan_type_t;

typedef struct {
    wifi_ap_scan_type_t scan_type;
    str_t ssid;
    wifi_update_mode_t update_mode;
    bool show_hidden;
    wifi_channel_t channel;
} wifi_ap_scan_config_t;

#if HAL_CAPS(IRQ)
#define WIFI_AP_SCAN_CONFIG_DEFAULT() (wifi_ap_scan_config_t){ \
    .scan_type = WIFI_AP_SCAN_TYPE_ACTIVE, \
    .ssid = EMPTY_STR, \
    .update_mode = WIFI_UPDATE_MODE_IRQ, \
}
#else
#define WIFI_AP_SCAN_CONFIG_DEFAULT() (wifi_ap_scan_config_t){ \
    .scan_type = WIFI_AP_SCAN_TYPE_ACTIVE, \
    .ssid = EMPTY_STR, \
    .update_mode = WIFI_UPDATE_MODE_POLL, \
}
#endif

typedef struct {
    unsigned char bssid[6];   ///< access point mac address
    str_t ssid;   ///< wlan access point name
    unsigned short channel;   ///< wifi channel
    wifi_auth_caps_t auth_caps;  ///< wifi auth mode \ref CYW43_AUTH_
    unsigned short rssi;       ///< signal strength
    impl_t impl;
} wifi_access_point_t;

typedef struct {
    wifi_ap_scan_config_t config;
    wifi_ap_scan_state_t state;
    void *impl; 
#if OS_CAPS(CORE_EVENTS)
    event_t on_scan_results;
    event_t on_scan_finished;
#endif
} wifi_ap_scanner_t;



extern code_t hal_wifi_ap_scanner_init(wifi_ap_scanner_t *scanner);
#if OS_CAPS(CORE_EVENTS)
extern code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner);
#else
extern code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_results)(wifi_ap_scanner_t *scaner, wifi_ap_array_t *results), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner));
#endif
extern code_t hal_wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner);
extern code_t hal_wifi_ap_scanner_update(wifi_ap_scanner_t *scanner);




//======== WIFI_CLIENT =========//
#ifndef HTTP_CLIENT_CUSTOM_DATA
#define HTTP_CLIENT_CUSTOM_DATA
#endif

typedef enum {
    WIFI_CLIENT_STATE_DISCONNECTED = 0,
    WIFI_CLIENT_STATE_CONNECTING = 1,
    WIFI_CLIENT_STATE_CONNECTED = 2,
    WIFI_CLIENT_STATE_DISCONNECTING = 3,
} wifi_client_state_t;

typedef struct {
    ticks_t connect_timeout;
} wifi_client_config_t;


typedef struct {
    wifi_client_config_t config;
    wifi_access_point_t *ap;
    uint16_t aid;             /**< authentication id assigned by the connected AP */
#if OS_CAPS(CORE_EVENTS)
    event_t on_connected;
    event_t on_disconnected;
    event_t on_failure;
#endif
    ipv4_binding_t ip_binding;
    wifi_client_state_t state;
    void *impl;
    // TODO: example of injecting custom data/fields into a base class from an implementation lib
    HTTP_CLIENT_CUSTOM_DATA
} wifi_client_t;


extern code_t hal_wifi_client_init(wifi_client_t *client);
extern code_t hal_wifi_client_update(wifi_client_t *client);
extern code_t hal_wifi_client_join_ap(wifi_client_t *client, wifi_access_point_t *ap, str_t *pwd);
extern code_t hal_wifi_client_join(wifi_client_t *client, str_t *ssid, str_t *pwd, wifi_auth_caps_t auth_caps);
extern code_t hal_wifi_client_leave(wifi_client_t *client);
extern code_t hal_wifi_client_dispose(wifi_client_t *client);




//======== TCP =========//
typedef enum {
    TCP_CONN_STATE_DISCONNECTED = 0,
    TCP_CONN_STATE_CONNECTING = 1,
    TCP_CONN_STATE_CONNECTED = 2,
    TCP_CONN_STATE_DISCONNECTING = 3,
} tcp_conn_state_t;

typedef struct {
    time_base_t connect_timeout_ms;
} tcp_conn_config_t;

typedef struct {
    tcp_conn_config_t config;
    ipv4_addr_t local_addr;
    net_port_t local_port;
    str_t ip_or_hostname;
    ipv4_addr_t remote_addr;
    net_port_t remote_port;
    tcp_conn_state_t state;
    ticks_t state_time;
    bytes_t buf;
#if OS_CAPS(CORE_EVENTS)
    event_t on_connected;
    event_t on_disconnected;
    event_t on_state_changed;
    event_t on_sent;
    event_t on_received;
    event_t on_polled;
    event_t on_error;
    stream_t stream;
#endif
    void *impl;
} tcp_conn_t;


extern code_t hal_tcp_conn_init(tcp_conn_t *self);
extern code_t hal_tcp_conn_connect(tcp_conn_t *conn);
extern code_t hal_tcp_conn_send(tcp_conn_t *conn, void *buf, len_t len);
extern code_t hal_tcp_conn_disconnect(tcp_conn_t *conn);
extern code_t hal_tcp_conn_update(tcp_conn_t *conn);




//======== HTTP =========//
typedef enum {
    NET_SCHEME_HTTP = 0,
    NET_SCHEME_HTTPS = 1,
} net_scheme_t;

typedef enum {
    HTTP_REQ_METHOD_GET = 0,
    HTTP_REQ_METHOD_POST = 1,
    HTTP_REQ_METHOD_PUT = 2,
    HTTP_REQ_METHOD_DELETE = 3,
    HTTP_REQ_METHOD_HEAD = 4,
    HTTP_REQ_METHOD_OPTIONS = 5,
    HTTP_REQ_METHOD_PATCH = 6,
    // did copilot make these up? or does esp not implement them?
    HTTP_REQ_METHOD_CONNECT = 7,
    HTTP_REQ_METHOD_TRACE = 8,
    HTTP_REQ_METHOD_NOTIFY = 9,
    HTTP_REQ_METHOD_SUBSCRIBE = 10,
    HTTP_REQ_METHOD_UNSUBSCRIBE = 11,
    HTTP_REQ_METHOD_COPY = 12,
    HTTP_REQ_METHOD_MOVE = 13,
    HTTP_REQ_METHOD_LOCK = 14,
    HTTP_REQ_METHOD_UNLOCK = 15,
    HTTP_REQ_METHOD_PROPFIND = 16,
    HTTP_REQ_METHOD_PROPPATCH = 17,
    HTTP_REQ_METHOD_MKCOL = 18,
    HTTP_REQ_METHOD_REPORT = 19,
} http_req_method_t;

typedef struct {
    net_scheme_t scheme;
    char_t *host;
    ipv4_addr_t ip4_addr;
    net_port_t port;
    char_t *path;
    char_t *query;
    char_t *fragment;
} url_t;

typedef unsigned int http_response_code_t;


// TODO: decouple this from lwip and translate codes in hal?
typedef enum {
    /** File successfully received */
    HTTP_REQ_ERR_NONE      = 0,
    /** Unknown error */
    HTTP_REQ_ERR_UNKNOWN   = 1,
    /** Connection to server failed */
    HTTP_REQ_ERR_CONNECT   = 2,
    /** Failed to resolve server hostname */
    HTTP_REQ_ERR_HOSTNAME  = 3,
    /** Connection unexpectedly closed by remote server */
    HTTP_REQ_ERR_CLOSED    = 4,
    /** Connection timed out (server didn't respond in time) */
    HTTP_REQ_ERR_TIMEOUT   = 5,
    /** Server responded with an error code */
    HTTP_REQ_ERR_SVR_RESP  = 6,
    /** Local memory error */
    HTTP_REQ_ERR_MEM       = 7,
    /** Local abort */
    HTTP_REQ_ERR_LOCAL_ABORT   = 8,
    /** Content length mismatch */
    HTTP_REQ_ERR_CONTENT_LEN = 9
} http_req_err_t;

typedef enum {
    HTTP_REQ_STATE_UNSENT,
    HTTP_REQ_STATE_RESOLVING,
    HTTP_REQ_STATE_CONNECTED,
    HTTP_REQ_STATE_SENDING,
    HTTP_REQ_STATE_SENT,
    HTTP_REQ_STATE_HEADERS_RECEIVED,
    HTTP_REQ_STATE_CONTENT_RECEIVING,
    HTTP_REQ_STATE_CONTENT_RECEIVED,
    HTTP_REQ_STATE_COMPLETED,
    HTTP_REQ_STATE_DISCONNECTED,
} http_req_state_t;

typedef struct {
    char *name;
    char *value;
} http_header_t;

typedef struct {
    hashtable_t table;
    len_t count;
    len_t size;
} http_headers_t;

typedef struct {
    http_headers_t headers;
    http_req_method_t method;
    url_t url;
    // TODO: move some fields over to http_response?
    stream_t content;
    http_req_state_t state;
    http_req_err_t error;
} http_req_t;

// TODO: base class for http request/response? unnecessary?
typedef struct {
    http_headers_t headers;
    stream_t content;
} http_msg_t;

typedef struct {
    http_headers_t headers;
    stream_t content;
    len_t content_len;
    http_response_code_t status_code;
} http_rsp_t;

typedef struct {
    http_req_t req;
    http_rsp_t rsp;
    bool is_connected;
    void *impl;
#if OS_CAPS(CORE_EVENTS)
    event_t on_headers_received;
    event_t on_content_received;
    event_t on_req_completed;
    event_t on_failure;
#endif
} http_client_t;


extern code_t hal_http_client_init(http_client_t *self);
extern code_t hal_http_client_send(http_client_t *self);
extern code_t hal_http_client_update(http_client_t *self);
extern code_t hal_http_client_end_req(http_client_t *self, bool disconnect);
extern code_t hal_http_client_dispose(http_client_t *self);

#endif