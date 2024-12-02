#include "t3/modules/tests/wifi/module.h"


#if TEST_ENABLE_HTTP_CLIENT

static http_client_t __http_client;
len_t __mem_available_prev = 0;


//======== HTTP_CLIENT ========//
static void __make_http_req(void *state) {
    code_t result = CODE_UNHANDLED;
    __mem_available_prev = mem_available();
    if (__http_client.req.url.host == NULL) { // TODO: url_is_empty()
        result = http_client_get(&__http_client, WIFI_TEST_SRV_URL);
    } else {
        http_client_reset(&__http_client, false);
        result = http_client_send(&__http_client);
    }

    if (FAILURE) {
        error(CODE_ERROR, "failed to make http request: %i, retrying in 5 seconds...", result);
        // os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    }
}

static void *__on_http_headers_received(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    http_header_t *header = args;
    debug("__on_http_headers_received name=%s, value=%s", header->name, header->value);
    return NULL;
}

static void *__on_http_content_received(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    ibuf_t content = {0};
    len_t len = __http_client.rsp.content.read_to_end(&__http_client.rsp.content, &content);
    debug("http request completed. read %d bytes of content:\n%s", len, content.buf);
    mem->free(content.buf);
    len_t content_len = http_get_content_len(&client->rsp.content);
    debug("__on_http_content_received content_len=%d", content_len);
    if (len != content_len) {
        error(CODE_VALIDATION_FAILURE, "response content_len %d does not match stream content len %d");
    }
    return NULL;
}

static void *__on_http_req_completed(event_t *event, void *sender, void *args, void *state) {
    http_client_t *client = sender;
    debug("__on_http_req_completed response_code=%d, err=%d", client->rsp.status_code, client->req.error);
    http_client_end_req(&__http_client, true);

    len_t available = mem_available();
    if (available != __mem_available_prev) {
        info("__on_http_req_completed: mem available changed by %d from %d to %d", 
        __mem_available_prev - available, __mem_available_prev, available);
    }
    __mem_available_prev = available;
    
    os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    return NULL;
}

void start_http_client_test() {
    __mem_available_prev = mem_available();
    __make_http_req(&__http_client);
}

void init_http_client_test() {
    http_client_init(&__http_client, true);
    http_headers_set(&__http_client.req.headers, "Authorization", "Bearer "HA_API_TOKEN);
    http_headers_set(&__http_client.req.headers, "Content-Type", "application/json");
    event_subscribe(&__http_client.on_headers_received, __on_http_headers_received, NULL);
    event_subscribe(&__http_client.on_content_received, __on_http_content_received, NULL);
    event_subscribe(&__http_client.on_req_completed, __on_http_req_completed, NULL);
}

void update_http_client_test() {
    if (__http_client.req.state > HTTP_REQ_STATE_UNSENT) {
        http_client_update(&__http_client);
    }
}

#endif
