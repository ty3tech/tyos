#include "t3/esp32/core.h"
#include "t3/esp32/net.h"
#include "esp_wifi.h"
#include "esp_http_client.h"
#include "esp_event.h"
#include "t3/hal/net.h"
#include "t3/net/http.h"
#include "t3/bin.h"



//******** VARS_AND STATE *********/

#if !OS_CAPS(CORE_EVENTS)
static void(*__scan_result_callback)(wifi_ap_scanner_t *scanner, wifi_access_point_t result) = NULL;
static void(*__scan_finished_callback)(wifi_ap_scanner_t *scanner) = NULL;
#endif
static wifi_scan_config_t __esp_scan_cfg = WIFI_SCAN_PARAMS_DEFAULT_CONFIG();
static wifi_access_point_t __ap_result;
static wifi_ap_record_t __esp_ap_result;
static wifi_ap_scanner_t *__active_scanner;





//******** ERRORS_AND_EVENTS *********/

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

static void __wifi_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    debug("esp32 wifi event received: %i", event_id);

    wifi_event_t event = (wifi_event_t)event_id;

    if (event == WIFI_EVENT_STA_START) {
        debug("ESP32 WIFI_EVENT_STA_START");
    } else if (event_id == WIFI_EVENT_STA_CONNECTED) {
        debug("ESP32 WIFI_EVENT_STA_CONNECTED");
    } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
        debug("ESP32 WIFI_EVENT_STA_DISCONNECTED");
    } else if (event_id == IP_EVENT_STA_GOT_IP) {
        debug("ESP32 IP_EVENT_STA_GOT_IP");
    } else if (event == WIFI_EVENT_WIFI_READY) {
        debug("ESP32 WIFI_EVENT_WIFI_READY");
    } else if (event == WIFI_EVENT_HOME_CHANNEL_CHANGE) {
        debug("ESP32 WIFI_EVENT_HOME_CHANNEL_CHANGE");
    } else if (event == WIFI_EVENT_AP_START) {
        debug("ESP32 WIFI_EVENT_AP_START");
    } else if (event == WIFI_EVENT_SCAN_DONE) {
        debug("ESP32 WIFI_EVENT_SCAN_DONE");
        hal_wifi_ap_scanner_update(__active_scanner);

#if OS_CAPS(CORE_EVENTS)
        if (__active_scanner != NULL) {
            event_emit(&__active_scanner->on_scan_finished, __active_scanner, NULL);
        }
#else
        if (__scan_finished_callback) {
            __scan_finished_callback(NULL);
        }
#endif
        __active_scanner = NULL;
    } 
}

static void __ip_event_handler(void* event_handler_arg, esp_event_base_t event_base,
    int32_t event_id, void* event_data) {
    debug("esp32 ip event received: %i", event_id);

    ip_event_t event = (ip_event_t)event_id;

    // IP_EVENT_STA_GOT_IP,               /*!< station got IP from connected AP */
    // IP_EVENT_STA_LOST_IP,              /*!< station lost IP and the IP is reset to 0 */
    // IP_EVENT_AP_STAIPASSIGNED,         /*!< soft-AP assign an IP to a connected station */
    // IP_EVENT_GOT_IP6,                  /*!< station or ap or ethernet interface v6IP addr is preferred */
    // IP_EVENT_ETH_GOT_IP,               /*!< ethernet got IP from connected AP */
    // IP_EVENT_ETH_LOST_IP,              /*!< ethernet lost IP and the IP is reset to 0 */
    // IP_EVENT_PPP_GOT_IP,               /*!< PPP interface got IP */
    // IP_EVENT_PPP_LOST_IP,              /*!< PPP interface lost IP */
    // IP_EVENT_TX_RX, 

    if (event == IP_EVENT_STA_GOT_IP) {
        debug("ESP32 IP_EVENT_STA_GOT_IP");
    } else if (event_id == IP_EVENT_STA_LOST_IP) {
        debug("ESP32 IP_EVENT_STA_LOST_IP");
    } else if (event_id == IP_EVENT_AP_STAIPASSIGNED) {
        debug("ESP32 IP_EVENT_AP_STAIPASSIGNED");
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
    }
}


//******** INIT_NETWORKING *********/

code_t t3_esp32_init_networking() {
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, __wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, __ip_event_handler, NULL);

    esp_netif_init();
    /* esp_netif_t *esp_netif = */
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = false;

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




//******** WIFI_AP_SCANNER *********/

static wifi_auth_caps_t __translate_wifi_authmode(wifi_auth_mode_t mode) {
    // WIFI_AUTH_OPEN = 0,         /**< authenticate mode : open */
    // WIFI_AUTH_WEP,              /**< authenticate mode : WEP */
    // WIFI_AUTH_WPA_PSK,          /**< authenticate mode : WPA_PSK */
    // WIFI_AUTH_WPA2_PSK,         /**< authenticate mode : WPA2_PSK */
    // WIFI_AUTH_WPA_WPA2_PSK,     /**< authenticate mode : WPA_WPA2_PSK */
    // WIFI_AUTH_ENTERPRISE,       /**< authenticate mode : WiFi EAP security */
    // WIFI_AUTH_WPA2_ENTERPRISE = WIFI_AUTH_ENTERPRISE,  /**< authenticate mode : WiFi EAP security */
    // WIFI_AUTH_WPA3_PSK,         /**< authenticate mode : WPA3_PSK */
    // WIFI_AUTH_WPA2_WPA3_PSK,    /**< authenticate mode : WPA2_WPA3_PSK */
    // WIFI_AUTH_WAPI_PSK,         /**< authenticate mode : WAPI_PSK */
    // WIFI_AUTH_OWE,              /**< authenticate mode : OWE */
    // WIFI_AUTH_WPA3_ENT_192,     /**< authenticate mode : WPA3_ENT_SUITE_B_192_BIT */
    // WIFI_AUTH_WPA3_EXT_PSK,     /**< this authentication mode will yield same result as WIFI_AUTH_WPA3_PSK and not recommended to be used. It will be deprecated in future, please use WIFI_AUTH_WPA3_PSK instead. */
    // WIFI_AUTH_WPA3_EXT_PSK_MIXED_MODE, /**< this authentication mode will yield same result as WIFI_AUTH_WPA3_PSK and not recommended to be used. It will be deprecated in future, please use WIFI_AUTH_WPA3_PSK instead.*/
    // WIFI_AUTH_DPP,              /**< authenticate mode : DPP */
    // WIFI_AUTH_MAX

    // WIFI_AUTH_CAPS_WEP_PSK = 1,
    // WIFI_AUTH_CAPS_WPA = 2,
    // WIFI_AUTH_CAPS_WPA2 = 4,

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

static void __translate_wifi_ap_record(wifi_access_point_t *ap, wifi_ap_record_t *record) {
    ap->auth_caps = record->authmode;
    ap->channel = record->primary;
    ap->rssi = record->rssi;
    ap->ssid = str((char_t*)record->ssid);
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

    esp_err_t err = esp_wifi_scan_start(&__esp_scan_cfg, scanner->config.update_mode == WIFI_UPDATE_MODE_BLOCK);

    if (err != ESP_OK) {
        return error(hal_sys_translate_native_code(err), "failed to start wifi scan: %i", err);
    }

    __active_scanner = scanner;

    return CODE_SUCCESS;
}

code_t hal_wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    if (scanner != __active_scanner) {
        return error(CODE_INVALID_ARGS, "scanner is not active");
    }

    hal_if_try(esp_wifi_scan_stop()) {
        __active_scanner = NULL;
    }

    return _os_code;
}

code_t hal_wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    // if no active scanner, grab all results to clear the scan list from mem
    // otherwise, grab one at a time
    uint16_t count = __active_scanner != NULL ? 1 : 1000;
    esp_err_t err = esp_wifi_scan_get_ap_records(&count, &__esp_ap_result);

    if (err == ESP_ERR_WIFI_NOT_INIT) {
        return error(CODE_INVALID_STATE, "wifi not initialized");
    } 
    
    if (__active_scanner != NULL && count == 1) {
        __translate_wifi_ap_record(&__ap_result, &__esp_ap_result);
#if OS_CAPS(CORE_EVENTS)
        event_emit(&scanner->on_scan_result, scanner, &__ap_result);
#else
        if (__scan_result_callback != NULL) {
            __scan_result_callback(scanner, __ap_result);
        }
#endif
    }
    
    return CODE_SUCCESS;
}




//******** WIFI_CLIENT *********/


code_t hal_wifi_client_init(wifi_client_t *client) {
    client->impl = NULL;
    return CODE_SUCCESS;
}

code_t hal_wifi_client_update(wifi_client_t *client) {
    return CODE_SUCCESS;
}

code_t hal_wifi_client_join_ap(wifi_client_t *client, wifi_access_point_t *ap, str_t *pwd) {
    wifi_config_t wifi_config = {0};
    strlcpy((char *)wifi_config.sta.ssid, ap->ssid.text, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, pwd->text, sizeof(wifi_config.sta.password));
    wifi_config.sta.bssid_set = false;

    hal_try_catch(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config), __wifi_error_handler);
    hal_try_catch(esp_wifi_connect(), __wifi_error_handler);

    return _os_code;
}

code_t hal_wifi_client_join(wifi_client_t *client, str_t *ssid, str_t *pwd, wifi_auth_caps_t auth_caps) {
    wifi_config_t wifi_config = {0};
    strlcpy((char *)wifi_config.sta.ssid, ssid->text, sizeof(wifi_config.sta.ssid));
    strlcpy((char *)wifi_config.sta.password, pwd->text, sizeof(wifi_config.sta.password));
    wifi_config.sta.bssid_set = false;

    hal_try_catch(esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config), __wifi_error_handler);
    hal_try_catch(esp_wifi_connect(), __wifi_error_handler);

    return _os_code;
}





//******** HTTP_CLIENT *********/
static char __http_url_buf[256];

static esp_err_t __esp_http_client_callback(esp_http_client_event_t *event) {
    return ESP_OK;
}

code_t hal_http_client_init(http_client_t *self) {
    esp_http_client_config_t cfg = {
        .event_handler = __esp_http_client_callback,
        .is_async = true
    };

    esp_http_client_handle_t impl = esp_http_client_init(&cfg);

    if (impl == NULL) {
        return error(CODE_NULL_REF, "esp_http_client_init returned null client_handle");
    }
    
    self->impl = impl;


    return CODE_SUCCESS;
}


static esp_http_client_method_t __translate_http_method(http_req_method_t method) {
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

#define HTTP_DATA_CHUNK_SIZE 1024

code_t hal_http_client_send(http_client_t *self) {
    url_print(self->req.url, __http_url_buf);
    hal_try_fail(esp_http_client_set_url(self->impl, __http_url_buf));
    esp_http_client_set_method(self->impl, __translate_http_method(self->req.method));

    void **keys = hashtable_get_keys(&self->req.headers.table);

    for (int i = 0; i < hashtable_get_count(&self->req.headers.table); i++) {
        char *key = (char *)keys[i];
        char *value = (char *)hashtable_get(&self->req.headers.table, key);
        hal_try_fail(esp_http_client_set_header(self->impl, key, value));
    }

    len_t content_len = 0;
    if (self->req.content.can_read(&self->req.content)) {
        if (self->req.content.can_seek(&self->req.content)) {
            content_len = self->req.content.get_length(&self->req.content);
            char post_data[content_len];
            self->req.content.read(&self->req.content, post_data, content_len);
        } else {
            bytes_t *data = bytes_alloc(HTTP_DATA_CHUNK_SIZE);
            content_len += self->req.content.read(&self->req.content, data->buf + content_len, HTTP_DATA_CHUNK_SIZE);
        }
    }
    esp_http_client_set_post_field(self->impl, self->req.content.can_read, self->req.content.output->len);

    hal_try_fail(esp_http_client_perform(self->impl));

    mem.free(keys);

    return CODE_SUCCESS;
}

code_t hal_http_client_update(http_client_t *self) {
    return CODE_SUCCESS;
}
