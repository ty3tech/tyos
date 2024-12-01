#include "t3/rp2/core.h"

#if CAPS(NET, WIFI)

#include "t3/rp2/net.h"
#include "t3/core/log.h"
#include "t3/core/bin.h"
#include "t3/core/time.h"
#include "t3/sys/os.h"
#include "t3/net/wifi_scan.h"
#include "t3/net/wifi_client.h"
#include "t3/net/tcp.h"
#include "t3/net/http.h"
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/netif.h"
#include "lwip/ip.h"
#include "lwip/tcp.h"
#include "lwip/dns.h"
#include "lwip/apps/http_client.h"



void __dns_found_callback(const char *hostname, const ip_addr_t *ipaddr, void *callback_arg);
rp2_dns_callback_t callback = {0};



//======== INIT ========//
code_t rp2_net_init() {
    // TODO: make country configurable
    int err = cyw43_arch_init();
    // int err = cyw43_arch_init_with_country(CYW43_COUNTRY_SPAIN);

    if (err) {
        return error(CODE_ERROR, "cyw43 failed to initialise with err: %i", err);
    }

    cyw43_arch_enable_sta_mode();

    dns_init();

    debug("cyw43_arch initialized");
    
    return CODE_SUCCESS;
}

code_t rp2_net_deinit() {
    cyw43_arch_deinit();
    return CODE_SUCCESS;
}




//======== WIFI_SCANNER ========//
static void(*__on_scan_result_callback)(wifi_ap_scanner_t *scanner, wifi_access_point_t result) = NULL;
static void(*__on_scan_finished_callback)(wifi_ap_scanner_t *scanner) = NULL;

static int __on_wifi_scan_result(void *env, const cyw43_ev_scan_result_t *result) {
    wifi_ap_scanner_t *scanner = env;

    if (scanner->state != WIFI_SCAN_STATE_SCANNING) {
        // likely in stop_requested state
        return ERR_ABRT;
    }

    if (__on_scan_result_callback == NULL) {
        error(CODE_INVALID_STATE, "no scan result callback set");
        hal_wifi_ap_scanner_stop(scanner);
        return ERR_ABRT;
    }
    
    // TODO: is it safe not to put the result on the heap? it's expected to be used immediately?
    wifi_access_point_t scan_result = {
        .rssi = result->rssi,
        .channel = result->channel,
        .auth_caps = result->auth_mode,
        .ssid = strl(strclone(result->ssid), result->ssid_len),
    };
    memcpy(scan_result.bssid, result->bssid, 6);

    __on_scan_result_callback(scanner, scan_result);

    return ERR_OK;
}

static void __on_scan_finished(wifi_ap_scanner_t *scanner) {
    __on_scan_result_callback = NULL;
    scanner->state = WIFI_SCAN_STATE_IDLE;

    if (__on_scan_finished_callback != NULL) {
        __on_scan_finished_callback(scanner);
        __on_scan_finished_callback = NULL;
    }
}

/*
 * Auth mode                 | Meaning
 * --------------------------|--------
 * CYW43_AUTH_OPEN           | Use an open access point with no authorisation required
 * CYW43_AUTH_WPA_TKIP_PSK   | Use WPA authorisation
 * CYW43_AUTH_WPA2_AES_PSK   | Use WPA2 (preferred)
 * CYW43_AUTH_WPA2_MIXED_PSK | Use WPA2/WPA mixed (currently treated the same as \ref CYW43_AUTH_WPA2_AES_PSK)
 *
*/
static unsigned __get_auth_mode(wifi_auth_caps_t auth_caps) {
    if (auth_caps |= WIFI_AUTH_CAPS_WPA2) {
        return CYW43_AUTH_WPA2_AES_PSK;
    } else if (auth_caps |= WIFI_AUTH_CAPS_WPA) {
        return CYW43_AUTH_WPA_TKIP_PSK;
    } else if (auth_caps |= WIFI_AUTH_CAPS_WEP_PSK) {
        return CYW43_AUTH_WPA2_MIXED_PSK; // TODO: not sure if this is correct
    } else if (auth_caps |= WIFI_AUTH_CAPS_OPEN) {
        return CYW43_AUTH_OPEN;
    } else {
        error(CODE_UNIMPLEMENTED, "unsupported auth_caps: %d", auth_caps);
        return -1;
    }
}

code_t hal_wifi_ap_scanner_init(wifi_ap_scanner_t *scanner) {
    scanner->impl = &cyw43_state;

#if PICO_CYW43_ARCH_POLL
    scanner->config.update_mode = WIFI_UPDATE_MODE_POLL;
#else
    scanner->config.update_mode = WIFI_UPDATE_MODE_IRQ;
#endif
    return CODE_SUCCESS;
}

code_t hal_wifi_ap_scanner_start(wifi_ap_scanner_t *scanner, 
    void(*on_scan_result)(wifi_ap_scanner_t *scanner, wifi_access_point_t result),
    void(*on_scan_finished)(wifi_ap_scanner_t *scanner)) {
    hal_wifi_ap_scanner_update(scanner);
    
    if (scanner->state == WIFI_SCAN_STATE_IDLE || scanner->state == WIFI_SCAN_STATE_START_REQUESTED) {
        __on_scan_result_callback = on_scan_result;
        __on_scan_finished_callback = on_scan_finished;

        cyw43_wifi_scan_options_t scan_options = {0};
        scan_options.scan_type = scanner->config.scan_type;
        scan_options.ssid_len = scanner->config.ssid.len;
        memcpy(scan_options.ssid, scanner->config.ssid.text, scanner->config.ssid.len);

        int err = cyw43_wifi_scan(&cyw43_state, &scan_options, scanner, &__on_wifi_scan_result);
        if (err == 0) {
            scanner->state = WIFI_SCAN_STATE_SCANNING;
            return CODE_SUCCESS;
        } else {
            scanner->state = WIFI_SCAN_STATE_IDLE;
            __on_scan_result_callback = NULL;
            __on_scan_finished_callback = NULL;
            return error(CODE_ERROR, "failed to start scan with err: %i", err);
        }
    } else {
        return error(CODE_INVALID_STATE, "scanner must be in idle state to start, state=%i", scanner->state);
    }
}

code_t hal_wifi_ap_scanner_update(wifi_ap_scanner_t *scanner) {
    if (scanner == NULL) {
        return error(CODE_NULL_REF, "scanner is NULL");
    }

    bool was_scan_in_progress = scanner->state == WIFI_SCAN_STATE_SCANNING;

    if (scanner->config.update_mode == WIFI_UPDATE_MODE_POLL) {
        cyw43_arch_poll();
        // you can poll as often as you like, however if you have nothing else to do you can
        // choose to sleep until either a specified time, or cyw43_arch_poll() has work to do:
        // cyw43_arch_wait_for_work_until(scan_time);
    }

    bool is_scan_in_progress = cyw43_wifi_scan_active(&cyw43_state);

    if (was_scan_in_progress && !is_scan_in_progress) {
        __on_scan_finished(scanner);
    } else if (is_scan_in_progress && !was_scan_in_progress && scanner->state != WIFI_SCAN_STATE_STOP_REQUESTED) {
        scanner->state = WIFI_SCAN_STATE_SCANNING;
        return error(CODE_INVALID_STATE, "wifi scan started without hal_wifi_ap_scanner_start");
    }

    if (scanner->state == WIFI_SCAN_STATE_STOP_REQUESTED && !is_scan_in_progress) {
        // in case we get into this state it will prevent a new scan from ever starting
        scanner->state = WIFI_SCAN_STATE_IDLE;
    }
    
    return CODE_SUCCESS;
}

code_t hal_wifi_ap_scanner_stop(wifi_ap_scanner_t *scanner) {
    // not sure if explicit cancelation is possible?

    // cannot null out callback until scan is hw complete or will throw hard_fault
    // see /home/tye/src/pico/pico-sdk/lib/cyw43-driver/src/cyw43_ctrl.c:342
    // canceling a scan is not implemented in cyw43 driver
    bool is_scan_in_progress = cyw43_wifi_scan_active(&cyw43_state);

    if (is_scan_in_progress) {
        scanner->state = WIFI_SCAN_STATE_STOP_REQUESTED;
        __on_scan_result_callback = NULL;
        // TODO: should we call finished_callback? or add an canceled_callback?
        __on_scan_finished_callback = NULL;
    } else {
        return error(CODE_INVALID_STATE, "wifi scan not in progress");
    }

    return CODE_SUCCESS;
}




//======== WIFI_CLIENT ========//
code_t hal_wifi_client_init(wifi_client_t *client) {
    // TODO: any hw init do we need here?
    return CODE_SUCCESS;
}

code_t hal_wifi_client_update(wifi_client_t *client) {
    // TODO: check ap/remote and see if still connected?
    return CODE_SUCCESS;
}

code_t hal_wifi_client_join_ap(wifi_client_t *client, wifi_access_point_t *ap, str_t *pwd) {
    client->state = WIFI_CLIENT_STATE_CONNECTING;

    // cyw43_arch_lwip_begin();
    int err = cyw43_arch_wifi_connect_timeout_ms(ap->ssid.text, pwd->text, 
        __get_auth_mode(ap->auth_caps), from_ticks(client->config.connect_timeout, TIME_PREC_MS));
    // cyw43_arch_lwip_end();
    
    if (err) {
        client->state = WIFI_CLIENT_STATE_DISCONNECTED;
        printf("failed to connect to ssid=%s with err=%i", ap->ssid.text, err);
        event_emit(&client->on_failure, client, &err);
        return CODE_ERROR;
    } else {
        client->ap = mem->alloc(sizeof(wifi_access_point_t));
        *client->ap = *ap;

        client->state = WIFI_CLIENT_STATE_CONNECTED;

        event_emit(&client->on_connected, client, NULL);
        
        return CODE_SUCCESS;
    }
}

code_t hal_wifi_client_join(wifi_client_t *client, str_t *ssid, str_t *pwd, wifi_auth_caps_t auth_caps) {
    wifi_access_point_t *ap = mem->alloc(sizeof(wifi_access_point_t));
    ap->auth_caps = auth_caps;
    ap->ssid = *ssid;
    ap->rssi = 0; // TODO: how to get this?
    ap->channel = 0; // TODO: how to get this?
    ap->bssid;
    memset(ap->bssid, 0, 6);

    return hal_wifi_client_join_ap(client, ap, pwd);
}




//======== TCP_CONN ========//
static err_t __tcp_conn_close(tcp_conn_t *conn) {
    conn->state = TCP_CONN_STATE_DISCONNECTING;
    err_t err = ERR_OK;
    if (conn->impl != NULL) {
        tcp_arg(conn->impl, NULL);
        tcp_poll(conn->impl, NULL, 0);
        tcp_sent(conn->impl, NULL);
        tcp_recv(conn->impl, NULL);
        tcp_err(conn->impl, NULL);
        err = tcp_close(conn->impl);
        if (err != ERR_OK) {
            error(CODE_ERROR, "failed to close tcp connection with err: %d, calling abort", err);
            tcp_abort(conn->impl);
            err = ERR_ABRT;
        }
        conn->impl = NULL;
    } else {
        error(CODE_INVALID_STATE, "tcp connection impl is NULL");
    }
    conn->state = TCP_CONN_STATE_DISCONNECTED;
    return err;
}

static void __tcp_conn_err(void *arg, err_t err) {
    tcp_conn_t *conn = (tcp_conn_t*)arg;
    event_emit(&conn->on_error, conn, &err);
}

static err_t __tcp_conn_poll(void *arg, struct tcp_pcb *tpcb) {
    tcp_conn_t *conn = (tcp_conn_t*)arg;
    event_emit(&conn->on_polled, conn, NULL);
    return ERR_OK; // TODO: anything we need to do here? is this a keep-alive ping or something?
}

static err_t __tcp_conn_sent(void *arg, struct tcp_pcb *tpcb, u16_t len) {
    tcp_conn_t *conn = (tcp_conn_t*)arg;
    debug("tcp_conn_sent %u", len);

    event_emit(&conn->on_sent, conn, &len);

    return ERR_OK;
}

static err_t __tcp_conn_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    tcp_conn_t *conn = (tcp_conn_t*)arg;

    if (!p) {
        warn("received null buffer with err: %d", err);
        return err;
    }

    cyw43_arch_lwip_check();
    if (p->tot_len > 0) {
        debug("recv %d err %d\n", p->tot_len, err);
        
        ring_buffer_t *rbuf = conn->stream.input;

        // TODO: should we receive this in chunks or all together?
        
        for (struct pbuf *q = p; q != NULL; q = q->next) {
            ring_buffer_write(rbuf, q->payload, q->len);
            // event_emit(&conn->on_received, conn, &conn->stream);
            // tcp_recved(tpcb, q->len);
        }
        
        // Receive the buffer
        // const uint16_t buffer_left = TCP_BUF_SIZE - conn->buffer_len;
        // conn->buffer_len += pbuf_copy_partial(p, conn->buffer + conn->buffer_len,
        //                                        p->tot_len > buffer_left ? buffer_left : p->tot_len, 0);

        event_emit(&conn->on_received, conn, &conn->stream);

        tcp_recved(tpcb, p->tot_len);
    } else {
        warn("received empty buffer with err: %d", err);
    }
    pbuf_free(p);


    return ERR_OK;
}

static err_t __tcp_conn_connected(void *arg, struct tcp_pcb *tpcb, err_t err) {
    tcp_conn_t *conn = (tcp_conn_t*)arg;
    if (err != ERR_OK) {
        printf("connect to %s:%u failed with err: %d", conn->ip_or_hostname, conn->remote_port, err);
        err = __tcp_conn_close(arg);
        return err;
    } else {
        debug("connected to %s:%u!", conn->ip_or_hostname.text, conn->remote_port);
        conn->state = TCP_CONN_STATE_CONNECTED;

        event_emit(&conn->on_connected, conn, NULL);

        return ERR_OK;
    }
}

code_t hal_tcp_conn_send(tcp_conn_t *conn, void *buf, len_t len) {
    if (conn->impl == NULL) {
        return error(CODE_INVALID_STATE, "tcp connection impl is NULL");
    }

    err_t err = tcp_write(conn->impl, buf, len, TCP_WRITE_FLAG_COPY);
    if (err != ERR_OK) {
        return error(CODE_ERROR, "failed to write data %d", err);
    }

    return CODE_SUCCESS;
}

code_t hal_tcp_conn_connect(tcp_conn_t *conn) {
    ip_addr_t ip_addr;
    err_t err;
    

    if (conn->remote_addr == IP_ADDR_EMPTY) {
        if (ip4addr_aton(conn->ip_or_hostname.text, &ip_addr)) {
            conn->remote_addr = ip_addr.addr;
        } else {
            err = dns_gethostbyname(conn->ip_or_hostname.text, &ip_addr, __dns_found_callback, conn);
            if (err != ERR_OK) {
                return error(CODE_ERROR, "failed to parse ip address or resolve hostname: %s", conn->ip_or_hostname.text);
            } else {
                return CODE_SUCCESS;
            }
        }
    } else {
        ip_addr.addr = conn->remote_addr;
    }

    struct tcp_pcb *ctrl = tcp_new_ip_type(IP_GET_TYPE(&ip_addr));
    if (!ctrl) {
        return error(CODE_ERROR, "failed to create tcp_pcb");
    }

    tcp_conn_set_state(conn, TCP_CONN_STATE_CONNECTING);

    conn->impl = ctrl;

    tcp_arg(ctrl, conn);
    tcp_poll(ctrl, __tcp_conn_poll, TCP_POLL_TIME_S * 2);
    tcp_sent(ctrl, __tcp_conn_sent);
    tcp_recv(ctrl, __tcp_conn_recv);
    tcp_err(ctrl, __tcp_conn_err);

    // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
    // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
    // these calls are a no-op and can be omitted, but it is a good practice to use them in
    // case you switch the cyw43_arch type later.
    cyw43_arch_lwip_begin();
    err = tcp_connect(ctrl, &ip_addr, conn->remote_port, __tcp_conn_connected);
    cyw43_arch_lwip_end();

    if (err == ERR_OK) {
        conn->local_addr = ctrl->local_ip.addr;
        conn->local_port = ctrl->local_port;
        debug("tcp_conn connecting to %s:%u, tcp_state=%i", ip4addr_ntoa(&ip_addr), conn->remote_port, ctrl->state);
        return CODE_SUCCESS;
    } else {
        tcp_conn_set_state(conn, TCP_CONN_STATE_DISCONNECTED);
        return error(CODE_ERROR, "tcp_conn failed to connect to %s:%u with err: %d", conn->ip_or_hostname.text, conn->remote_port, err);
    }
}

code_t hal_tcp_conn_disconnect(tcp_conn_t *conn) {
    if (conn->impl == NULL) {
        return error(CODE_INVALID_STATE, "tcp connection impl is NULL");
    }
    
    return __tcp_conn_close(conn);
}

code_t hal_tcp_conn_update(tcp_conn_t *conn) {
    if (conn == NULL || conn->impl == NULL) {
        return error(CODE_INVALID_STATE, "tcp connection impl is NULL");
    }

    struct tcp_pcb *ctrl = conn->impl;

    if (ctrl->state == CLOSED) {
        if (conn->state == TCP_CONN_STATE_CONNECTED || TCP_CONN_STATE_CONNECTING) {
            tcp_conn_set_state(conn, TCP_CONN_STATE_DISCONNECTED);
            return error(CODE_ERROR, "tcp connection closed unexpectedly");
        } else if (conn->state == TCP_CONN_STATE_DISCONNECTING) {
            debug("tcp_conn disconnected");
            tcp_conn_set_state(conn, TCP_CONN_STATE_DISCONNECTED);
        }
    } else if (ctrl->state == ESTABLISHED) {
        if (conn->state == TCP_CONN_STATE_CONNECTING) {
            tcp_conn_set_state(conn, TCP_CONN_STATE_CONNECTED);
            debug("tcp_conn connected");
            event_emit(&conn->on_connected, conn, NULL);
        }
    } else if (ctrl->state > CLOSED && conn->state == TCP_CONN_STATE_DISCONNECTED) {
        tcp_conn_set_state(conn, TCP_CONN_STATE_CONNECTING);
    } else if (conn->state == TCP_CONN_STATE_CONNECTING) {
        time_base_t elapsed_ms = from_ticks(stopwatch_ticks_elapsed(&sys.clk, conn->state_time), TIME_PREC_MS);
        if (elapsed_ms > conn->config.connect_timeout_ms) {
            tcp_abort(ctrl);
            tcp_conn_set_state(conn, TCP_CONN_STATE_DISCONNECTED);
            return error(CODE_TIMEOUT, "tcp connection connect timeout");
        }
    } else {
        // any way to manually push tcp state along??
    }

    return CODE_SUCCESS;
}




//======== HTTP_CLIENT ========//
static http_req_err_t __get_http_error(httpc_result_t httpc_result) {
    // TODO: translate this into os specific enum (currently it matches 1:1)
    return (http_req_err_t)httpc_result;
}

static void __on_http_result(void *arg, httpc_result_t httpc_result, u32_t rx_content_len, u32_t srv_res, err_t err) {
    debug("http_result %d %d %d %d", httpc_result, rx_content_len, srv_res, err);
    
    http_client_t *client = arg;
    client->rsp.status_code = srv_res;
    client->req.error = __get_http_error(httpc_result);
    client->req.state = HTTP_REQ_STATE_COMPLETED;

    if (!http_is_complete(&client->rsp.content)) {
        warn("rx content-len %d does not match header content-len %d", rx_content_len, http_get_content_len(&client->rsp.content));
    }

    if (err != ERR_OK) {
        error(CODE_ERROR, "http_client_result non-success err: %d", err);
    }

    if (client->req.error != HTTP_REQ_ERR_NONE) {
        error(CODE_ERROR, "http_client_result non-success httpc_result: %d", client->req.error);
    }

    rp2_http_client_t *impl = client->impl;
    if (impl->settings.headers != NULL) {
        info("freeing headers %p", impl->settings.headers);
        try_free(impl->settings.headers);
        impl->settings.headers = NULL;
    }
    impl->pending_events |= HTTP_EVENT_REQ_COMPLETED;
    event_emit(&client->on_req_completed, client, &client->req);
}

static err_t __on_http_content(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    http_client_t *client = arg;
    client->req.state = HTTP_REQ_STATE_CONTENT_RECEIVING;

    for (struct pbuf *q = p; q != NULL; q = q->next) {
        http_rsp_receive_content(&client->rsp, q->payload, q->len);
    }

    if (http_is_complete(&client->rsp.content)) {
        rp2_http_client_t *impl = client->impl;
        impl->pending_events |= HTTP_EVENT_CONTENT_RECEIVED;
        debug("http_content_done %d");
        event_emit(&client->on_content_received, client, &client->req.content);
    } else {
        warn("http_content_partial");
    }

    // pbuf_free(p);

    return ERR_OK;
}

static err_t __on_http_headers(httpc_state_t *connection, void *arg, struct pbuf *hdr, u16_t hdr_len, u32_t content_len) {
    // debug("http_headers_done %d %d", hdr_len, content_len);

    http_client_t *client = arg;
    client->req.state = HTTP_REQ_STATE_HEADERS_RECEIVED;
    http_rsp_init_content(&client->rsp, content_len);

    char hdr_str[hdr_len];

    len_t len = 0;

    for (struct pbuf *q = hdr; q != NULL; q = q->next) {
        memcpy(((void*)hdr_str) + len, q->payload, q->len);
        len += q->len;
    }

    if (len < hdr_len) {
        warn("did not receive full headers, hdr_len=%d, copied=%d", hdr_len, len);
    }

    http_headers_parse(&client->rsp.headers, hdr_str);

    // pbuf_free(hdr);

    rp2_http_client_t *impl = client->impl;
    impl->pending_events |= HTTP_EVENT_HEADERS_RECEIVED;
    event_emit(&client->on_headers_received, client, &client->rsp.headers);

    return ERR_OK;
}

code_t hal_http_client_init(http_client_t *client) {
    rp2_http_client_t *rp2_client = mem->alloc(sizeof(rp2_http_client_t));
    rp2_client->settings.use_proxy = false;
    rp2_client->settings.proxy_port = 0;
    rp2_client->settings.headers = NULL;
    rp2_client->settings.result_fn = __on_http_result;
    rp2_client->settings.headers_done_fn = __on_http_headers;
#if LWIP_ALTCP
    rp2_client->settings.altcp_allocator = NULL;
#endif

    rp2_client->connection = NULL;
    rp2_client->pending_events = 0;

    client->impl = rp2_client;

    return CODE_SUCCESS;
}

static code_t __http_client_get(http_client_t *client) {
    ip_addr_t ip_addr = { .addr = client->req.url.ip4_addr };
    rp2_http_client_t *impl = client->impl;
    impl->pending_events = 0;

    impl->settings.headers = http_headers_print(&client->req.headers);

    cyw43_arch_lwip_begin();
    err_t err = httpc_get_file(&ip_addr, client->req.url.port, client->req.url.path, 
        &impl->settings, __on_http_content, client, &impl->connection);
    cyw43_arch_lwip_end();

    static char url[256];
    url_print(client->req.url, url);

    if (err == ERR_OK) {
        client->req.state = HTTP_REQ_STATE_SENT;
        
        debug("http_client GET %s", url);
        return CODE_SUCCESS;
    } else {
        client->req.state = HTTP_REQ_STATE_UNSENT;
        return error(CODE_ERROR, "http_client failed to connect to %s with err: %d", url, err);
    }
}

code_t hal_http_client_send(http_client_t *client) {
    ip_addr_t ip_addr;
    err_t err;
    rp2_http_client_t *impl = client->impl;

    if (client->req.method == HTTP_REQ_METHOD_GET) {
        // get, post, etc.
    }
    
    // TODO: move dns code to t3/net lib
    if (client->req.url.ip4_addr == IP_ADDR_EMPTY) {
        if (ip4addr_aton(client->req.url.host, &ip_addr)) {
            client->req.url.ip4_addr = ip_addr.addr;
        } else {
            callback.type = DNS_CALLBACK_HTTP_GET;
            callback.args = client;
            client->req.state = HTTP_REQ_STATE_RESOLVING;
            cyw43_arch_lwip_begin();
            err = dns_gethostbyname(client->req.url.host, &ip_addr, __dns_found_callback, &callback);
            cyw43_arch_lwip_end();
            if (err != ERR_OK) {
                return error(CODE_ERROR, "http_client failed to parse ip address or resolve hostname: %s", client->req.url.host);
            } else {
                return CODE_SUCCESS;
            }
        }
    } else {
        ip_addr.addr = client->req.url.ip4_addr;
    }

    return __http_client_get(client);
}

code_t hal_http_client_update(http_client_t *client) {
    // rp2_http_client_t *impl = client->impl;
    // if (impl->pending_events & HTTP_EVENT_REQ_COMPLETED) {
    //     event_emit(&client->on_req_completed, client, &client->req);
    //     impl->pending_events &= ~HTTP_EVENT_REQ_COMPLETED;
    // }

    // if (impl->pending_events & HTTP_EVENT_HEADERS_RECEIVED) {
    //     event_emit(&client->on_headers_received, client, &client->req.headers);
    //     impl->pending_events &= ~HTTP_EVENT_HEADERS_RECEIVED;
    // }

    // if (impl->pending_events & HTTP_EVENT_CONTENT_RECEIVED) {
    //     event_emit(&client->on_content_received, client, &client->req.content);
    //     impl->pending_events &= ~HTTP_EVENT_CONTENT_RECEIVED;
    // }

    return CODE_SUCCESS;
}




//======== DNS ========//
// TODO: create light dns client struct to hold current request etc.
void __dns_found_callback(const char *hostname, const ip_addr_t *ipaddr, void *callback_arg) {
    debug("dns found callback name=%s, ip_addr=%d", hostname, ipaddr->addr);

    rp2_dns_callback_t *callback = callback_arg;

    if (callback->type == DNS_CALLBACK_TCP_CONN) {
        tcp_conn_t *conn = callback->args;
        conn->remote_addr = ipaddr->addr;
        callback->args = NULL;
        hal_tcp_conn_connect(conn);
    } else if (callback->type == DNS_CALLBACK_HTTP_GET) {
        http_client_t *client = callback->args;
        client->req.url.ip4_addr = ipaddr->addr;
        callback->args = NULL;
        __http_client_get(client);
    }
}

#endif // NET_WIFI