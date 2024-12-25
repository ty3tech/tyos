#include "t3/esp32/core.h"

#if OS_CAPS(NET_WIFI_CLIENT)

#include "t3/esp32/net.h"
#include "esp_wifi.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_transport.h"
#include "esp_transport_tcp.h"
#include "esp_event.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "t3/sys/os.h"
#include "t3/core/mem.h"
#include "t3/hal/net.h"
#include "t3/net/ip.h"
#include "t3/net/http.h"
#include "t3/net/wifi_scan.h"
#include "t3/net/wifi_client.h"
#include "t3/core/bin.h"
#include "t3/str.h"



#if OS_CAPS(NET_HTTP_SERVER)

typedef struct {
    http_server_t *base;
    component_log_t log;
    httpd_handle_t httpd;
    http_server_config_t config;
    hal_http_server_config_t hal_config;
    pool_t client_pool;
    hashtable_t connections;
    http_server_failure_t failure;
} esp32_http_server_t;

typedef struct {
    // http_conn_t base;
    int sockfd;
    // httpd_req_t *req;
    ipv4_conn_t conn;
    // ipv4_addr_t remote_addr;
    // net_port_t remote_port;
} esp_http_conn_t;

static esp32_http_server_t __http_server;

#endif




//******** VARS_AND STATE *********/

#if !OS_CAPS(CORE_EVENTS)
static void(*__scan_result_callback)(wifi_ap_scanner_t *scanner, wifi_ap_array_t *results) = NULL;
static void(*__scan_finished_callback)(wifi_ap_scanner_t *scanner) = NULL;
#endif
// static wifi_scan_config_t __esp_scan_cfg = WIFI_SCAN_PARAMS_DEFAULT_CONFIG();
// static wifi_access_point_t __ap_result;
// static wifi_ap_record_t __esp_ap_result;
// static wifi_ap_scanner_t *__active_scanner;

static esp_netif_t *__esp_netif;
static void *__on_ap_scan_finished(event_t *event, void *sender, void *args, void *state);
static wifi_access_point_t __connected_ap;
static event_t __ap_scan_finished_event;


static void __hal_wifi_client_unregister_events();



//******** ENUM TRANSLATIONS *********/

static wifi_auth_caps_t __translate_wifi_authmode(wifi_auth_mode_t mode) {
    switch (mode) {
        case WIFI_AUTH_OPEN:
            return WIFI_AUTH_CAPS_OPEN;
        case WIFI_AUTH_WEP:
            return WIFI_AUTH_CAPS_WEP_PSK;
        case WIFI_AUTH_WPA_PSK:
            return WIFI_AUTH_CAPS_WPA;
        case WIFI_AUTH_WPA2_PSK:
            return WIFI_AUTH_CAPS_WPA2;
        case WIFI_AUTH_WPA_WPA2_PSK:
            return WIFI_AUTH_CAPS_WPA | WIFI_AUTH_CAPS_WPA2;
        case WIFI_AUTH_ENTERPRISE:
            return WIFI_AUTH_CAPS_ENTERPRISE;
        case WIFI_AUTH_WPA3_PSK:
        case WIFI_AUTH_WPA3_ENT_192:
        case WIFI_AUTH_WPA3_EXT_PSK:
        case WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE:
            return WIFI_AUTH_CAPS_WPA3;
        case WIFI_AUTH_WPA2_WPA3_PSK:
            return WIFI_AUTH_CAPS_WPA2 | WIFI_AUTH_CAPS_WPA3;
        case WIFI_AUTH_WAPI_PSK:
            return WIFI_AUTH_CAPS_WAPI;
        case WIFI_AUTH_OWE:
            return WIFI_AUTH_CAPS_OWE;
        case WIFI_AUTH_DPP:
            return WIFI_AUTH_CAPS_DPP;
        default:
            error(CODE_INVALID_ARGS, "invalid auth mode: %i", mode);
            return WIFI_AUTH_CAPS_OPEN;
    }
}

static wifi_auth_mode_t __translate_wifi_auth_caps(wifi_auth_caps_t caps) {
    switch (caps) {
        case WIFI_AUTH_CAPS_OPEN:
            return WIFI_AUTH_OPEN;
        case WIFI_AUTH_CAPS_WEP_PSK:
            return WIFI_AUTH_WEP;
        case WIFI_AUTH_CAPS_WPA:
            return WIFI_AUTH_WPA_PSK;
        case WIFI_AUTH_CAPS_WPA2:
            return WIFI_AUTH_WPA_WPA2_PSK;
        case WIFI_AUTH_CAPS_ENTERPRISE:
            return WIFI_AUTH_ENTERPRISE;
        case WIFI_AUTH_CAPS_WPA3:
            return WIFI_AUTH_WPA2_WPA3_PSK;
        case WIFI_AUTH_CAPS_WAPI:
            return WIFI_AUTH_WAPI_PSK;
        case WIFI_AUTH_CAPS_OWE:
            return WIFI_AUTH_OWE;
        case WIFI_AUTH_CAPS_DPP:
            return WIFI_AUTH_DPP;
        default:
            error(CODE_INVALID_ARGS, "invalid auth caps: %i", caps);
            return WIFI_AUTH_OPEN;
    }
}

static esp_http_client_method_t __translate_to_http_client_method(http_req_method_t method) {
    switch (method) {
        case HTTP_REQ_METHOD_GET:
            return HTTP_METHOD_GET;
        case HTTP_REQ_METHOD_POST:
            return HTTP_METHOD_POST;
        case HTTP_REQ_METHOD_PUT:
            return HTTP_METHOD_PUT;
        case HTTP_REQ_METHOD_DELETE:
            return HTTP_METHOD_DELETE;
        case HTTP_REQ_METHOD_HEAD:
            return HTTP_METHOD_HEAD;
        case HTTP_REQ_METHOD_OPTIONS:
            return HTTP_METHOD_OPTIONS;
        case HTTP_REQ_METHOD_PATCH:
            return HTTP_METHOD_PATCH;
        // case HTTP_REQ_METHOD_CONNECT:
        //     return HTTP_METHOD_CONNECT;
        // case HTTP_REQ_METHOD_TRACE:
        //     return HTTP_METHOD_TRACE;
        case HTTP_REQ_METHOD_NOTIFY:
            return HTTP_METHOD_NOTIFY;
        case HTTP_REQ_METHOD_SUBSCRIBE:
            return HTTP_METHOD_SUBSCRIBE;
        case HTTP_REQ_METHOD_UNSUBSCRIBE:
            return HTTP_METHOD_UNSUBSCRIBE;
        case HTTP_REQ_METHOD_COPY:
            return HTTP_METHOD_COPY;
        case HTTP_REQ_METHOD_MOVE:
            return HTTP_METHOD_MOVE;
        case HTTP_REQ_METHOD_LOCK:
            return HTTP_METHOD_LOCK;
        case HTTP_REQ_METHOD_UNLOCK:
            return HTTP_METHOD_UNLOCK;
        case HTTP_REQ_METHOD_PROPFIND:
            return HTTP_METHOD_PROPFIND;
        case HTTP_REQ_METHOD_PROPPATCH:
            return HTTP_METHOD_PROPPATCH;
        case HTTP_REQ_METHOD_MKCOL:
            return HTTP_METHOD_MKCOL;
        case HTTP_REQ_METHOD_REPORT:
            return HTTP_METHOD_REPORT;
        default:
            return HTTP_METHOD_GET; // Default case
    }
}

// see HTTP_METHOD_MAP(XX) @ src/ports/esp32/sdk/components/http_parser/http_parser.h::94
static httpd_method_t __translate_to_httpd_method(http_req_method_t method) {
    switch (method) {
        case HTTP_REQ_METHOD_DELETE:
            return HTTP_DELETE;
        case HTTP_REQ_METHOD_GET:
            return HTTP_GET;
        case HTTP_REQ_METHOD_HEAD:
            return HTTP_HEAD;
        case HTTP_REQ_METHOD_POST:
            return HTTP_POST;
        case HTTP_REQ_METHOD_PUT:
            return HTTP_PUT;
        case HTTP_REQ_METHOD_CONNECT:
            return HTTP_CONNECT;
        case HTTP_REQ_METHOD_OPTIONS:  
            return (httpd_method_t)6;
        case HTTP_REQ_METHOD_TRACE:
            return (httpd_method_t)7;
        case HTTP_REQ_METHOD_COPY:
            return (httpd_method_t)8;
        case HTTP_REQ_METHOD_LOCK:
            return (httpd_method_t)9;
        case HTTP_REQ_METHOD_MKCOL: 
            return (httpd_method_t)10;
        case HTTP_REQ_METHOD_MOVE:
            return (httpd_method_t)11;
        case HTTP_REQ_METHOD_PROPFIND:
            return (httpd_method_t)12;
        case HTTP_REQ_METHOD_PROPPATCH:
            return (httpd_method_t)13;
        // case HTTP_REQ_METHOD_SEARCH:
        //     return (httpd_method_t)14;
        case HTTP_REQ_METHOD_UNLOCK:
            return (httpd_method_t)15;
        // case HTTP_REQ_METHOD_BIND:
        //     return (httpd_method_t)16;
        // case HTTP_REQ_METHOD_REBIND:
        //     return (httpd_method_t)17;
        // case HTTP_REQ_METHOD_UNBIND:
        //     return (httpd_method_t)18;
        // case HTTP_REQ_METHOD_ACL:
        //     return (httpd_method_t)19;
        case HTTP_REQ_METHOD_REPORT:
            return (httpd_method_t)20;
        // case HTTP_REQ_METHOD_MKACTIVITY:
        //     return (httpd_method_t)21;
        // case HTTP_REQ_METHOD_CHECKOUT:
        //     return (httpd_method_t)22;
        // case HTTP_REQ_METHOD_MERGE:
        //     return (httpd_method_t)23;
        // case HTTP_REQ_METHOD_MSEARCH:
        //     return (httpd_method_t)24;
        case HTTP_REQ_METHOD_NOTIFY:
            return (httpd_method_t)25;
        case HTTP_REQ_METHOD_SUBSCRIBE:
            return (httpd_method_t)26;
        case HTTP_REQ_METHOD_UNSUBSCRIBE:
            return (httpd_method_t)27;
        case HTTP_REQ_METHOD_PATCH:
            return (httpd_method_t)28;
        // case HTTP_REQ_METHOD_PURGE:
        //     return (httpd_method_t)29;
        // case HTTP_REQ_METHOD_MKCALENDAR:
        //     return (httpd_method_t)30;
        // case HTTP_REQ_METHOD_LINK:
        //     return (httpd_method_t)31;
        // case HTTP_REQ_METHOD_UNLINK:
        //     return (httpd_method_t)32;
        default:
            return (httpd_method_t)1; // Default case
    }
}

static http_req_method_t __translate_esp_http_req_method(int method) {
    switch (method) {
        case HTTP_METHOD_GET:
            return HTTP_REQ_METHOD_GET;
        case HTTP_METHOD_POST:
            return HTTP_REQ_METHOD_POST;
        case HTTP_METHOD_PUT:
            return HTTP_REQ_METHOD_PUT;
        case HTTP_METHOD_DELETE:
            return HTTP_REQ_METHOD_DELETE;
        case HTTP_METHOD_HEAD:
            return HTTP_REQ_METHOD_HEAD;
        case HTTP_METHOD_OPTIONS:
            return HTTP_REQ_METHOD_OPTIONS;
        case HTTP_METHOD_PATCH:
            return HTTP_REQ_METHOD_PATCH;
        // case HTTP_METHOD_CONNECT:
        //     return HTTP_REQ_METHOD_CONNECT;
        // case HTTP_METHOD_TRACE:
        //     return HTTP_REQ_METHOD_TRACE;
        case HTTP_METHOD_NOTIFY:
            return HTTP_REQ_METHOD_NOTIFY;
        case HTTP_METHOD_SUBSCRIBE:
            return HTTP_REQ_METHOD_SUBSCRIBE;
        case HTTP_METHOD_UNSUBSCRIBE:
            return HTTP_REQ_METHOD_UNSUBSCRIBE;
        case HTTP_METHOD_COPY:
            return HTTP_REQ_METHOD_COPY;
        case HTTP_METHOD_MOVE:
            return HTTP_REQ_METHOD_MOVE;
        case HTTP_METHOD_LOCK:
            return HTTP_REQ_METHOD_LOCK;
        case HTTP_METHOD_UNLOCK:
            return HTTP_REQ_METHOD_UNLOCK;
        case HTTP_METHOD_PROPFIND:
            return HTTP_REQ_METHOD_PROPFIND;
        case HTTP_METHOD_PROPPATCH:
            return HTTP_REQ_METHOD_PROPPATCH;
        case HTTP_METHOD_MKCOL:
            return HTTP_REQ_METHOD_MKCOL;
        case HTTP_METHOD_REPORT:
            return HTTP_REQ_METHOD_REPORT;
        default:
            return HTTP_REQ_METHOD_GET; // Default case
    }
}

static wifi_client_failure_reason_t __translate_wifi_failure_reason(wifi_err_reason_t reason) {
    switch (reason) {
        case WIFI_REASON_UNSPECIFIED:
            return WIFI_FAILURE_DISCONNECTED;
        case WIFI_REASON_AUTH_EXPIRE:
            return WIFI_FAILURE_AUTH_EXPIRED;
        case WIFI_REASON_TIMEOUT:
        case WIFI_REASON_BEACON_TIMEOUT:
        case WIFI_REASON_SA_QUERY_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_GROUP_KEY_UPDATE_TIMEOUT:
            return WIFI_FAILURE_TIMEOUT;
        default:
            return WIFI_FAILURE_UNKNOWN;
    }
}

static http_rsp_code_t __translate_httpd_err_code_to_http_rsp_code(httpd_err_code_t code) {
    switch (code) {
        case HTTPD_400_BAD_REQUEST:
            return HTTP_RSP_CODE_400_BAD_REQUEST;
        case HTTPD_401_UNAUTHORIZED:
            return HTTP_RSP_CODE_401_UNAUTHORIZED;
        case HTTPD_403_FORBIDDEN:
            return HTTP_RSP_CODE_403_FORBIDDEN;
        case HTTPD_404_NOT_FOUND:
            return HTTP_RSP_CODE_404_NOT_FOUND;
        case HTTPD_405_METHOD_NOT_ALLOWED:
            return HTTP_RSP_CODE_405_METHOD_NOT_ALLOWED;
        case HTTPD_408_REQ_TIMEOUT:
            return HTTP_RSP_CODE_408_REQUEST_TIMEOUT;
        case HTTPD_413_CONTENT_TOO_LARGE:
            return HTTP_RSP_CODE_413_CONTENT_TOO_LARGE;
        case HTTPD_414_URI_TOO_LONG:
            return HTTP_RSP_CODE_414_URI_TOO_LONG;
        case HTTPD_431_REQ_HDR_FIELDS_TOO_LARGE:
            return HTTP_RSP_CODE_431_REQ_HDR_FIELDS_TOO_LARGE;
        case HTTPD_500_INTERNAL_SERVER_ERROR:
            return HTTP_RSP_CODE_500_INTERNAL_SERVER_ERROR;
        case HTTPD_501_METHOD_NOT_IMPLEMENTED:
            return HTTP_RSP_CODE_501_NOT_IMPLEMENTED;
        // case HTTPD_503_SERVICE_UNAVAILABLE:
        //     return HTTP_RSP_CODE_503_SERVICE_UNAVAILABLE;
        case HTTPD_505_VERSION_NOT_SUPPORTED:
            return HTTP_RSP_CODE_505_VERSION_NOT_SUPPORTED;
        default:
            return HTTP_RSP_CODE_500_INTERNAL_SERVER_ERROR;
    }
}


//******** INIT_NETWORKING *********/
static void __networking_event_handler(void* event_handler_arg, esp_event_base_t event_base, 
    int32_t event_id, void* event_data) {
    debug("ESP32_EVENT networking event received: %i", event_id);

    // WIFI events
    if (event_id == WIFI_EVENT_STA_START) {
        debug("ESP32 WIFI_EVENT_STA_START");
    } else if (event_id == WIFI_EVENT_WIFI_READY) {
        debug("ESP32 WIFI_EVENT_WIFI_READY");
    } else if (event_id == WIFI_EVENT_STA_AUTHMODE_CHANGE) {
        debug("ESP32 WIFI_EVENT_STA_AUTHMODE_CHANGE");
        // wifi_event_sta_authmode_change_t *arg = (wifi_event_sta_authmode_change_t*)event_data;
        // debug("wifi authmode changed from %i to %i", arg->old_mode, arg->new_mode);
    } else if (event_id == WIFI_EVENT_HOME_CHANNEL_CHANGE) {
        debug("ESP32 WIFI_EVENT_HOME_CHANNEL_CHANGE");
        // wifi_event_home_channel_change_t *arg = (wifi_event_home_channel_change_t*)event_data;
        // debug("wifi home channel changed from %i/%i to %i/%i", arg->old_chan, arg->old_snd, arg->new_chan, arg->new_snd);
    } else if (event_id == WIFI_EVENT_AP_START) {
        debug("ESP32 WIFI_EVENT_AP_START");
    } else if (event_id == WIFI_EVENT_AP_STOP) {
        debug("ESP32 WIFI_EVENT_AP_STOP");
    } else if (event_id == WIFI_EVENT_AP_START) {
        debug("ESP32 WIFI_EVENT_AP_START");
    } else if (event_id == WIFI_EVENT_AP_START) {
        debug("ESP32 WIFI_EVENT_AP_START");
    } else if (event_id == WIFI_EVENT_STA_BEACON_TIMEOUT) {
        debug("ESP32 WIFI_EVENT_STA_BEACON_TIMEOUT");
    }
}

code_t t3_esp32_init_networking() {
    event_init(&__ap_scan_finished_event);
    event_subscribe(&__ap_scan_finished_event, __on_ap_scan_finished, NULL);

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, __networking_event_handler, NULL);

    esp_netif_init();
    __esp_netif = esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = false;
    cfg.sta_disconnected_pm = false;

    esp_err_t err = esp_wifi_init(&cfg);
    if (err != ESP_OK) {
        error(hal_sys_translate_native_code(err), "failed to initialize wifi: %i", err);
        ESP_ERROR_CHECK_WITHOUT_ABORT(err);
    }

    err = esp_wifi_start();

    if (err != ESP_OK) {
        error(hal_sys_translate_native_code(err), "failed to start wifi: %i", err);
        ESP_ERROR_CHECK_WITHOUT_ABORT(err);
    }

    esp_wifi_set_mode(WIFI_MODE_STA);

    debug("esp32 networking initialized");

    return CODE_SUCCESS;
}

code_t t3_esp32_dispose_networking() {
    esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, __networking_event_handler);

    esp_wifi_scan_stop();

    __hal_wifi_client_unregister_events();
    esp_wifi_disconnect();

    http_server_dispose(__http_server.base);

    hal_if_try(esp_wifi_stop()) {
        hal_try(esp_wifi_deinit());
    }

    if (__esp_netif != NULL) {
        esp_netif_destroy(__esp_netif);
        __esp_netif = NULL;
    }
    
    return CODE_SUCCESS;
}



//******** WIFI_AP_SCANNER *********/

static void __ap_scanner_event_handler(void* event_handler_arg, esp_event_base_t event_base, 
    int32_t event_id, void* event_data) {
    debug("ESP32_EVENT wifi_ap event received: %i", event_id);

    wifi_event_t event = (wifi_event_t)event_id;
    wifi_ap_scanner_t *scanner = (wifi_ap_scanner_t*)event_handler_arg;

    if (event == WIFI_EVENT_SCAN_DONE) {
        debug("ESP32 WIFI_EVENT_SCAN_DONE");
        
        if (scanner != NULL) {
            os_enqueue_event(&__ap_scan_finished_event, scanner, NULL, NULL, NULL);
        }
    }
}

static void __translate_wifi_ap_record(wifi_access_point_t *ap, wifi_ap_record_t *record) {
    ap->channel = record->primary;
    ap->rssi = record->rssi;
    ap->ssid = str((char_t*)record->ssid, true);
    ap->auth_caps = __translate_wifi_authmode(record->authmode);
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

static void __translate_wifi_scan_config(wifi_ap_scan_config_t *config, wifi_scan_config_t *esp_cfg) {
    esp_cfg->show_hidden = config->show_hidden;
    esp_cfg->scan_type = __translate_scan_type(config->scan_type);
    esp_cfg->ssid = (uint8_t *)config->ssid.text;
    esp_cfg->channel = config->channel;
}


code_t hal_wifi_ap_scanner_init(wifi_ap_scanner_t *scanner) {
    // wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    // try_raise(esp_wifi_init(&cfg));

    scanner->impl = NULL;
    scanner->state = WIFI_AP_SCAN_STATE_IDLE;

    wifi_ap_init(&__connected_ap);

    return CODE_SUCCESS;
}

#if OS_CAPS(CORE_EVENTS)
code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner) {
#else
code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_results)(wifi_ap_scanner_t *scaner, wifi_access_point_t result), 
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner)) {
        __scan_result_callback = on_scan_results;
        __scan_finished_callback = on_scan_finished;
#endif

    esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_SCAN_DONE, __ap_scanner_event_handler, scanner);

    wifi_scan_config_t cfg = WIFI_SCAN_PARAMS_DEFAULT_CONFIG();
    __translate_wifi_scan_config(&scanner->config, &cfg);

    hal_try(esp_wifi_clear_ap_list());

    esp_err_t err = esp_wifi_scan_start(&cfg, scanner->config.update_mode == WIFI_UPDATE_MODE_BLOCK);

    if (err != ESP_OK) {
        return error(hal_sys_translate_native_code(err), "failed to start wifi scan: %i", err);
    }

    return CODE_SUCCESS;
}

code_t hal_wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    if (scanner->state != WIFI_AP_SCAN_STATE_SCANNING) {
        warn("hal_wifi_ap_scanner_stop called while not scanning");
    }

    scanner->state = WIFI_AP_SCAN_STATE_STOP_REQUESTED;

    hal_try(esp_wifi_scan_stop());
    hal_try(esp_event_handler_unregister(WIFI_EVENT, WIFI_EVENT_SCAN_DONE, __ap_scanner_event_handler));

    return _os_code;
}

code_t hal_wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    return CODE_SUCCESS;
}

void *__on_dispose_ap_results(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_array_t *ap_results = (wifi_ap_array_t*)args;
    wifi_ap_array_dispose(ap_results);
    mem->free(ap_results);
    return NULL;
}

static void *__on_ap_scan_finished(event_t *event, void *sender, void *args, void *state) {
    wifi_ap_scanner_t *scanner = (wifi_ap_scanner_t*)sender;
    hal_try(esp_event_handler_unregister(WIFI_EVENT, WIFI_EVENT_SCAN_DONE, __ap_scanner_event_handler));
    
    if (scanner->state == WIFI_AP_SCAN_STATE_SCANNING) {    
        uint16_t count;// = scanner != NULL ? 1 : 1000;
        hal_if_not_try(esp_wifi_scan_get_ap_num(&count)) {
            return NULL;
        }

        if (count > 0) {
            wifi_ap_record_t esp_ap_records[count];
            hal_if_not_try(esp_wifi_scan_get_ap_records(&count, esp_ap_records)) {
                return NULL;
            }
            array_create_args_t args = ARRAY_CREATE_ARGS_DEF();
            debug_name_set(&args, "wifi_ap_results");
            args.capacity = count;
            args.item_type.datatype = DATATYPE_OBJECT;
            args.item_type.size_hint = sizeof(wifi_access_point_t);
            args.item_init.prealloc = true;
            wifi_ap_array_t *ap_results = wifi_ap_array_create(&args);
            // wifi_access_point_t *ap_results = mem->calloc(count, sizeof(wifi_access_point_t));

            for (int i = 0; i < count; i++) {
                if (scanner->state != WIFI_AP_SCAN_STATE_SCANNING) {
                    break;
                }
                __translate_wifi_ap_record(wifi_ap_array_get(ap_results, i), &esp_ap_records[i]);
            }

#if OS_CAPS(CORE_EVENTS)
            // scanner->on_scan_results.chain_handler = __on_dispose_ap_results;
            os_enqueue_event(&scanner->on_scan_results, scanner, ap_results, NULL, __on_dispose_ap_results);
#else
            if (__scan_result_callback != NULL) {
                __scan_result_callback(scanner, ap_results);
            }
#endif
        }

        scanner->state = WIFI_AP_SCAN_STATE_IDLE;

#if OS_CAPS(CORE_EVENTS)
        os_enqueue_event(&scanner->on_scan_finished, scanner, NULL, NULL, NULL);
#else
        if (__scan_finished_callback != NULL) {
            __scan_finished_callback(NULL);
        }
#endif
    }

    hal_try(esp_wifi_clear_ap_list());

    return NULL;
}




//******** WIFI_CLIENT *********/
static void *__after_wifi_client_disconnect(event_t *event, void *sender, void *args, void *state) {
    wifi_client_t *client = (wifi_client_t*)sender;
    if (client->aid != WIFI_AUTH_ID_NONE) {
        hal_try(esp_wifi_deauth_sta(client->aid));
    }
    client->ap = NULL;
    client->aid = WIFI_AUTH_ID_NONE;
    client->ip_binding = (ipv4_binding_t){0};

    wifi_ap_dispose(&__connected_ap);

    wifi_client_failure_t *failure = args;
    mem->free(failure);
    return NULL;
}

static void __wifi_client_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    debug("ESP32_EVENT wifi_client event received: %i", event_id);

    wifi_client_t *client = (wifi_client_t*)event_handler_arg;

    if (event_id == WIFI_EVENT_STA_CONNECTED) {
        debug("ESP32 WIFI_EVENT_STA_CONNECTED");
        wifi_event_sta_connected_t *arg = (wifi_event_sta_connected_t*)event_data;
        debug("wifi connected to ssid=%s, bssid=%i:%i:%i:%i:%i:%i, channel=%i, authmode=%i, aid=%i", 
            arg->ssid, 
            arg->bssid[0], arg->bssid[1], arg->bssid[2], arg->bssid[3], arg->bssid[4], arg->bssid[5], 
            arg->channel, arg->authmode, arg->aid);
        
        __connected_ap.ssid = strl((char_t*)arg->ssid, arg->ssid_len, true);
        __connected_ap.channel = arg->channel;
        __connected_ap.auth_caps = __translate_wifi_authmode(arg->authmode);
        memcpy(__connected_ap.bssid, arg->bssid, sizeof(arg->bssid));
        
        client->ap = &__connected_ap;
        client->aid = arg->aid;
        client->state = WIFI_CLIENT_STATE_CONNECTED;
    } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
        debug("ESP32 WIFI_EVENT_STA_DISCONNECTED");
        wifi_event_sta_disconnected_t *arg = (wifi_event_sta_disconnected_t*)event_data;
        wifi_err_reason_t reason = (wifi_err_reason_t)arg->reason;
        debug("wifi disconnected from ssid=%s, bssid=%i:%i:%i:%i:%i:%i, reason=%i, rssi=%i", 
            arg->ssid, 
            arg->bssid[0], arg->bssid[1], arg->bssid[2], arg->bssid[3], arg->bssid[4], arg->bssid[5], 
            arg->reason, arg->rssi);

        
        client->state = WIFI_CLIENT_STATE_DISCONNECTED;
        client->aid = WIFI_AUTH_ID_NONE;
        
        wifi_client_failure_t *failure = mem->alloc(sizeof(wifi_client_failure_t));
        failure->event = WIFI_EVENT_DISCONNECTED;
        failure->reason = __translate_wifi_failure_reason(reason);
        failure->args = client->ap;
        
        if (client->state != WIFI_CLIENT_STATE_DISCONNECTED) {
            client->state = WIFI_CLIENT_STATE_DISCONNECTED;
            os_enqueue_event(&client->on_disconnected, client, failure, NULL, __after_wifi_client_disconnect);
        } else {
            os_enqueue_event(&client->on_failure, client, failure, NULL, __after_wifi_client_disconnect);
        }
    }
}

static void __wifi_client_ip_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    debug("ESP32_EVENT wifi_client_ip event received: %i", event_id);
    wifi_client_t *client = (wifi_client_t*)event_handler_arg;

    if (event_id == IP_EVENT_STA_GOT_IP) {
        // this event is triggered an wifi client receives an IP from an AP
        debug("ESP32 IP_EVENT_STA_GOT_IP");
        ip_event_got_ip_t *arg = (ip_event_got_ip_t*)event_data;
        client->ip_binding.ip = arg->ip_info.ip.addr;
        client->ip_binding.gw = arg->ip_info.gw.addr;
        client->ip_binding.netmask = arg->ip_info.netmask.addr;
        
        ipv4_addr_str_t ip_str;
        ipv4_addr_str_t gw_str;
        ipv4_addr_str_t netmask_str;
        ip_addr_print_to(&client->ip_binding.ip, ip_str);
        ip_addr_print_to(&client->ip_binding.gw, gw_str);
        ip_addr_print_to(&client->ip_binding.netmask, netmask_str);

        debug("station got ip: %s, gw: %s, netmask: %s", ip_str, gw_str, netmask_str);
        os_enqueue_event(&client->on_connected, client, NULL, NULL, NULL);
    } else if (event_id == IP_EVENT_STA_LOST_IP) {
        // this event is triggered an wifi client loses it's IP from an AP
        debug("ESP32 IP_EVENT_STA_LOST_IP");
        client->ip_binding.ip = 0;
        // TODO: assume we should also clear the gw and netmask here?
        client->ip_binding.gw = 0;
        client->ip_binding.netmask = 0;
    } else if (event_id == IP_EVENT_AP_STAIPASSIGNED) {
        // this event is triggered an AP assigns an IP to a remote client
        debug("ESP32 IP_EVENT_AP_STAIPASSIGNED");
        ip_event_ap_staipassigned_t *arg = (ip_event_ap_staipassigned_t*)event_data;
        debug("ap assigned ip to sta client: %s, mac: %x:%x:%x:%x:%x:%x", ip_addr_print(&arg->ip.addr), 
            arg->mac[0], arg->mac[1], arg->mac[2], arg->mac[3], arg->mac[4], arg->mac[5]);
        client->ip_binding.ip = arg->ip.addr;
        memccpy(client->ip_binding.mac, arg->mac, 6, 6);
    } else if (event_id == IP_EVENT_GOT_IP6) {
        debug("ESP32 IP_EVENT_GOT_IP6");
    } else if (event_id == IP_EVENT_ETH_GOT_IP) {
        debug("ESP32 IP_EVENT_ETH_GOT_IP");
    } else if (event_id == IP_EVENT_ETH_LOST_IP) {
        debug("ESP32 IP_EVENT_ETH_LOST_IP");
    } else if (event_id == IP_EVENT_PPP_GOT_IP) {
        debug("ESP32 IP_EVENT_PPP_GOT_IP");
    } else if (event_id == IP_EVENT_PPP_LOST_IP) {
        debug("ESP32 IP_EVENT_PPP_LOST_IP");
    } else if (event_id == IP_EVENT_TX_RX) {
        debug("ESP32 IP_EVENT_TX_RX");
        // ip_event_tx_rx_t *arg = (ip_event_tx_rx_t*)event_data;
    }
}

static code_t __wifi_error_handler(ex_t *ex) {
    // src/ports/esp32/sdk/components/esp_wifi/include/esp_wifi.h 65:1
    error(ex->os_code, "wifi error: 0x%x (%s)", ex->native_code, hal_sys_translate_native_code(ex->native_code));
    
    if (ex->os_code == ESP_ERR_WIFI_NOT_INIT) {
        // TODO: try to re-init wifi?
    } else if (ex->os_code == ESP_ERR_WIFI_NOT_STARTED) {
        // TODO: try to re-start wifi?
    } 
    
    return ex->os_code;
}

static void __hal_wifi_client_unregister_events() {
    esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, __wifi_client_event_handler);
    esp_event_handler_unregister(IP_EVENT, ESP_EVENT_ANY_ID, __wifi_client_ip_event_handler);
}

code_t hal_wifi_client_init(wifi_client_t *client) {
    client->impl = NULL;

    // hal_try(esp_wifi_deauth_sta(0));

    // hal_if_not_try(esp_wifi_set_country_code("ES", true)) {
    //     error(_os_code, "failed to set wifi country code");
    // }
    
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, __wifi_client_event_handler, client);
    esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, __wifi_client_ip_event_handler, client);
    debug("wifi client events initialized");
    esp_wifi_clear_ap_list();
    return CODE_SUCCESS;
}

code_t hal_wifi_client_update(wifi_client_t *client) {
    if (client->state == WIFI_CLIENT_STATE_DISCONNECTED) {
        return error(CODE_INVALID_STATE, "hal_wifi_client_update: wifi client not connected");
    } else if (client->state == WIFI_CLIENT_STATE_CONNECTED || 
        client->state == WIFI_CLIENT_STATE_CONNECTED) {
        esp_wifi_sta_get_rssi(&client->ap->rssi);
    }
    return CODE_SUCCESS;
}

static code_t __wifi_client_connect(wifi_client_t *client, wifi_config_t *wifi_config) {
    wifi_config->sta.bssid_set = false;
    
    hal_try_catch(esp_wifi_set_config(WIFI_IF_STA, wifi_config), __wifi_error_handler);
    hal_try_catch(esp_wifi_connect(), __wifi_error_handler);

    return _os_code;
}

code_t hal_wifi_client_join_ap(wifi_client_t *client, wifi_access_point_t *ap, str_t *pwd) {
    wifi_config_t wifi_config = {
        .sta.threshold.authmode = __translate_wifi_auth_caps(ap->auth_caps)
    };
    strlcpy((char *)wifi_config.sta.ssid, ap->ssid.text, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, pwd->text, sizeof(wifi_config.sta.password));

    hal_try_catch(__wifi_client_connect(client, &wifi_config), __wifi_error_handler);

    if (_os_code < CODE_SUCCESS) {
        return _os_code;
    } else {
        // tell the caller that the connection is in progress, otherwise it may assume we are already connected
        return CODE_IN_PROGRESS;
    }
}

code_t hal_wifi_client_join(wifi_client_t *client, str_t *ssid, str_t *pwd, wifi_auth_caps_t auth_caps) {
    wifi_config_t wifi_config = {0};
    strlcpy((char *)wifi_config.sta.ssid, ssid->text, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, pwd->text, sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = __translate_wifi_auth_caps(auth_caps);

    hal_try_catch(__wifi_client_connect(client, &wifi_config), __wifi_error_handler);

    if (_os_code < CODE_SUCCESS) {
        return _os_code;
    } else {
        // tell the caller that the connection is in progress, otherwise it may assume we are already connected
        return CODE_IN_PROGRESS;
    }
}

code_t hal_wifi_client_leave(wifi_client_t *client) {
    hal_try(esp_wifi_disconnect());
    return _os_code;
}

code_t hal_wifi_client_dispose(wifi_client_t *client) {
    __hal_wifi_client_unregister_events();
    return CODE_SUCCESS;
}




//******** HTTP_CLIENT *********/
#if OS_CAPS(NET_HTTP_CLIENT)

#define HTTP_DATA_CHUNK_SIZE 64

static esp_err_t __esp_http_client_callback(esp_http_client_event_t *event) {
    // HTTP_EVENT_ERROR = 0,       /*!< This event occurs when there are any errors during execution */
    // HTTP_EVENT_ON_CONNECTED,    /*!< Once the HTTP has been connected to the server, no data exchange has been performed */
    // HTTP_EVENT_HEADERS_SENT,     /*!< After sending all the headers to the server */
    // HTTP_EVENT_HEADER_SENT = HTTP_EVENT_HEADERS_SENT, /*!< This header has been kept for backward compatibility
    //                                                        and will be deprecated in future versions esp-idf */
    // HTTP_EVENT_ON_HEADER,       /*!< Occurs when receiving each header sent from the server */
    // HTTP_EVENT_ON_DATA,         /*!< Occurs when receiving data from the server, possibly multiple portions of the packet */
    // HTTP_EVENT_ON_FINISH,       /*!< Occurs when finish a HTTP session */
    // HTTP_EVENT_DISCONNECTED,    /*!< The connection has been disconnected */
    // HTTP_EVENT_REDIRECT,        /*!< Intercepting HTTP redirects to handle them manually */

    http_client_t *client = event->user_data;

    if (event->event_id == HTTP_EVENT_ERROR) {
        int http_err = esp_http_client_get_errno(client->base.impl);
        error(CODE_HTTP_ERROR, "HTTP_EVENT: http client error: %i", http_err);
    } else if (event->event_id == HTTP_EVENT_ON_CONNECTED) {
        debug("HTTP_EVENT: http client connected");
        // TODO: get remote connection info
        // client->base.is_connected = true;
        client->base.req.state = HTTP_REQ_STATE_CONNECTED;
    } else if (event->event_id == HTTP_EVENT_HEADERS_SENT) {
        debug("HTTP_EVENT: http client headers sent");

        client->base.req.state = HTTP_REQ_STATE_SENT;
    } else if (event->event_id == HTTP_EVENT_ON_HEADER) {
        // http_header_t header = {
        //     .name = str(event->header_key, true),
        //     .value = str(event->header_value, true)
        // };
        client->base.req.state = HTTP_REQ_STATE_HEADERS_RECEIVED;

        http_headers_set(&client->base.rsp.base.headers, event->header_key, event->header_value);
        // debug("http client header received");
        debug("HTTP_EVENT: header received: %s: %s", event->header_key, event->header_value);
        // os_enqueue_event(&client->on_headers_received, client, &client->rsp.headers, NULL, NULL);
        // event_emit(&client->on_headers_received, client, &client->rsp.headers);
    } else if (event->event_id == HTTP_EVENT_ON_DATA) {
        debug("HTTP_EVENT: data received, content_len=%i", event->data_len);
        // bytes_t data;
        // bytes_init(&data, event->data, event->data_len, false);
        // event_emit(&client->on_content_received, client, &data);


        if (esp_http_client_is_chunked_response(client->base.impl)) {
            client->base.req.state = HTTP_REQ_STATE_CONTENT_RECEIVING;

            // TODO: lookup how chunked responses are handled in esp-idf
            error(CODE_UNIMPLEMENTED, "chunked response handling not implemented");

            // int chunk_len;
            // esp_http_client_get_chunk_length(client->impl, &chunk_len);
            // if (chunk_len == 0) {
            //     esp_http_client_read_response(client->impl, (char *)event->data, HTTP_DATA_CHUNK_SIZE);
            // }
        } else {
            client->base.req.state = HTTP_REQ_STATE_CONTENT_RECEIVED;

            if_not_try(http_init_content(&client->base.rsp.base, event->data_len, true)) {
                error(CODE_ALLOC_FAIL, "failed to initialize http response content buffer");
                http_client_failure_t *failure = mem->alloc(sizeof(http_client_failure_t));
                failure->event = HTTP_CLIENT_EVENT_CONTENT_RECEIVED;
                failure->reason = HTTP_CLIENT_FAILURE_RESPONSE_ALLOC;
                failure->error_code = CODE_ALLOC_FAIL;
                os_enqueue_event(&client->on_failure, client, failure, NULL, queued_event_dispose_args);
                return ESP_ERR_NO_MEM;
            }

            if_try(http_receive_content(&client->base.rsp.base, event->data, event->data_len)) {
                try(client->base.rsp.base.content.write_byte(&client->base.rsp.base.content, "\0"));
            }
        }
        
        os_enqueue_event(&client->on_content_received, client, &client, NULL, NULL);

        // if (!esp_http_client_is_chunked_response(client->impl)) {
        //     // If user_data buffer is configured, copy the response into the buffer
        //     int copy_len = 0;
        //     if (evt->user_data) {
        //         // The last byte in evt->user_data is kept for the NULL character in case of out-of-bound access.
        //         copy_len = MIN(evt->data_len, (MAX_HTTP_OUTPUT_BUFFER - output_len));
        //         if (copy_len) {
        //             memcpy(evt->user_data + output_len, evt->data, copy_len);
        //         }
        //     } else {
        //         int content_len = esp_http_client_get_content_length(evt->client);
        //         if (output_buffer == NULL) {
        //             // We initialize output_buffer with 0 because it is used by strlen() and similar functions therefore should be null terminated.
        //             output_buffer = (char *) calloc(content_len + 1, sizeof(char));
        //             output_len = 0;
        //             if (output_buffer == NULL) {
        //                 ESP_LOGE(TAG, "Failed to allocate memory for output buffer");
        //                 return ESP_FAIL;
        //             }
        //         }
        //         copy_len = MIN(evt->data_len, (content_len - output_len));
        //         if (copy_len) {
        //             memcpy(output_buffer + output_len, evt->data, copy_len);
        //         }
        //     }
        //     output_len += copy_len;
        // }
    } else if (event->event_id == HTTP_EVENT_ON_FINISH) {
        debug("HTTP_EVENT: http request finished");

        // double check client->is_async so we don't double trigger a completed event if
        // it has already been called
        if (client->base.is_async && client->base.req.state != HTTP_REQ_STATE_COMPLETED) {
            client->base.req.state = HTTP_REQ_STATE_COMPLETED;

            // event_emit(&client->on_req_completed, client, NULL);
            if (client->base.rsp.base.content.can_seek(&client->base.rsp.base.content, STREAM_CHANNEL_ANY)) {
                client->base.rsp.base.content.set_pos(&client->base.rsp.base.content, STREAM_CHANNEL_ANY, 0);
                // event_emit(&client->on_content_received, client, &client->rsp.base.content);
                // os_enqueue_event(&client->on_req_completed, client, &client->rsp);
            }
            
            os_enqueue_event(&client->on_req_completed, client, &client, NULL, NULL);
        }
    } else if (event->event_id == HTTP_EVENT_DISCONNECTED) {
        debug("HTTP_EVENT: http client disconnected");
        ipv4_conn_disconnect(&client->base.base);
        client->base.req.state = HTTP_REQ_STATE_DISCONNECTED;
        // TODO: 
        // https://github.com/espressif/esp-idf/blob/ce6085349f8d5a95fc857e28e2d73d73dd3629b5/examples/protocols/esp_http_client/main/esp_http_client_example.c
        // esp_err_t err = esp_tls_get_and_clear_last_error((esp_tls_error_handle_t)evt->data, &mbedtls_err, NULL);
        // if (err != 0) {
        //     ESP_LOGI(TAG, "Last esp error code: 0x%x", err);
        //     ESP_LOGI(TAG, "Last mbedtls failure: 0x%x", mbedtls_err);
        // }
    } else if (event->event_id == HTTP_EVENT_REDIRECT) {
        debug("HTTP_EVENT: http client redirect");
        // TODO: handle redirect
        // https://github.com/espressif/esp-idf/blob/ce6085349f8d5a95fc857e28e2d73d73dd3629b5/examples/protocols/esp_http_client/main/esp_http_client_example.c
        // esp_http_client_set_header(client->impl, "From", "user@example.com");
        // esp_http_client_set_header(client->impl, "Accept", "text/html");
        // esp_http_client_set_redirection(client->impl);
    }
    
    return ESP_OK;
}

code_t hal_http_client_init(http_client_t *client) {
    // if we init the esp_http_client here, we can't set the url until we have the request
    // and it will then think the host changed and trigger disconnect events before it
    // has even connected... so we need to init the client in send instead, or at least
    // once we have the url

    // esp_http_client_config_t cfg = {
    //     .event_handler = __esp_http_client_callback,
    //     // .is_async = true, // https only
    //     .url = "http://0.0.0.0",
    //     .user_data = client
    // };
    
    // esp_http_client_handle_t impl = esp_http_client_init(&cfg);

    // if (impl == NULL) {
    //     return error(CODE_NULL_REF, "esp_http_client_init returned null client_handle");
    // }
    
    // client->base.impl = impl;

    return CODE_SUCCESS;
}

code_t hal_http_client_send(http_client_t *client) {
    code_t result = CODE_SUCCESS;
    http_req_t *req = &client->base.req;
    http_rsp_t *rsp = &client->base.rsp;
    char *url_buf;
    url_print(&req->url, &url_buf);

    if (client->base.impl == NULL) {
        esp_http_client_config_t cfg = {
            .event_handler = __esp_http_client_callback,
            // .is_async = true, // https only
            .url = url_buf,
            .user_data = client,
            .method = __translate_to_http_client_method(req->method)
        };
        
        esp_http_client_handle_t impl = esp_http_client_init(&cfg);
        client->base.impl = impl;
    } else {
        hal_try_fail(esp_http_client_set_url(client->base.impl, url_buf));
        esp_http_client_set_method(client->base.impl, __translate_to_http_client_method(req->method));
    }

    void **values = hashtable_get_values(&req->base.headers.table);

    for (int i = 0; i < hashtable_get_count(&req->base.headers.table); i++) {
        http_header_t *header = (http_header_t *)values[i];
        hal_try_fail(esp_http_client_set_header(client->base.impl, header->name, header->value));
    }

    len_t content_len = 0;
    bytes_t *data = NULL;
    char *content;
    if (req->base.content.can_read(&req->base.content)) {
        if (req->base.content.can_seek(&req->base.content, STREAM_CHANNEL_READ)) {
            req->base.content.set_pos(&req->base.content, STREAM_CHANNEL_READ, 0);
            content_len = req->base.content.get_len(&req->base.content, STREAM_CHANNEL_READ);
            char post_data[content_len];
            req->base.content.read(&req->base.content, post_data, content_len);
            content = post_data;
        } else {
            data = bytes_alloc(HTTP_DATA_CHUNK_SIZE);
            while (req->base.content.can_read(&req->base.content)) {
                if (data->size - content_len < HTTP_DATA_CHUNK_SIZE) {
                    if_not_try(bytes_grow(data, HTTP_DATA_CHUNK_SIZE)) {
                        result = CODE_ALLOC_FAIL;
                        break;
                    }
                }
                content_len += req->base.content.read(&req->base.content, data->buf + content_len, HTTP_DATA_CHUNK_SIZE);
            }
            content = (char *)data->buf;
        }

        if (!FAILURE) {
            result = hal_try(esp_http_client_set_post_field(client->base.impl, content, content_len));
        }
    }

    if (!FAILURE) {
        result = hal_try(esp_http_client_perform(client->base.impl));
        req->state = HTTP_REQ_STATE_SENT;
    }

    if (!FAILURE) {
        rsp->status_code = esp_http_client_get_status_code(client->base.impl);
        rsp->base.content_len = esp_http_client_get_content_length(client->base.impl);
    }

    if (values != NULL) {
        mem->free(values);
    }

    if (data != NULL) {
        mem->free(data);
    }

    debug("http response finished: status=%i, content_len=%li", rsp->status_code, rsp->base.content_len);

    // TODO: determine what this means (async/sync) since http can only run synchronously on esp...
    // maybe async means we notify using esp events, and !async means we notify procedurally in 
    // this function? doesn't make much difference here but needs to be one or the other
    // or we are likely to double trigger events or trigger out of order...
    if (!client->base.is_async && req->state != HTTP_REQ_STATE_COMPLETED) {
        req->state = HTTP_REQ_STATE_COMPLETED;
        event_emit(&client->on_req_completed, client, rsp);
    }

    return result;
}

code_t hal_http_client_update(http_client_t *client) {
    return CODE_SUCCESS;
}

code_t hal_http_client_end_req(http_client_t *client, bool disconnect) {
    if (disconnect && ipv4_conn_is_connected(&client->base.base)) {
        return hal_try(esp_http_client_close(client->base.impl));
    } else {
        return CODE_SUCCESS;
    }
}

code_t hal_http_client_dispose(http_client_t *client) {
    if (ipv4_conn_is_connected(&client->base.base)) {
        http_client_end_req(client, true);
    }
    return hal_try(esp_http_client_cleanup(client->base.impl));
}

#endif




// HTTP_SERVER
#if OS_CAPS(NET_HTTP_SERVER)

void __http_server_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    esp_http_server_event_id_t event = (esp_http_server_event_id_t)event_id;
    http_server_t *server = (http_server_t*)event_handler_arg;

    // char *tName = pcTaskGetName(xTaskGetCurrentTaskHandle());
    // component_debug(&__http_server.log, "http_server_event_handler: current_task=%s, event=%i", tName, event);

    switch (event) {
        case HTTP_SERVER_EVENT_ERROR:
            // this triggers even when the error is because we responded with a non-success
            // it doesn't necessarily mean the server is in a bad state
            // not sure if it triggers on actual server errors
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server error");
            // TODO: try to get more info about the error here
            __http_server.failure.event_type = HTTP_SERVER_EVENT_TYPE_ERROR;
            __http_server.failure.reason = HTTP_SERVER_REASON_UNKNOWN;
            __http_server.failure.args = NULL;
            __http_server.failure.error_code = CODE_HTTP_ERROR;
            
            os_enqueue_event(&server->on_error, server, &__http_server.failure, NULL, NULL);
            break;
        case HTTP_SERVER_EVENT_START:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server started");
            server->state = HTTP_SERVER_STATE_RUNNING;
            __http_server.hal_config.on_started(__http_server.base);
            os_enqueue_event(&server->on_startup, server, NULL, NULL, NULL);
            break;
        case HTTP_SERVER_EVENT_ON_CONNECTED:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server connected");
            break;
        case HTTP_SERVER_EVENT_ON_HEADER:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server header received");
            int *sockfd = (int*)event_data;
            break;
        case HTTP_SERVER_EVENT_HEADERS_SENT:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server headers sent");
            break;
        case HTTP_SERVER_EVENT_ON_DATA:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server data received");
            // esp_http_server_event_data *recvd_data = (esp_http_server_event_data*)event_data;
            break;
        case HTTP_SERVER_EVENT_SENT_DATA:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server data sent");
            // esp_http_server_event_data *sent_data = (esp_http_server_event_data*)event_data;
            break;
        case HTTP_SERVER_EVENT_DISCONNECTED:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server disconnected");
            break;
        case HTTP_SERVER_EVENT_STOP:
            component_debug(&__http_server.log, "HTTP_SERVER_EVENT: http server stopped");
            server->state = HTTP_SERVER_STATE_STOPPED;
            __http_server.hal_config.on_shutdown(__http_server.base);
            os_enqueue_event(&server->on_shutdown, server, NULL, NULL, NULL);
            break;
        default:
            component_error(&__http_server.log, CODE_NETWORK_ERROR, "HTTP_SERVER_EVENT: unhandled event: %i", event);
            __http_server.failure.event_type = HTTP_SERVER_EVENT_TYPE_UNKNOWN;
            __http_server.failure.reason = HTTP_SERVER_REASON_UNKNOWN_EVENT;
            __http_server.failure.args = NULL;
            __http_server.failure.error_code = CODE_HTTP_ERROR;
            os_enqueue_event(&server->on_error, server, &__http_server.failure, NULL, NULL);
            break;
    }
}

static ipv4_addr_t __get_ipv4_addr_from_sockfd(int sockfd, bool get_local) {
    // https://esp32.com/viewtopic.php?t=8317
    // appears http server starts in ipv6 mode, so to get the ipv4 you 
    // have to get the ipv6 address and convert it to ipv4
    struct sockaddr_in6 addr;
    socklen_t addrlen=sizeof(addr);
    int result;

    if (get_local) {
        result = getsockname(sockfd, (struct sockaddr *)&addr, &addrlen);
    } else {
        result = getpeername(sockfd, (struct sockaddr *)&addr, &addrlen);
    }
    
    if (result == 0) {
        return (ipv4_addr_t)addr.sin6_addr.un.u32_addr[3];
    } else {
        component_error(&__http_server.log, CODE_NETWORK_ERROR, "failed to get ipv4 address from sockfd. sockfd=%i, get_local=%i", sockfd, get_local);
        return 0;
    }
}

static esp_err_t __http_server_on_connect(httpd_handle_t hd, int sockfd) {
    esp_http_conn_t *client = pool_take(&__http_server.client_pool);
    // http_conn_init(&client->base, __http_server.base->binding, true); // TODO: async mode here?
    client->sockfd = sockfd;
    // client->req = NULL;
    // client->base.impl = client;
    ipv4_conn_init(&client->conn, __http_server.base->binding);
    // TODO: find a way to get remote port... or remove if it's not needed
    ipv4_conn_connect_to(&client->conn, __http_server.config.port, __get_ipv4_addr_from_sockfd(sockfd, false), 80);

    // client->remote_addr = __get_ipv4_addr_from_sockfd(sockfd, false);
    // client->remote_port = 80; 
    // ipv4_conn_connect_to(&client->base.base, __http_server.config.port, __get_ipv4_addr_from_sockfd(sockfd, false), 80);
    hashtable_insert(&__http_server.connections, &sockfd, client);

    __http_server.hal_config.on_client_connect(__http_server.base, &client->conn);

    // debug("http server client connected: %s", ip_addr_print(&client->base.base.remote_addr));
    // component_debug(&__http_server.log, "http server client connected: %s", ip_addr_print(&client->remote_addr));

    return ESP_OK;
}

static void __http_server_on_disconnect(httpd_handle_t hd, int sockfd) {
    esp_http_conn_t *client = hashtable_get(&__http_server.connections, &sockfd);

    if (client != NULL) {
        __http_server.hal_config.on_client_disconnect(__http_server.base, &client->conn);
        
        // component_info(&__http_server.log, "http server client disconnected: %s", ip_addr_print(&client->remote_addr));
        // info("http server client disconnected: %s", ip_addr_print(&client->base.base.remote_addr));
        
        // ipv4_conn_disconnect(&client->base.base);
        hashtable_remove(&__http_server.connections, &sockfd);
        // client->base.impl = NULL;
        // client->req = NULL;
        client->sockfd = -1;
        ipv4_conn_disconnect(&client->conn);
        // client->remote_addr = IP_ADDR_EMPTY;
        // client->remote_port = NET_PORT_EMPTY;
        // http_conn_reset(&client->base, true);
        pool_return(&__http_server.client_pool, client);
    } else {
        component_error(&__http_server.log, CODE_KEY_NOT_FOUND, "http server client for sock %d not found in connection pool", sockfd);
    }
}

static event_t __on_http_server_user_req;
static void *__http_server_user_req_event_handler(event_t *event, void *sender, void *args, void *state);

code_t hal_http_server_init(http_server_t *server, http_server_config_t *config, 
    hal_http_server_config_t *hal_config) {
    __http_server.base = server;
    __http_server.httpd = NULL;
    __http_server.config = *config;
    __http_server.hal_config = *hal_config;

    log_config_t log_cfg = LOG_CONFIG_CREATE_ARGS_DEF();
    log_cfg.threshold = LOG_DEBUG;
    log_cfg.get_tag = __http_server.hal_config.status_tagger;
    component_log_init(&__http_server.log, server, "esp_http_server", &log_cfg);

    pool_create_args_t pool_args = POOL_CREATE_ARGS_DEF();
    debug_name_set(&pool_args, "http_client_pool");
    pool_args.item_type.datatype = DATATYPE_OBJECT;
    pool_args.item_type.size_hint = sizeof(esp_http_conn_t);
    pool_args.item_init.prealloc = true;
    log_config_t pool_log_cfg = LOG_CONFIG_CREATE_ARGS_DEF();
    pool_args.log_config = &pool_log_cfg;
    pool_init(&__http_server.client_pool, &pool_args);

    hashtable_config_t hash_cfg = HASHTABLE_CONFIG_DEF();
    debug_name_set(&hash_cfg, "http_server_connections");
    hash_cfg.key_type = HASHTABLE_KEY_INT;
    hash_cfg.key_size = sizeof(int);
    hashtable_init(&__http_server.connections, &hash_cfg);

    event_init(&__on_http_server_user_req);
    event_subscribe(&__on_http_server_user_req, __http_server_user_req_event_handler, server);
    
    return hal_try(esp_event_handler_register(ESP_HTTP_SERVER_EVENT, ESP_EVENT_ANY_ID, 
        __http_server_event_handler, server));
}

static esp_err_t __http_server_def_req_handler(httpd_req_t *req);
#define ESP_HTTP_SERVER_DEF_HANDLER_URI "/?*"

static esp_err_t __http_server_def_err_handler(httpd_req_t *req, httpd_err_code_t error) {
    // chance to capture errors that weren't caught by the user's custom handlers
    // and handle them here
    http_rsp_code_t rsp_code = __translate_httpd_err_code_to_http_rsp_code(error);
    
    component_warn(&__http_server.log, "http server error: %s", http_rsp_code_to_str(rsp_code));

    // default behavior is to fallback to esp behavior to send with pre-canned msg
    hal_try(httpd_resp_send_err(req, error, NULL));
    
    // return non-success to close underlying socket connection, unless the error can be 
    // handled and the connection should remain open
    return ESP_FAIL;
}

static esp_err_t __http_server_invalid_route_err_handler(httpd_req_t *req, httpd_err_code_t error) {
    // 404 handler indicates the user has registered custom handlers and this req didn't match them.
    // if the user also registered a catchall handler, trigger that now with the 404
    // to give them a chance to intercept it
    component_info(&__http_server.log, "http invalid route: %s %s", http_method_str(req->method), req->uri);
    
    esp_err_t err = __http_server_def_req_handler(req);
    return err;
}

code_t hal_http_server_start(http_server_t *self) {
    httpd_config_t esp_config = HTTPD_DEFAULT_CONFIG();
    esp_config.lru_purge_enable = true;
    esp_config.max_open_sockets = __http_server.config.max_connections;
    esp_config.open_fn = __http_server_on_connect;
    esp_config.close_fn = __http_server_on_disconnect;
    esp_config.uri_match_fn = httpd_uri_match_wildcard;

    hal_if_try (httpd_start(&__http_server.httpd, &esp_config)) {
        // register catchall handlers that will trigger if no other handler was found
        httpd_uri_t def_handler = {
            .uri = ESP_HTTP_SERVER_DEF_HANDLER_URI,
            .method = HTTP_GET,
            .handler = __http_server_def_req_handler,
            .user_ctx = NULL
        };
        component_debug(&__http_server.log, "http server registering def handlers: GET/POST /?*");
        hal_if_try(httpd_register_uri_handler(__http_server.httpd, &def_handler)) {
            def_handler.method = HTTP_POST;
            hal_try(httpd_register_uri_handler(__http_server.httpd, &def_handler));
        }

        httpd_register_err_handler(__http_server.httpd, HTTPD_404_NOT_FOUND, __http_server_invalid_route_err_handler);
        httpd_register_err_handler(__http_server.httpd, HTTPD_405_METHOD_NOT_ALLOWED, __http_server_invalid_route_err_handler);
        httpd_register_err_handler(__http_server.httpd, HTTPD_500_INTERNAL_SERVER_ERROR, __http_server_def_err_handler);
    } else {
        component_error(&__http_server.log, CODE_NETWORK_ERROR, "failed to start http server");
    }

    if (_os_code < CODE_SUCCESS) {
        component_error(&__http_server.log, _os_code, "failed to start http server");
        httpd_stop(__http_server.httpd);
        return _os_code;
    } else {
        self->state = HTTP_SERVER_STATE_RUNNING;
        return CODE_SUCCESS;
    }

    return _os_code;
}

code_t __http_server_req_get_header(http_conn_t *self, char *key, str_t *pvalue) {
    esp_http_conn_t *esp_client = self->impl;
    httpd_req_t *req = self->req.impl;
    len_t hdr_len = httpd_req_get_hdr_value_len(req, key);

    if (pvalue->len < hdr_len) {
        return component_error(&__http_server.log, CODE_OVERFLOW, "http header value buffer too small: %i < %i", pvalue->len, hdr_len);
    }
    
    return hal_try(httpd_req_get_hdr_value_str(req, key, pvalue->text, hdr_len));
}

code_t __http_server_req_set_header(http_conn_t *self, char *key, str_t *value) {
    return component_error(&__http_server.log, CODE_INVALID_ACTION, "http server request headers are read-only");
}

code_t __http_server_rsp_get_header(http_conn_t *self, char *key, str_t *pvalue) {
    return component_error(&__http_server.log, CODE_INVALID_ACTION, "http server request headers are write-only");
}

code_t __http_server_rsp_set_header(http_conn_t *self, char *key, str_t *value) {
    esp_http_conn_t *esp_client = self->impl;
    httpd_req_t *req = self->req.impl;
    if (strncmp(key, HTTP_HEADER_CONTENT_TYPE, HTTP_HEADER_NAME_MAX_SIZE)) {
        component_debug(&__http_server.log, "http_server setting content-type header: %s", key, value->text);
        return hal_try(httpd_resp_set_type(req, value->text));
    } else {
        return hal_try(httpd_resp_set_hdr(req, key, value->text));
    }
}

static code_t __http_server_req_get_query_value(http_conn_t *conn, char *key, str_t *pvalue) {
    esp_http_conn_t *esp_client = conn->impl;
    httpd_req_t *req = conn->req.impl;
    esp_err_t err = httpd_query_key_value(conn->req.url.query, key, pvalue->text, pvalue->len);

    if (err == ESP_ERR_NOT_FOUND) {
        return CODE_KEY_NOT_FOUND;
    } else if (err == ESP_ERR_INVALID_SIZE) {
        return CODE_OVERFLOW;
    } else if (err == ESP_OK) {
        return CODE_SUCCESS;
    } else {
        return hal_sys_translate_native_code(err);
    }
}

static code_t __http_server_begin_rsp(httpd_req_t *req, http_conn_t *client, esp_http_conn_t **pesp_client) {
    int sockfd = httpd_req_to_sockfd(req);
    esp_http_conn_t *esp_client = hashtable_get(&__http_server.connections, &sockfd);

    if (esp_client != NULL) {
        http_conn_init(client, __http_server.base->binding, false);
        
        client->impl = esp_client;
        client->req.impl = req;
        client->req.get_header = __http_server_req_get_header;
        client->req.set_header = __http_server_req_set_header;
        client->rsp.get_header = __http_server_rsp_get_header;
        client->rsp.set_header = __http_server_rsp_set_header;
        client->req.get_query_value = __http_server_req_get_query_value;
        client->base = esp_client->conn;

        if (pesp_client != NULL) {
            *pesp_client = esp_client;
        }
        
        component_debug(&__http_server.log, "http server received request: %s %s", http_method_str(req->method), req->uri);

        client->req.method = __translate_esp_http_req_method(req->method);
        url_parse(req->uri, &client->req.url);
        if (client->req.url.host == NULL) {
            client->req.url.host = mem->alloc(sizeof(ipv4_addr_str_t));
            ip_addr_print_to(&__http_server.base->binding->ip, client->req.url.host);
        }
        client->req.url.port = __http_server.config.port;
        client->req.url.scheme = __http_server.config.scheme;
        client->req.base.content_len = req->content_len;
        client->req.state = HTTP_REQ_STATE_CONTENT_RECEIVING;

        // TODO: check out http_method_str for an example of dynamically printing const values or enums
        component_debug(&__http_server.log, "http client receiving request: %s %s", http_method_str(req->method), client->req.url.path);

        // receive content body
        if (req->content_len > 0) {
            http_init_content(&client->req.base, req->content_len, true);
            int recvd = 0;
            
            if (client->req.base.content.can_seek(&client->req.base.content, STREAM_CHANNEL_WRITE)) {
                void *p;
                if_not_try(client->req.base.content.seek(&client->req.base.content, STREAM_CHANNEL_WRITE, 0, &p)) {
                    return CODE_STREAM_NOT_SEEKABLE;
                }
                recvd = httpd_req_recv(req, p, client->req.base.content.get_len(&client->req.base.content, STREAM_CHANNEL_WRITE));

                if (recvd < req->content_len) {
                    return component_error(&__http_server.log, CODE_STREAM_NOT_WRITABLE, "failed to write http request data to buffer");
                }
            } else {
                char buf[HTTP_DATA_CHUNK_SIZE];
                while (recvd < req->content_len) {
                    int r = httpd_req_recv(req, buf, HTTP_DATA_CHUNK_SIZE);
                    if_not_try(client->req.base.content.write(&client->req.base.content, buf, r)) {
                        return component_error(&__http_server.log, CODE_STREAM_NOT_WRITABLE, "failed to write http request data to buffer");
                    }
                    recvd += r;

                    if (recvd >= req->content_len) {
                        break;
                    }
                }
            }
        }

        client->req.state = HTTP_REQ_STATE_CONTENT_RECEIVED;

    } else {
        return component_error(&__http_server.log, CODE_KEY_NOT_FOUND, "http server client for sock %d not found in connection pool", sockfd);
    }

    __http_server.hal_config.on_req(__http_server.base, client);

    return CODE_SUCCESS;
}

static void *__http_server_end_rsp(esp_http_conn_t *esp_client, httpd_req_t *req, http_conn_t *client) {
    // esp_http_conn_t *esp_client = (esp_http_conn_t*)args;
    // httpd_req_t *req = esp_client->req;
    // http_conn_t *client = &esp_client->base;
    http_rsp_t *rsp = &client->rsp;

    __http_server.hal_config.on_rsp(__http_server.base, client);

    // component_debug(&__http_server.log, "sending http response: status=%i, content_len=%li", rsp->status_code, rsp->base.content_len);
    
    httpd_resp_set_status(req, http_rsp_code_to_str(rsp->status_code));
    httpd_resp_set_type(req, rsp->base.content_type);

    iterator_t it;
    http_headers_get_iterator(&rsp->base.headers, &it);
    bool content_len_set = false;
    while (iterator_next(&it)) {
        http_header_t *header = (http_header_t*)it.current;

        // it seems esp-idf sets content-length on it's own so we can't set that here
        // or we get a duplicate header error
        if (strncmp(header->name, HTTP_HEADER_CONTENT_TYPE, HTTP_HEADER_NAME_MAX_SIZE)) {
            component_debug(&__http_server.log, "http_server setting content-type header: %s", header->name, header->value);
            httpd_resp_set_type(req, header->value);
        } else {
            if (strncmp(header->name, HTTP_HEADER_CONTENT_LENGTH, HTTP_HEADER_NAME_MAX_SIZE)) {
                content_len_set = true;
            }
            httpd_resp_set_hdr(req, header->name, header->value);
        }
    }

    // seems esp-idf sets content-length on it's own so we can't set that here or we get a duplicate header error
    // if (!content_len_set) {
    //     char i_str[33];
    //     httpd_resp_set_hdr(req, HTTP_HEADER_CONTENT_LENGTH, itoa(rsp->base.content_len, i_str, 10));
    // }

    if (http_status_code_is_error(rsp->status_code)) {
        // can also use httpd_resp_send_custom_err to send a custom error page or message,
        // or a custom error code that esp-idf doesn't have built-in
        if (rsp->base.content_len > 0) {
            // TODO: support custom error content, i.e. error pages, json object, etc.
        }
        hal_try(httpd_resp_send_err(req, rsp->status_code, NULL));
    } else {
        if (rsp->base.content_len > 0) {
            if (rsp->base.content.can_seek(&rsp->base.content, STREAM_CHANNEL_READ)) {
                char *p;
                rsp->base.content.seek(&rsp->base.content, STREAM_CHANNEL_READ, 0, (void **)&p);
                hal_try(httpd_resp_send(req, p, rsp->base.content_len));
            } else {
                char content_buf[HTTP_DATA_CHUNK_SIZE];
                len_t total_len = 0;
                while (rsp->base.content.can_read(&rsp->base.content)) {
                    int len = rsp->base.content.read(&rsp->base.content, content_buf, HTTP_DATA_CHUNK_SIZE);
                    total_len += len;
                    hal_try(httpd_resp_send_chunk(req, content_buf, len));
                }
                // When you are finished sending all your chunks, you must call this function with buf_len as 0.
                // https://docs.espressif.com/projects/esp-idf/en/v4.2/esp32/api-reference/protocols/esp_http_server.html
                httpd_resp_send_chunk(req, NULL, 0);
                if (total_len != rsp->base.content_len) {
                    component_error(&__http_server.log, CODE_STREAM_NOT_READABLE, 
                        "%i bytes read from content buffer does not match content length: %i", total_len, rsp->base.content_len);
                }
            }
        } else {
            component_info(&__http_server.log, "non-error http response has no content");
            hal_try(httpd_resp_send(req, NULL, 0));
        }
    }
    
    // TODO: do we need to trigger then end event here? or is it enough to just send the response?
    // TODO: should we retain the client until the connection is closed? or dispose it now and recreate later?
    http_conn_dispose(client);

    component_debug(&__http_server.log, "http response sent");

    return NULL;
}


static esp_err_t __http_server_def_req_handler(httpd_req_t *req) {
    if (__http_server.base->on_request.subscriber_count == 0) {
        // TODO: if no default user handler is registered, we just send a 404?
    }
    
    len_t mem_start = mem_available();
    esp_http_conn_t *esp_client;
    http_conn_t client;
    __http_server_begin_rsp(req, &client, &esp_client);

    if (__http_server.config.on_req != NULL) {
        __http_server.config.on_req(__http_server.base, &client);
    }

    event_emit(&__http_server.base->on_request, __http_server.base, &client);

    __http_server_end_rsp(esp_client, req, &client);
    // __http_server_end_rsp(&__http_server.base->on_request, __http_server.base, client, NULL);
    // enqueue event seems to end up with the request being disposed before the response is sent
    // so we may have to call this event synchronously here and be careful in the handler...
    // os_enqueue_event(&__http_server.base->on_request, __http_server.base, client, NULL, __http_server_end_rsp);

    len_t mem_end = mem_available();

    if (mem_end < mem_start) {
        component_debug(&__http_server.log, "http server request handler leaked %li bytes of memory", mem_start - mem_end);
    }

    return ESP_OK;
}


static void *__http_server_user_req_event_handler(event_t *event, void *sender, void *args, void *state) {
    httpd_req_t *req = (httpd_req_t*)args;
    component_debug(&__http_server.log, "http server user request handler: %s %s", 
        http_method_str(req->method), req->uri);
    len_t mem_start = mem_available();
    esp_http_conn_t *esp_client;
    http_server_route_t *route = req->user_ctx;
    http_conn_t client;
    __http_server_begin_rsp(req, &client, &esp_client);

    // TODO: translate req to hal req and get http client
    route->handler(__http_server.base, &client, route->context);
    __http_server_end_rsp(esp_client, req, &client);
    // __http_server_end_rsp(&__http_server.base->on_request, __http_server.base, client, NULL);
    
    len_t mem_end = mem_available();

    if (mem_end < mem_start) {
        component_debug(&__http_server.log, "http server request handler leaked %li bytes of memory", mem_start - mem_end);
    }

    return NULL;
}

static esp_err_t __http_server_user_req_handler(httpd_req_t *req) {
    // os_enqueue_event(&__on_http_server_user_req, __http_server.base, req, NULL, NULL);

    component_debug(&__http_server.log, "http server user request handler: %s %s", 
        http_method_str(req->method), req->uri);
    len_t mem_start = mem_available();
    esp_http_conn_t *esp_client;
    http_server_route_t *route = req->user_ctx;
    http_conn_t client;
    __http_server_begin_rsp(req, &client, &esp_client);

    // TODO: translate req to hal req and get http client
    route->handler(__http_server.base, &client, route->context);
    __http_server_end_rsp(esp_client, req, &client);
    // __http_server_end_rsp(&__http_server.base->on_request, __http_server.base, client, NULL);
    
    len_t mem_end = mem_available();

    if (mem_end < mem_start) {
        component_debug(&__http_server.log, "http server request handler leaked %li bytes of memory", mem_start - mem_end);
    }
    
    return ESP_OK;
}

code_t hal_http_server_reg_route(http_server_t *server, http_server_route_t *route) {
    if (server->state == HTTP_SERVER_STATE_STARTING) {
        return component_error(&__http_server.log, CODE_INVALID_STATE, "http server still starting, use on_startup event to register handlers");
    } else if (server->state != HTTP_SERVER_STATE_RUNNING) {
        return component_error(&__http_server.log, CODE_INVALID_STATE, "http server not running");
    }
    if (strempty(route->path)) {
        return component_error(&__http_server.log, CODE_INVALID_ARGS, "http server path cannot be empty");
    }

    httpd_method_t httpd_method = __translate_to_httpd_method(route->method);
    
    httpd_uri_t esp_handler = {
        .uri = route->path,
        .method = httpd_method,
        .handler = __http_server_user_req_handler,
        .user_ctx = route
    };

    // the default handler catches all url's so if we don't unregister it first, the new
    // handler will be rejected as a duplicate. so, once a user has registered a handler
    // they will no longer receive the default handler as a fallthrough handler...
    esp_err_t err = httpd_unregister_uri_handler(__http_server.httpd, ESP_HTTP_SERVER_DEF_HANDLER_URI, httpd_method);
    // no way to know if it's already unregistered, so we just ignore the error
    if (err == ESP_OK) {
        component_info(&__http_server.log, "http server unregistered default handler for method=%s", http_method_str(httpd_method));
    }

    component_debug(&server->log, "esp http server registering user handler: method=%s path=%s", 
        http_method_str(httpd_method), route->path);
    return hal_try(httpd_register_uri_handler(__http_server.httpd, &esp_handler));
}

code_t hal_http_server_unreg_route(http_server_t *self, http_server_route_t *route) {
    if (self->state == HTTP_SERVER_STATE_STARTING) {
        return component_error(&__http_server.log, CODE_INVALID_STATE, "http server still starting, use on_startup event to unregister handlers");
    } else if (self->state != HTTP_SERVER_STATE_RUNNING) {
        return component_error(&__http_server.log, CODE_INVALID_STATE, "http server not running");
    }
    if (strempty(route->path)) {
        return component_error(&__http_server.log, CODE_INVALID_ARGS, "http server path cannot be empty");
    }

    httpd_method_t httpd_method = __translate_to_httpd_method(route->method);
    
    component_debug(&self->log, "esp http server unregistering user handler: method=%s path=%s", 
        http_method_str(httpd_method), route->path);
    return hal_try(httpd_unregister_uri_handler(__http_server.httpd, route->path, httpd_method));
}


code_t hal_http_server_update(http_server_t *self) {
    // TODO: any synchronous version of this?
    return CODE_UNHANDLED;
}

code_t hal_http_server_stop(http_server_t *self) {
    if (__http_server.httpd != NULL) {
        hal_if_try(httpd_stop(__http_server.httpd)) {
            // TODO: should we dispose everything here?
            // or should the server be re-startable without initialization?
            return CODE_SUCCESS;
        }
        httpd_unregister_uri_handler(__http_server.httpd, ESP_HTTP_SERVER_DEF_HANDLER_URI, HTTP_GET);
        httpd_unregister_uri_handler(__http_server.httpd, ESP_HTTP_SERVER_DEF_HANDLER_URI, HTTP_POST);
        return _os_code;
    } else {
        return component_error(&__http_server.log, CODE_NULL_REF, "http server not initialized or started");
    }
}

code_t hal_http_server_dispose(http_server_t *self) {
    // TODO: unregister all handlers? or is this handled by stopping the server?
    if_try (hal_http_server_stop(self)) {
        __http_server.httpd = NULL;
        __http_server.base = NULL;
        __http_server.config = HTTP_SERVER_CONFIG_DEF();
    }
    return _os_code;
}

#endif

#endif