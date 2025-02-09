#pragma once

#include "t3/text.h"
#include "t3/hal/core.h"
#include "t3/core/stream.h"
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
#define IP_ADDR_EMPTY 0
#define NET_PORT_EMPTY 0


//======== IP/NET_GENERAL =========//
typedef uint16_t net_port_t;
typedef uint32_t ipv4_addr_t;
typedef char ipv4_addr_str_t[IP4ADDR_STRLEN_MAX];
typedef uint8_t mac_addr_t[6];
typedef uint8_t wifi_channel_t;

typedef struct {
    ipv4_addr_t ip;
    ipv4_addr_t gw;
    ipv4_addr_t netmask;
    mac_addr_t mac;
} ipv4_binding_t;

typedef enum {
    IP_CONN_STATE_DISCONNECTED = 0,
    IP_CONN_STATE_CONNECTING = 1,
    IP_CONN_STATE_CONNECTED = 2,
    IP_CONN_STATE_DISCONNECTING = 3,
} ip_conn_state_t;

typedef struct {
    ipv4_binding_t *local_binding;
    net_port_t local_port;
    ipv4_addr_t remote_addr;
    net_port_t remote_port;
    ip_conn_state_t state;
} ipv4_conn_t;




//======== TCP =========//
#if OS_CAPS(NET_TCP)



typedef struct {
    time_base_t connect_timeout_ms;
} tcp_client_config_t;

typedef struct {
    tcp_client_config_t config;
    ipv4_addr_t local_addr;
    net_port_t local_port;
    str_t ip_or_hostname;
    ipv4_addr_t remote_addr;
    net_port_t remote_port;
    ip_conn_state_t state;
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
} tcp_client_t; 
// TODO: rename to tcp_client, use tcp_conn as a struct for the connection info itself
// to be used elsewhere i.e. in a tcp_server_t, http_client, etc.

extern code_t hal_tcp_client_init(tcp_client_t *self);
extern code_t hal_tcp_client_connect(tcp_client_t *conn);
extern code_t hal_tcp_client_send(tcp_client_t *conn, void *buf, len_t len);
extern code_t hal_tcp_client_disconnect(tcp_client_t *conn);
extern code_t hal_tcp_client_update(tcp_client_t *conn);

#endif





//======== WIFI_GENERAL =========//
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

typedef uint16_t wifi_ap_auth_id_t;

#define WIFI_AUTH_ID_NONE 0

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
    int rssi;       ///< signal strength
    impl_t impl;
} wifi_access_point_t; // TODO: rename to wifi_ap_t
#endif





//======== WIFI_SCANNER =========//
#if OS_CAPS(NET_WIFI_SCAN)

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
#endif





//======== WIFI_CLIENT =========//
#if OS_CAPS(NET_WIFI_CLIENT)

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
#endif





#if OS_CAPS(NET_HTTP)
//======== HTTP =========//
typedef enum {
    NET_SCHEME_HTTP = 0,
    NET_SCHEME_HTTPS = 1,
    NET_SCHEME_UNKNOWN = 2,
} net_scheme_t;

typedef enum {
    HTTP_REQ_METHOD_ANY = -2,
    HTTP_REQ_METHOD_UNKNOWN = -1,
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


typedef enum {
    HTTP_RSP_CODE_0_UNKNOWN = 0,
    HTTP_RSP_CODE_200_OK = 200,
    HTTP_RSP_CODE_201_CREATED = 201,
    HTTP_RSP_CODE_202_ACCEPTED = 202,
    HTTP_RSP_CODE_204_NO_CONTENT = 204,
    HTTP_RSP_CODE_206_PARTIAL_CONTENT = 206,
    HTTP_RSP_CODE_207_MULTI_STATUS = 207,
    HTTP_RSP_CODE_301_MOVED_PERMANENTLY = 301,
    HTTP_RSP_CODE_302_FOUND = 302,
    HTTP_RSP_CODE_303_SEE_OTHER = 303,
    HTTP_RSP_CODE_304_NOT_MODIFIED = 304,
    HTTP_RSP_CODE_307_TEMPORARY_REDIRECT = 307,
    HTTP_RSP_CODE_308_PERMANENT_REDIRECT = 308,
    HTTP_RSP_CODE_400_BAD_REQUEST = 400,
    HTTP_RSP_CODE_401_UNAUTHORIZED = 401,
    HTTP_RSP_CODE_403_FORBIDDEN = 403,
    HTTP_RSP_CODE_404_NOT_FOUND = 404,
    HTTP_RSP_CODE_405_METHOD_NOT_ALLOWED = 405,
    HTTP_RSP_CODE_408_REQUEST_TIMEOUT = 408,
    HTTP_RSP_CODE_413_CONTENT_TOO_LARGE = 413,
    HTTP_RSP_CODE_414_URI_TOO_LONG = 414,
    HTTP_RSP_CODE_431_REQ_HDR_FIELDS_TOO_LARGE = 431,
    HTTP_RSP_CODE_500_INTERNAL_SERVER_ERROR = 500,
    HTTP_RSP_CODE_501_NOT_IMPLEMENTED = 501,
    HTTP_RSP_CODE_503_SERVICE_UNAVAILABLE = 503,
    HTTP_RSP_CODE_505_VERSION_NOT_SUPPORTED = 505,
} http_rsp_code_t;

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

typedef struct _http_conn http_conn_t;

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
    hashtable_t table;
    len_t count;
} http_query_t;

// TODO: base class for http request/response? unnecessary?
typedef struct {
    http_headers_t headers;
    stream_t content;
    len_t content_len;
    const char *content_type;
    const char *content_encoding;
} http_msg_t;

typedef struct __http_req {
    http_msg_t base;
    impl_t impl;
    http_req_err_t error;
    http_req_method_t method;
    url_t url;
    http_req_state_t state;
    hashtable_t query;
    const char *content_type;
    code_t (*get_header)(http_conn_t *conn, char *key, str_t *pvalue);
    code_t (*set_header)(http_conn_t *conn, char *key, str_t *value);
    code_t (*get_query_value)(http_conn_t *conn, char *key, str_t *pvalue);
} http_req_t;

typedef struct __http_rsp {
    http_msg_t base;
    impl_t impl;
    http_rsp_code_t status_code;
    const char *content_charset;
    code_t (*get_header)(http_conn_t *conn, char *key, str_t *pvalue);
    code_t (*set_header)(http_conn_t *conn, char *key, str_t *value);
} http_rsp_t;

typedef struct _http_conn {
    ipv4_conn_t base;
    http_req_t req;
    http_rsp_t rsp;
    bool is_async;
    impl_t impl;
} http_conn_t;

static char *__translate_rsp_status_code(http_rsp_code_t code);

#endif



#if OS_CAPS(NET_HTTP_CLIENT)
typedef struct {
    http_conn_t base;
#if OS_CAPS(CORE_EVENTS)
    event_t on_headers_received;
    event_t on_content_received;
    event_t on_req_completed;
    event_t on_failure;
#endif
} http_client_t; 
// TODO: rename to http_local_client? use http_client as a shared base class for local/remote clients
// that contains commonalities like conn, req, rsp, etc.
// http_local_client will have events and other local-specific fields



extern code_t hal_http_client_init(http_client_t *self);
extern code_t hal_http_client_send(http_client_t *self);
extern code_t hal_http_client_update(http_client_t *self);
extern code_t hal_http_client_end_req(http_client_t *self, bool disconnect);
extern code_t hal_http_client_dispose(http_client_t *self);
#endif


#if OS_CAPS(NET_HTTP_SERVER)
typedef enum {
    HTTP_SERVER_STATE_UNINITIALIZED = -1,
    HTTP_SERVER_STATE_STOPPED = 0,
    HTTP_SERVER_STATE_STARTING = 1,
    HTTP_SERVER_STATE_RUNNING = 2,
    HTTP_SERVER_STATE_STOPPING = 3,
} http_server_state_t;



typedef struct {
    component_log_t log;
    ipv4_binding_t *binding;
    net_port_t port;
    net_scheme_t scheme;
    event_t on_connected;
    event_t on_disconnected;
    event_t on_startup;
    event_t on_shutdown;
    event_t on_error;
    event_t on_request;
    http_server_state_t state;
    hashtable_t routes;
    impl_t impl;
} http_server_t;


typedef void(*http_server_connect_handler_t)(http_server_t *server, http_conn_t *client);
typedef void(*http_server_req_handler_t)(http_server_t *server, http_conn_t *client);
typedef void(*http_server_route_handler_t)(http_server_t *server, http_conn_t *client, void *context);

typedef struct {
    http_req_method_t method;
    char *path;
    http_server_route_handler_t handler;
    void *context;
} http_server_route_t;

typedef struct {
    net_port_t port;
    net_scheme_t scheme;
    uint16_t max_connections;
    uint16_t recv_timeout;
    uint16_t send_timeout;
    http_server_connect_handler_t on_client_connect;
    http_server_connect_handler_t on_client_disconnect;
    http_server_req_handler_t on_req;
    http_server_req_handler_t on_rsp;
} http_server_config_t;

typedef struct {
    log_tagger_t status_tagger;
    void(*on_started)(http_server_t *server);
    void(*on_client_connect)(http_server_t *server, ipv4_conn_t *conn);
    void(*on_client_disconnect)(http_server_t *server, ipv4_conn_t *conn);
    void(*on_req)(http_server_t *server, http_conn_t *client);
    void(*on_rsp)(http_server_t *server, http_conn_t *client);
    void(*on_shutdown)(http_server_t *server);
} hal_http_server_config_t;

#define HTTP_SERVER_CONFIG_DEF() (http_server_config_t){ \
    .port = 80, \
    .max_connections = 5, \
    .recv_timeout = 5000, \
    .send_timeout = 5000, \
    .on_client_connect = NULL, \
    .on_client_disconnect = NULL, \
    .on_req = NULL, \
    .on_rsp = NULL, \
}

extern code_t hal_http_server_init(http_server_t *server, http_server_config_t *config, 
    hal_http_server_config_t *hal_config);
extern code_t hal_http_server_start(http_server_t *self);
extern code_t hal_http_server_reg_route(http_server_t *self, http_server_route_t *route);
extern code_t hal_http_server_unreg_route(http_server_t *self, http_server_route_t *route);
extern code_t hal_http_server_update(http_server_t *self);
extern code_t hal_http_server_stop(http_server_t *self);
extern code_t hal_http_server_dispose(http_server_t *self);


#endif

