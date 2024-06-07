#include "t3/rp2/net.h"
#include "t3/log.h"
#include "t3/time.h"
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"



code_t rp2_net_init() {
    // TODO: make country configurable
    int err = cyw43_arch_init();
    // int err = cyw43_arch_init_with_country(CYW43_COUNTRY_SPAIN);

    if (err) {
        return error(CODE_ERROR, "cyw43 failed to initialise with err: %i", err);
    }

    cyw43_arch_enable_sta_mode();

    debug("cyw43_arch initialized");
    
    return CODE_SUCCESS;
}

code_t rp2_net_deinit() {
    cyw43_arch_deinit();
    return CODE_SUCCESS;
}


static void(*__on_scan_result_callback)(wifi_scanner_t *scanner, wifi_access_point_t result) = NULL;
static void(*__on_scan_finished_callback)(wifi_scanner_t *scanner) = NULL;

static int __on_wifi_scan_result(void *env, const cyw43_ev_scan_result_t *result) {
    wifi_scanner_t *scanner = env;

    if (scanner->state != WIFI_SCAN_STATE_SCANNING) {
        // likely in stop_requested state
        return -1;
    }

    if (__on_scan_result_callback == NULL) {
        error(CODE_INVALID_STATE, "no scan result callback set");
        hal_wifi_scanner_stop(scanner);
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
}

static void __on_scan_finished(wifi_scanner_t *scanner) {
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

code_t hal_wifi_scanner_init(wifi_scanner_t *scanner) {
    scanner->impl = &cyw43_state;

#if PICO_CYW43_ARCH_POLL
    scanner->config.update_mode = WIFI_UPDATE_MODE_POLL;
#else
    scanner->config.update_mode = WIFI_UPDATE_MODE_IRQ;
#endif
    return CODE_SUCCESS;
}

code_t hal_wifi_scanner_start(wifi_scanner_t *scanner, 
    void(*on_scan_result)(wifi_scanner_t *scanner, wifi_access_point_t result),
    void(*on_scan_finished)(wifi_scanner_t *scanner)) {
    hal_wifi_scanner_update(scanner);
    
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

code_t hal_wifi_scanner_update(wifi_scanner_t *scanner) {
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
        return error(CODE_INVALID_STATE, "wifi scan started without hal_wifi_scanner_start");
    }

    if (scanner->state == WIFI_SCAN_STATE_STOP_REQUESTED && !is_scan_in_progress) {
        // in case we get into this state it will prevent a new scan from ever starting
        scanner->state = WIFI_SCAN_STATE_IDLE;
    }
    
    return CODE_SUCCESS;
}


code_t hal_wifi_scanner_stop(wifi_scanner_t *scanner) {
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




void hal_wifi_client_init(wifi_client_t *client) {
    // TODO: any hw init do we need here?
}

code_t hal_wifi_client_update(wifi_client_t *client) {
    // TODO: check ap/remote and see if still connected?
    return CODE_SUCCESS;
}

code_t hal_wifi_client_join(wifi_client_t *client, wifi_access_point_t *ap, str_t pwd) {
    int err = cyw43_arch_wifi_connect_timeout_ms(ap->ssid.text, pwd.text, 
        __get_auth_mode(ap->auth_caps), from_ticks(client->config.connect_timeout, TIME_PREC_MS));
    
    if (err) {
        printf("failed to connect to ssid=%s with err=%i", ap->ssid.text, err);
        return CODE_ERROR;
    } else {
        client->ap = talloc(sizeof(wifi_access_point_t));
        *client->ap = *ap;
        
        return CODE_SUCCESS;
    }
}



static err_t __tcp_client_close(void *arg) {
    wifi_client_t *client = (wifi_client_t*)arg;
    err_t err = ERR_OK;
    if (client->impl != NULL) {
        tcp_arg(client->impl, NULL);
        tcp_poll(client->impl, NULL, 0);
        tcp_sent(client->impl, NULL);
        tcp_recv(client->impl, NULL);
        tcp_err(client->impl, NULL);
        err = tcp_close(client->impl);
        if (err != ERR_OK) {
            error(CODE_ERROR, "failed to close tcp connection with err: %d, calling abort", err);
            tcp_abort(client->impl);
            err = ERR_ABRT;
        }
        client->impl = NULL;
    }
    return err;
}

static err_t __tcp_result(void *arg, int status) {
    wifi_client_t *client = (wifi_client_t*)arg;
    if (status == 0) {
        debug("test success");
    } else {
        return error(CODE_ERROR, "test failed, status=%d", status);
    }
    client->complete = true;
    return __tcp_client_close(arg);
}

static void __tcp_client_err(void *arg, err_t err) {
    if (err != ERR_ABRT) {
        error(CODE_ERROR, "tcp_client_err %d", err);
        __tcp_result(arg, err);
    }
}

static err_t __tcp_client_poll(void *arg, struct tcp_pcb *tpcb) {
    debug("tcp_client_poll");
    return __tcp_result(arg, -1); // no response is an error?
}


#define TEST_ITERATIONS 10

static err_t __tcp_client_sent(void *arg, struct tcp_pcb *tpcb, u16_t len) {
    wifi_client_t *client = (wifi_client_t*)arg;
    debug("tcp_client_sent %u", len);
    client->sent_len += len;

    if (client->sent_len >= TCP_BUF_SIZE) {
        client->run_count++;
        if (client->run_count >= TEST_ITERATIONS) {
            __tcp_result(arg, 0);
            return ERR_OK;
        }

        // We should receive a new buffer from the server
        client->buffer_len = 0;
        client->sent_len = 0;
        debug("waiting for buffer from server");
    }

    return ERR_OK;
}

#if 1
static void dump_bytes(const uint8_t *bptr, uint32_t len) {
    unsigned int i = 0;

    printf("dump_bytes %d", len);
    for (i = 0; i < len;) {
        if ((i & 0x0f) == 0) {
            printf("\n");
        } else if ((i & 0x07) == 0) {
            printf(" ");
        }
        printf("%02x ", bptr[i++]);
    }
    printf("\n");
}
#define DUMP_BYTES dump_bytes
#else
#define DUMP_BYTES(A,B)
#endif

err_t __tcp_client_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    wifi_client_t *client = (wifi_client_t*)arg;
    if (!p) {
        return __tcp_result(arg, -1);
    }
    // this method is callback from lwIP, so cyw43_arch_lwip_begin is not required, however you
    // can use this method to cause an assertion in debug mode, if this method is called when
    // cyw43_arch_lwip_begin IS needed
    cyw43_arch_lwip_check();
    if (p->tot_len > 0) {
        debug("recv %d err %d\n", p->tot_len, err);
        for (struct pbuf *q = p; q != NULL; q = q->next) {
            DUMP_BYTES(q->payload, q->len);
        }
        // Receive the buffer
        const uint16_t buffer_left = TCP_BUF_SIZE - client->buffer_len;
        client->buffer_len += pbuf_copy_partial(p, client->buffer + client->buffer_len,
                                               p->tot_len > buffer_left ? buffer_left : p->tot_len, 0);
        tcp_recved(tpcb, p->tot_len);
    }
    pbuf_free(p);

    // If we have received the whole buffer, send it back to the server
    if (client->buffer_len == TCP_BUF_SIZE) {
        debug("Writing %d bytes to server\n", client->buffer_len);
        err_t err = tcp_write(tpcb, client->buffer, client->buffer_len, TCP_WRITE_FLAG_COPY);
        if (err != ERR_OK) {
            debug("Failed to write data %d\n", err);
            return __tcp_result(arg, -1);
        }
    }
    return ERR_OK;
}

static err_t __tcp_client_connected(void *arg, struct tcp_pcb *tpcb, err_t err) {
    wifi_client_t *client = (wifi_client_t*)arg;
    if (err != ERR_OK) {
        printf("connect failed %d", err);
        return __tcp_result(arg, err);
    }
    client->connected = true;
    debug("waiting for buffer from server");
    return ERR_OK;
}

code_t hal_wifi_client_connect(wifi_client_t *client, str_t ip_or_hostname, unsigned port) {
    ip_addr_t ip_addr;

    if (ip4addr_aton(ip_or_hostname.text, &ip_addr)) {
        return error(CODE_PARSE_FAIL, "failed to parse ip address: %s", ip_or_hostname.text);
    } else {
        client->remote_addr = ip_addr.addr;
        client->remote_port = port;
        debug("connecting to ip %s port %u\n", ip4addr_ntoa(&ip_addr), client->remote_port);
        struct tcp_pcb *ctrl = tcp_new_ip_type(IP_GET_TYPE(&ip_addr));
        if (!ctrl) {
            return error(CODE_ERROR, "failed to create tcp_pcb");
        }

        client->impl = ctrl;

        tcp_arg(ctrl, client);
        tcp_poll(ctrl, __tcp_client_poll, TCP_POLL_TIME_S * 2);
        tcp_sent(ctrl, __tcp_client_sent);
        tcp_recv(ctrl, __tcp_client_recv);
        tcp_err(ctrl, __tcp_client_err);

        client->buffer_len = 0;

        // cyw43_arch_lwip_begin/end should be used around calls into lwIP to ensure correct locking.
        // You can omit them if you are in a callback from lwIP. Note that when using pico_cyw_arch_poll
        // these calls are a no-op and can be omitted, but it is a good practice to use them in
        // case you switch the cyw43_arch type later.
        cyw43_arch_lwip_begin();
        err_t err = tcp_connect(ctrl, &ip_addr, client->remote_port, __tcp_client_connected);
        cyw43_arch_lwip_end();

        return err == ERR_OK;
    }
}