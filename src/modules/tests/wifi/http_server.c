#include "t3/modules/tests/wifi/module.h"
#include "t3/net/http.h"
#include "t3/core/log.h"


#if TEST_ENABLE_HTTP_SERVER

static http_server_t __http_server;

static void __http_server_on_client_connect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_connect");
}

static void __http_server_on_client_disconnect(http_server_t *server, http_conn_t *client) {
    debug("__http_server_on_client_disconnect");
}

const char *HTML_RSP_PAGE_ROOT = "<html><body><h1>Hello, World!</h1></body></html>";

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
        rsp->status_code = HTTP_RSP_STATUS_CODE_OK;
        html = HTML_RSP_PAGE_ROOT;
    } else {
        debug("request path: %s not found", req->url.path);
        rsp->status_code = HTTP_RSP_STATUS_CODE_NOT_FOUND;
    }
    
    if (rsp->status_code == HTTP_RSP_STATUS_CODE_OK) {
        if (html != NULL) {
            http_headers_set(&rsp->base.headers, HTTP_HEADER_CONTENT_TYPE, HTTP_CONTENT_TYPE_HTML);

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
    warn("http server error occured");

    return NULL;
}


void init_http_server_test() {
    http_server_config_t config = HTTP_SERVER_CONFIG_DEF();
    config.on_client_connect = __http_server_on_client_connect;
    config.on_client_disconnect = __http_server_on_client_disconnect;
    // config.on_req = __http_server_on_req;
    
    http_server_init(&__http_server, &wifi_client.ip_binding, &config);
    event_subscribe(&__http_server.on_request, __http_server_on_req, &__http_server);
    event_subscribe(&__http_server.on_error, __http_server_on_error, &__http_server);
}

void start_http_server_test() {
    if (__http_server.state == HTTP_SERVER_STATE_STOPPED) {
        http_server_start(&__http_server);
    } else {
        info("http server already started");
    }
}

void update_http_server_test() {
    if (__http_server.state >= HTTP_SERVER_STATE_STARTING) {
        http_server_update(&__http_server);
    }
}

#endif