#include "t3/net/http.h"
#include "t3/core/events.h"
#include "t3/core/log.h"
#include "t3/core/bin.h"
#include "t3/core/containers/hashtable.h"


#if OS_CAPS(NET_HTTP)


//======== HTTP_REQUEST/RESPONSE SHARED ========//
len_t http_get_content_len(stream_t *content) {
    bin_writer_t *writer = content->output;
    return writer->len;
}

bool http_is_complete(stream_t *content) {
    bin_writer_t *writer = content->output;
    return writer->pos == writer->len;
}




//======== HTTP_REQUEST ========//
static void __http_req_reset(http_req_t *self) {
    bin_stream_dispose(&self->content, true);
    self->state = HTTP_REQ_STATE_UNSENT;
    self->error = HTTP_REQ_ERR_NONE;
    self->content_len = 0;
}

static void __http_req_clear(http_req_t *self) {
    __http_req_reset(self);
    url_dispose(&self->url);
    http_headers_dispose(&self->headers);
    self->headers.count = 0;
    self->method = HTTP_REQ_METHOD_GET;
}

void http_req_init(http_req_t *self) {
    self->method = HTTP_REQ_METHOD_GET;
    self->state = HTTP_REQ_STATE_UNSENT;
    self->error = HTTP_REQ_ERR_NONE;
    self->method = HTTP_REQ_METHOD_GET;
    url_init(&self->url);
    http_headers_init(&self->headers);
    // http_headers_init(&self->headers);
    // don't bother init headers, they are initialized in http_headers_parse
    // http_headers_init(&self->headers);
    // stra(&self->headers, NULL);
    
    // TODO: use ring_buffer for content on req and rsp?
    bin_stream_init(&self->content, NULL, NULL, DATABOUNDS_EXPAND);
}

void http_req_make(http_req_t *self, http_req_method_t method, const char *uri, const char *content) {
    __http_req_clear(self);
    self->method = method;
    url_parse(uri, &self->url);
}



//======== HTTP_RESPONSE ========//
static void __http_rsp_reset(http_rsp_t *self) {
    http_headers_dispose(&self->headers);
    self->headers.count = 0;
    bin_stream_dispose(&self->content, true);
    self->status_code = 0;
    self->content_len = 0;
}

void http_rsp_init(http_rsp_t *self) {
    self->status_code = 0;
    http_headers_init(&self->headers);
    bin_stream_init(&self->content, NULL, NULL, DATABOUNDS_EXPAND);
}

code_t http_rsp_init_content(http_rsp_t *self, len_t content_len) {
    bin_stream_dispose(&self->content, true);
    bytes_t *data = bytes_alloc(content_len + 1);
    if (data == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to allocate content buffer");
    }
    data->buf[content_len] = 0;
    // TODO: should we leave this DATABOUNDS_EXPAND just in case?
    bin_stream_change_buffers(&self->content, data->ibuf, NULL, DATABOUNDS_ERROR);
    return CODE_SUCCESS;
}

code_t http_rsp_receive_content(http_rsp_t *self, void *pdata, len_t chunk_size) {
    bin_writer_t *writer = self->content.output;
    if (writer->pos + chunk_size > writer->data->size) {
        // TODO: what to do here? expand or truncate?
        self->content.cfg.write_behavior = DATABOUNDS_EXPAND;
        self->content.write(&self->content, pdata, writer->data->size - writer->pos);
        return error(CODE_OVERFLOW, "received more content than specified in content_len");
    } else {
        self->content.write(&self->content, pdata, chunk_size);
        return CODE_SUCCESS;
    }
}




//======== HTTP_CONNECTION ========//
void http_conn_init(http_conn_t *self, ipv4_binding_t *binding, bool async) {
    http_conn_bind(self, binding);
    http_req_init(&self->req);
    http_rsp_init(&self->rsp);
    self->impl = NULL;
    self->is_async = async;
}

void http_conn_bind(http_conn_t *self, ipv4_binding_t *binding) {
    ipv4_conn_init(&self->base, binding);
}

void http_conn_reset(http_conn_t *self, bool clear_req) {
    ipv4_conn_disconnect(&self->base);
    __http_rsp_reset(&self->rsp);
    if (clear_req) {
        __http_req_clear(&self->req);
    } else {
        __http_req_reset(&self->req);
    }
}

void http_conn_dispose(http_conn_t *self) {
    http_conn_reset(self, true);
    url_dispose(&self->req.url);
    http_headers_dispose(&self->req.headers);
    http_headers_dispose(&self->rsp.headers);
    bin_stream_dispose(&self->req.content, false);
    bin_stream_dispose(&self->rsp.content, false);
    self->impl = NULL;
}





//======== HTTP_CLIENT ========//
void http_client_init(http_client_t *self, ipv4_binding_t *binding, bool async) {
    http_conn_init(&self->base, binding, async);
#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_headers_received);
    event_init(&self->on_content_received);
    event_init(&self->on_req_completed);
    event_init(&self->on_failure);
#endif

    hal_http_client_init(self);
}

code_t http_client_send(http_client_t *self) {
    self->base.req.state = HTTP_REQ_STATE_SENDING;
    return hal_http_client_send(self);
}

code_t http_client_get(http_client_t *self, const char *url) {
    if (self->base.req.state > HTTP_REQ_STATE_UNSENT &&
        self->base.req.state < HTTP_REQ_STATE_COMPLETED) {
        return error(CODE_INVALID_STATE, "http request already in progress");
    }

    if (self->base.req.state != HTTP_REQ_STATE_UNSENT) {
        http_conn_reset(&self->base, true);
    }

    code_t result = url_parse(url, &self->base.req.url);
    if (result != CODE_SUCCESS) {
        return error(result, "failed to parse url: %s", url);
    }

    return http_client_send(self);
}

void http_client_update(http_client_t *self) {
    hal_http_client_update(self);
}

code_t http_client_end_req(http_client_t *self, bool disconnect) {
    code_t result = hal_http_client_end_req(self, disconnect);
    http_conn_reset(&self->base, true);
    return result;
}

void http_client_dispose(http_client_t *self) {
    try(hal_http_client_dispose(self));
    http_conn_dispose(&self->base);
}




//======== URL ========//
#define URL_PATH_ROOT "/"

void url_init(url_t *url) {
    url->scheme = NET_SCHEME_HTTP;
    url->host = NULL;
    url->port = 0;
    url->path = NULL;
    url->query = NULL;
    url->fragment = NULL;
}

void url_dispose(void *impl) {
    if (impl == NULL) {
        return;
    }
    url_t *url = (url_t *)impl;
    mem->try_free(url->host);
    if (url->path != NULL && !strncmp(url->path, URL_PATH_ROOT, 2)) {
        mem->try_free(url->path);
    }
    mem->try_free(url->query);
    mem->try_free(url->fragment);
    url->host = NULL;
    url->path = NULL;
    url->query = NULL;
    url->fragment = NULL;
    url->scheme = NET_SCHEME_HTTP;
    url->port = 0;
}

static char *__url_buf = NULL;
static len_t __url_buf_len = 0;

int url_print(url_t *url, char **output) {
    // TODO: should we just store this on the url when it's parsed?
    if (__url_buf == NULL) {
        __url_buf = mem->alloc(URL_BUFFER_START_SIZE);
        __url_buf_len = URL_BUFFER_START_SIZE;
    }
    char *scheme = url->scheme == NET_SCHEME_HTTP ? "http" : "https";
    char *query = url->query != NULL && strlen(url->query) > 0 ? "?" : "";
    char *fragment = url->fragment != NULL && strlen(url->fragment) > 0 ? "#" : "";

    int req = snprintf(__url_buf, __url_buf_len, "%s://%s:%u%s%s%s",
        scheme, url->host, url->port, url->path, query, fragment);

    if (req > __url_buf_len) {
        __url_buf = mem->realloc0(__url_buf, maxu32(req + 1, __url_buf_len * 2));
        __url_buf_len = req;

        req = snprintf(__url_buf, __url_buf_len, "%s://%s:%u%s%s%s",
            scheme, url->host, url->port, url->path, query, fragment);

        if (req > __url_buf_len) {
            error(CODE_OVERFLOW, "failed to print url, buffer too small");
            return 0;
        }
    }

    *output = __url_buf;

    return req;
}


code_t url_parse(const char *url, url_t *result) {
    url_dispose(result);

    const char *host_start = NULL;
    const char *scheme_end = strchr(url, ':');
    if (scheme_end == NULL) {
        warn("url_parse: failed to parse scheme");
        result->scheme = NET_SCHEME_UNKNOWN;
        host_start = url;
    } else {
        if (strncmp(url, "http", scheme_end - url) == 0) {
            result->scheme = NET_SCHEME_HTTP;
        } else if (strncmp(url, "https", scheme_end - url) == 0) {
            result->scheme = NET_SCHEME_HTTPS;
        } else {
            return error(CODE_PARSE_FAIL, "unsupported url scheme");
        }

        host_start = scheme_end + 3;
    }

    const char *host_end = strchr(host_start, '/');
    if (host_end == NULL) {
        host_end = strchr(host_start, '\0');
    }
    if (host_end <= host_start) {
        warn("url_parse: failed to parse host");
        result->host = NULL;
        result->port = net_port_for_scheme(result->scheme);
    } else {
        result->host = strndup(host_start, host_end - host_start);
        const char *port_start = strchr(host_start, ':');
        if (port_start != NULL && port_start < host_end) {
            result->port = atoi(port_start + 1);
            result->host = strndup(host_start, port_start - host_start);
        } else {
            result->port = net_port_for_scheme(result->scheme);
            result->host = strndup(host_start, host_end - host_start);
        }
    }

    const char *path_start = host_end;
    const char *query_start = strchr(path_start, '?');
    const char *fragment_start = strchr(path_start, '#');

    if (query_start != NULL) {
        result->path = strndup(path_start, query_start - path_start);
        result->query = strndup(query_start + 1, fragment_start - query_start);
    } else if (fragment_start != NULL) {
        result->path = strndup(path_start, fragment_start - path_start);
        result->fragment = strndup(fragment_start + 1, strlen(fragment_start + 1));
    } else {
        if (path_start <= host_end) {
            result->path = URL_PATH_ROOT;
        } else {
            result->path = strndup(path_start, strlen(path_start));
        }
    }

    if (strempty(result->path)) {
        result->path = URL_PATH_ROOT;
    }

    return CODE_SUCCESS;
}





//======== HTTP_HEADERS ========//
static len_t __total_header_size = 48;
static len_t __total_header_count = 1;

static len_t __avg_header_size() {
    return __total_header_size / __total_header_count;
}

void http_headers_init(http_headers_t *self) {
    hashtable_config_t config = hashtable_config_default();
    config.key_type = HASHTABLE_KEY_STR;
    config.size_hint = 10; // TODO: avg header count
    hashtable_init(&self->table, &config);
    self->count = 0;
}

void http_headers_dispose(http_headers_t *self) {
    if (hashtable_is_initialized(&self->table)) {
        len_t key_count = hashtable_get_count(&self->table);

        if (key_count > 0) {
            void **keys = hashtable_get_keys(&self->table);

            for (int i = 0; i < key_count; i++) {
                char *key = keys[i];
                http_header_t *header = (http_header_t*)hashtable_get(&self->table, key);
                http_header_dispose(header);
            }
            
            hashtable_clear(&self->table, false, false);
            mem->free(keys);
        }
    }
    self->count = 0;
}

#define __HEADER_KEY_SIZE 128
#define __HEADER_VALUE_SIZE 1024

code_t http_headers_parse(http_headers_t *self, const char *raw) {
    // http_headers_dispose(self);
    // http_headers_init(self);

    len_t len = strlen(raw);
    self->count = 0;

    char *start = strchr(raw, '\n') + 1; //skip past initial HTTP/1.1 200 OK
    char *end = NULL;
    char name_str[__HEADER_KEY_SIZE];
    // char *name_str = NULL;
    // char *value_str = NULL;
    char value_str[__HEADER_VALUE_SIZE];
    
    while (start != NULL) {
        end = strchr(start, '\n');

        if (end == NULL) {
            warn("failed to properly find end of headers");
            break;
        }
        if (end - start <= 1) {
            // last header
            break;
        }

        char *colon = strchr(start, ':');
        if (colon == NULL) {
            return error(CODE_PARSE_FAIL, "failed to parse header, no colon found after header starting at char %i", start - raw);
        }

        char *name = start;
        char *value = colon + 1;

        while (*name == ' ') {
            name++;
        }

        while (*value == ' ') {
            value++;
        }

        char *name_end = colon - 1;
        char *value_end = end - 2; // rewind past \r\n

        while (*name_end == ' ') {
            name_end--;
        }

        while (*value_end == ' ') {
            value_end--;
        }
        
        // name_str = mem->alloc(name_end - name + 1);
        // value_str = mem->alloc(value_end - value + 1);
        len = name_end - name + 1;
        strncpy(name_str, name, len);
        name_str[len] = '\0';

        len = value_end - value + 1;
        strncpy(value_str, value, len);
        value_str[len] = '\0';

        // debug("parsed header [%s: %s]", name_str, value_str);

        hashtable_insert(&self->table, name_str, mem->strdup(value_str));

        start = end + 1;
        
        __total_header_size += end - start;
        __total_header_count++;
        self->count++;
    }

    return CODE_SUCCESS;
}


http_header_t *http_header_create(char *name, char *value) {
    http_header_t *header = mem->alloc(sizeof(http_header_t));
    header->name = mem->strdup(name);
    header->value = mem->strdup(value);
    return header;
}

void http_header_dispose(http_header_t *header) {
    mem->free(header->name);
    mem->free(header->value);
    mem->free(header);
}

http_header_t *http_headers_get(http_headers_t *self, char *key) {
    if (hashtable_contains_key(&self->table, key)) {
        return (http_header_t*)hashtable_get(&self->table, key);
    } else {
        return NULL;
    }
}

char *http_headers_get_value(http_headers_t *self, char *key) {
    if (hashtable_contains_key(&self->table, key)) {
        return ((http_header_t*)hashtable_get(&self->table, key))->value;
    } else {
        return NULL;
    }
}

http_header_t *http_headers_set(http_headers_t *self, char *key, char *value) {
    if (hashtable_contains_key(&self->table, key)) {
        http_header_t *header = (http_header_t*)hashtable_get(&self->table, key);
        http_header_dispose(header);
    }

    http_header_t *header = http_header_create(key, value);

    if (try(hashtable_insert(&self->table, header->name, header))) {
        self->count++;
    }

    __total_header_size += (strlen(header->name) + strlen(header->value));
    __total_header_count++;

    return header;
}

// WARNING: allocs memory, caller must free
char *http_headers_print(http_headers_t *self) {
    // TODO: print to stream instead of returning string?
    if (self->count < 1) {
        return NULL;
    }

    char *buf = NULL;
    len_t len = 0;
    len_t key_count = hashtable_get_count(&self->table);

    if (key_count > 0) {
        // TODO: use __avg_header_size to predict size? or just use fixed and realloc if needed?
        len_t buf_size = self->count * __avg_header_size();
        buf_size = 500;
        char *buf = mem->alloc0(buf_size);
        void **keys = hashtable_get_keys(&self->table);

        for (int i = 0; i < key_count; i++) {
            char *key = keys[i];
            http_header_t *header = (http_header_t*)hashtable_get(&self->table, key);
            char *value = header->value;
            len_t hlen = (strlen(key) + strlen(value)) + 4; // +4 for ": " and "\r\n"
            if (len + hlen > buf_size) {
                len_t expand = len + hlen;
                if (i < self->count - 1) {
                    // try to predict how much more we will need
                    expand += (self->count - (i + 1)) * __avg_header_size();
                }
                buf = mem->realloc0(buf, expand);
                buf_size += expand;
            }
            // TODO: use memccpy here to concat the strings?
            snprintf(buf + len, buf_size - len, "%s: %s\r\n", key, value);
            len += hlen;
        }
        mem->free(keys);
    }
    self->size = len;

    return buf;
}





/******** HTTP_SERVER *********/
code_t http_server_init(http_server_t *self, ipv4_binding_t *binding, http_server_config_t *config) {
    self->state = HTTP_SERVER_STATE_UNINITIALIZED;
    self->binding = binding;
    self->port = config->port;
    self->scheme = config->scheme;
    event_init(&self->on_connected);
    event_init(&self->on_disconnected);
    event_init(&self->on_failure);
    event_init(&self->on_request);
    self->impl = NULL;
    code_t result = hal_http_server_init(self, config);
    if (!FAILURE) {
        self->state = HTTP_SERVER_STATE_STOPPED;
    } else {
        event_emit(&self->on_failure, self, &result);
    }
    return result;
}

code_t http_server_start(http_server_t *self) {
    if (self->state < HTTP_SERVER_STATE_STOPPED) {
        return error(CODE_INVALID_STATE, "server is not initialized or in an invalid state: %d", self->state);
    } else if (self->state > HTTP_SERVER_STATE_STOPPED) {
        return error(CODE_INVALID_STATE, "server is not in a stopped state: %d", self->state);
    }

    self->state = HTTP_SERVER_STATE_STARTING;

    code_t result = hal_http_server_start(self);
    if (!FAILURE) {
        self->state = HTTP_SERVER_STATE_RUNNING;
    } else {
        self->state = HTTP_SERVER_STATE_STOPPED;
        event_emit(&self->on_failure, self, &result);
    }
    return result;
}

code_t http_server_reg_handler(http_server_t *self, http_req_method_t method, char *path, 
    void(*handler)(http_server_t *server, http_conn_t *client)) {
    return hal_try(hal_http_server_reg_handler(self, method, path, handler));
}

code_t http_server_stop(http_server_t *self) {
    if (self->state != HTTP_SERVER_STATE_RUNNING) {
        return error(CODE_INVALID_STATE, "server is not in a running state: %d", self->state);
    }

    self->state = HTTP_SERVER_STATE_STOPPING;

    code_t result = hal_http_server_stop(self);
    if (!FAILURE) {
        self->state = HTTP_SERVER_STATE_STOPPED;
    } else {
        self->state = HTTP_SERVER_STATE_RUNNING;
        event_emit(&self->on_failure, self, &result);
    }
    return result;
}

code_t http_server_update(http_server_t *self) {
    if (self->state < HTTP_SERVER_STATE_STARTING) {
        return error(CODE_INVALID_STATE, "server is in an invalid state: %d", self->state);
    }

    return hal_http_server_update(self);
}

code_t http_server_dispose(http_server_t *self) {
    code_t result = CODE_UNHANDLED;

    if (self->state == HTTP_SERVER_STATE_STARTING || self->state == HTTP_SERVER_STATE_RUNNING) {
        result = try(http_server_stop(self));
    }

    ticks_t start = hal_get_ticks();
    time_base_t elapsed = 0;
    while (self->state != HTTP_SERVER_STATE_STOPPED && elapsed < 1000) {
        // wait for server to stop
        result = try(http_server_update(self));
        elapsed += time_elapsed(start, hal_get_ticks(), TIME_PREC_TICKS, TIME_PREC_MS);
    }

    if (!FAILURE) {
        result = hal_http_server_dispose(self);
    }
    return result;
}

#endif
