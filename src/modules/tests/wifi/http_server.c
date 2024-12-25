#include "t3/modules/tests/wifi/module.h"
#include "t3/net/http.h"
#include "t3/core/log.h"
#include "t3/core/log.h"
#include "t3/json.h"


#if TEST_ENABLE_HTTP_SERVER

static http_server_t __http_server;

static void __http_server_on_client_connect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_connect");
}

static void __http_server_on_client_disconnect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_disconnect");
}

const char *HTML_RSP_PAGE_ROOT = "<html><body><h1>Hello, World!</h1></body></html>";

static void __http_server_req_time(http_server_t *server, http_conn_t *client, void *context) {
    debug("http server req: GET /time");
    
    client->rsp.base.content_type = HTTP_CONTENT_TYPE_JSON_UTF8;
    client->rsp.content_charset = HTTP_CHARSET_UTF8;
    json_t json;
    str_builder_t sb;
    sb_init(&sb, &client->rsp.base.content);
    text_store_t text_store = TEXT_STORE_STR_BUILDER(&sb, false);
    json_cfg_t json_cfg = JSON_CFG_DEF();
    json_cfg.text_store = &text_store;
    json_init(&json, &json_cfg);
    
    json_append_member(&json.root, "time", json_mknumber(&json, sys.clk.cur_frame));
    json_append_member(&json.root, "ticks", json_mknumber(&json, sys.clk.ticks));
    // json_append_member(&json.root, "elapsed", json_mknumber(&json, sys.clk.total_elapsed));

    // json_node_t *client_node = json_mkobject(&json);
    // json_append_member(client_node, "ip_addr", json_mkstring(&json, ip_addr_print(&client->base.remote_addr)));
    // json_append_member(client_node, "req_path", json_mkstring(&json, client->req.url.path));
    // json_append_member(&json.root, "client", client_node);
    
    json_encode(&json);
    // stream_write_strf(&client->rsp.base.content, true, "{\"time\": \"%li\"}");
}

static void *__http_server_on_req(event_t *event, void *sender, void *args, void *state) {
    http_server_t *server = sender;
    http_conn_t *client = args;
    http_req_t *req = &client->req;
    http_rsp_t *rsp = &client->rsp;

    debug("__http_server_on_req, content_len=%li", req->base.content_len);
    
    if (req->base.content_len > 0) {
        len_t tx = 0;
        try(stream_transfer_all(&client->req.base.content, def_log_stream(), &tx));

        if (tx == 0) {
            error(CODE_STREAM_NOT_READABLE, "failed to write request content to log stream");
        }
    } else {
        debug("request has no content");
    }

    const char *html = NULL;

    if (strempty(req->url.path)) {
        error(CODE_INVALID_ARGS, "request path is empty");
        // TODO: what should we do here? should the server guard against this?
        // or is this a possible case the user needs to handle?
        req->url.path = HTTP_URL_PATH_ROOT;
        // rsp->status_code = HTTP_RSP_STATUS_CODE_BAD_REQUEST;
    }

    if (strncmp(req->url.path, "/", HTTP_URL_MAX_LEN) == 0) {
        debug("requested root path: %s", req->url.path);
        rsp->base.content_type = HTTP_CONTENT_TYPE_HTML;
        rsp->status_code = HTTP_RSP_CODE_200_OK;
        html = HTML_RSP_PAGE_ROOT;
    } else {
        debug("request path: %s not found", req->url.path);
        rsp->status_code = HTTP_RSP_CODE_404_NOT_FOUND;
    }
    
    if (rsp->status_code == HTTP_RSP_CODE_200_OK) {
        if (html != NULL) {
            // http_headers_set(&rsp->base.headers, HTTP_HEADER_CONTENT_TYPE, HTTP_CONTENT_TYPE_HTML);

            http_init_content(&rsp->base, strlen(html), true);
            stream_write_str(&rsp->base.content, html, true);

            // if (rsp->base.content.can_seek(&rsp->base.content, STREAM_CHANNEL_WRITE)) {
            //     stream_write_str(&rsp->base.content, html, true);
            //     // http_headers_set(&rsp->base.headers, HTTP_HEADER_CONTENT_LENGTH, 
            //     //     itoa(rsp->base.content.get_len(&rsp->base.content, STREAM_CHANNEL_WRITE), i_str, 10));        
            //     rsp->base.content.seek(&rsp->base.content, STREAM_CHANNEL_WRITE, 0, NULL);
            // } else {
            //     // http_headers_set(&rsp->base.headers, HTTP_HEADER_CONTENT_LENGTH, 
            //     //     itoa(strlen(html), i_str, 10));        
            //     stream_write_str(&rsp->base.content, html, true);
            // }
        }
    }

    return NULL;
}

static void *__http_server_on_error(event_t *event, void *sender, void *args, void *state) {
    http_server_failure_t *failure = args;
    warn("http server error occured. code=%i, event=%i, reason=%i", failure->error_code, failure->event_type, failure->reason);

    return NULL;
}

static void *__http_server_on_startup(event_t *event, void *sender, void *args, void *state) {
    info("http server on_startup, registering url handlers");
    
    http_server_reg_route(&__http_server, HTTP_REQ_METHOD_GET, "/time", __http_server_req_time, NULL);
    return NULL;
}


void init_http_server_test() {
    // TODO: decide if we're using events/handlers or config callbacks for server events...
    http_server_config_t config = HTTP_SERVER_CONFIG_DEF();
    config.on_client_connect = __http_server_on_client_connect;
    config.on_client_disconnect = __http_server_on_client_disconnect;
    
    if_try(http_server_init(&__http_server, &wifi_client.ip_binding, &config)) {
        event_subscribe(&__http_server.on_request, __http_server_on_req, &__http_server);
        event_subscribe(&__http_server.on_error, __http_server_on_error, &__http_server);
        event_subscribe(&__http_server.on_startup, __http_server_on_startup, &__http_server);
    }
}

void start_http_server_test() {
    if (__http_server.state == HTTP_SERVER_STATE_STOPPED) {
        try(http_server_start(&__http_server));
    } else {
        info("http server already started");
    }
}

void update_http_server_test() {
    if (__http_server.state >= HTTP_SERVER_STATE_STARTING) {
        http_server_update(&__http_server);
    }
}

code_t stop_http_server_test() {
    if (__http_server.state > HTTP_SERVER_STATE_STOPPED && __http_server.state < HTTP_SERVER_STATE_STOPPING) {
        return try(http_server_stop(&__http_server));
    } else {
        info("http server is not running");
        return CODE_UNHANDLED;
    }
}

code_t dispose_http_server_test() {
    if (__http_server.state == HTTP_SERVER_STATE_STOPPED) {
        if_try(http_server_dispose(&__http_server)) {
            event_unsubscribe(&__http_server.on_request, __http_server_on_req);
            event_unsubscribe(&__http_server.on_error, __http_server_on_error);
        }
        return _os_code;
    } else {
        warn("http server is still running");
        if_try(stop_http_server_test()) {
            return dispose_http_server_test();
        }
        return _os_code;
    }
}

#endif