#include "t3/net/http.h"
#include "t3/core/events.h"
#include "t3/core/log.h"
#include "t3/core/bin.h"
#include "t3/core/containers/hashtable.h"


#if OS_CAPS(NET_HTTP)


//======== HTTP_REQUEST/RESPONSE SHARED ========//

const char *http_rsp_code_to_str(http_rsp_code_t code) {
    switch (code) {
        case HTTP_RSP_CODE_200_OK: 
            return HTTP_RSP_STATUS_OK;
        case HTTP_RSP_CODE_204_NO_CONTENT:
            return HTTP_RSP_STATUS_NO_CONTENT;
        case HTTP_RSP_CODE_207_MULTI_STATUS:
            return HTTP_RSP_STATUS_MULTI_STATUS;
        case HTTP_RSP_CODE_301_MOVED_PERMANENTLY:
            return HTTP_RSP_STATUS_MOVED_PERMANENTLY;
        case HTTP_RSP_CODE_302_FOUND:
            return HTTP_RSP_STATUS_FOUND;
        case HTTP_RSP_CODE_303_SEE_OTHER:
            return HTTP_RSP_STATUS_SEE_OTHER;
        case HTTP_RSP_CODE_304_NOT_MODIFIED:
            return HTTP_RSP_STATUS_NOT_MODIFIED;
        case HTTP_RSP_CODE_307_TEMPORARY_REDIRECT:
            return HTTP_RSP_STATUS_TEMPORARY_REDIRECT;
        case HTTP_RSP_CODE_308_PERMANENT_REDIRECT:
            return HTTP_RSP_STATUS_PERMANENT_REDIRECT;
        case HTTP_RSP_CODE_404_NOT_FOUND:
            return HTTP_RSP_STATUS_NOT_FOUND;
        case HTTP_RSP_CODE_400_BAD_REQUEST:
            return HTTP_RSP_STATUS_BAD_REQUEST;
        case HTTP_RSP_CODE_401_UNAUTHORIZED:
            return HTTP_RSP_STATUS_UNAUTHORIZED;
        case HTTP_RSP_CODE_403_FORBIDDEN:
            return HTTP_RSP_STATUS_FORBIDDEN;
        case HTTP_RSP_CODE_408_REQUEST_TIMEOUT:
            return HTTP_RSP_STATUS_REQUEST_TIMEOUT;
        case HTTP_RSP_CODE_500_INTERNAL_SERVER_ERROR:
            return HTTP_RSP_STATUS_INTERNAL_SERVER_ERROR;
        case HTTP_RSP_CODE_501_NOT_IMPLEMENTED:
            return HTTP_RSP_STATUS_NOT_IMPLEMENTED;
        case HTTP_RSP_CODE_503_SERVICE_UNAVAILABLE:
            return HTTP_RSP_STATUS_SERVICE_UNAVAILABLE;
        default:
            return HTTP_RSP_STATUS_NOT_IMPLEMENTED;
    }
}

// TODO: global system to print enums, either through macros
// or generated code

const char *http_req_method_to_str(http_req_method_t method) {
    switch (method) {
        case HTTP_REQ_METHOD_GET:
            return "GET";
        case HTTP_REQ_METHOD_POST:
            return "POST";
        case HTTP_REQ_METHOD_PUT:
            return "PUT";
        case HTTP_REQ_METHOD_DELETE:
            return "DELETE";
        case HTTP_REQ_METHOD_HEAD:
            return "HEAD";
        case HTTP_REQ_METHOD_PATCH:
            return "PATCH";
        default:
            return "UNKNOWN";
    }
}

bool http_status_code_is_error(http_rsp_code_t code) {
    return code >= 400;
}

// TODO: url encode/decode functions, 
//*  should operate on whole url or fragments
//*  should support both query and path encoding/decoding
//*  variations for operating on strings or url_t structs
//*  variations for read/write from buffers or streams
code_t url_encode(const char *input, char **output) {
    return CODE_UNIMPLEMENTED;
}

code_t url_decode(const char *input, char **output) {
    return CODE_UNIMPLEMENTED;
}





//======== HTTP_MSG ========//
static void __http_msg_init(http_msg_t *self) {
    http_headers_init(&self->headers);
    bin_stream_init(&self->content, NULL, NULL, DATABOUNDS_EXPAND);
    self->content_len = 0;
    self->content_type = HTTP_CONTENT_TYPE_TEXT;
    self->content_encoding = NULL;
}

static void __http_msg_reset(http_msg_t *self) {
    http_headers_dispose(&self->headers);
    self->headers.count = 0;
    bin_stream_dispose(&self->content, true);
    self->content_len = 0;
}

// calculate content length based on the current content buffer
len_t http_calc_content_len(http_msg_t *msg) {
    if (msg->content.can_seek(&msg->content, STREAM_CHANNEL_WRITE)) {

        len_t len = msg->content.get_len(&msg->content, STREAM_CHANNEL_WRITE);

        // TODO: verify if stream is null-terminated and if not, return full len
        // otherwise, subtract one since content-len doesn't require null-termination
        // msg->content.read(&msg->content, NULL, len);
        if (len > 0) {
            return len - 1;
        }
    } else {
        // TODO: what to do here? return 0 or error?
        // alternate way to get len for non-seekable streams?
    }
    
    return 0;
}

bool http_is_complete(http_msg_t *msg) {
    bin_writer_t *writer = msg->content.output;
    return writer->pos == writer->len;
}

code_t http_init_content(http_msg_t *self, len_t content_len, bool set_content_len_hdr) {
    bin_stream_dispose(&self->content, true);
    bytes_t *data = bytes_alloc(content_len + 1);
    if (data == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to allocate content buffer");
    }

    if (set_content_len_hdr) {
        self->content_len = content_len;
        char i_str[33];
        http_headers_set(&self->headers, HTTP_HEADER_CONTENT_LENGTH, itoa(content_len, i_str, 10));
    }
    
    data->buf[content_len] = 0;
    // TODO: should we leave this DATABOUNDS_EXPAND just in case?
    bin_stream_change_buffers(&self->content, data->ibuf, NULL, DATABOUNDS_EXPAND);
    return CODE_SUCCESS;
}

code_t http_receive_content(http_msg_t *self, void *pdata, len_t chunk_size) {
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

static code_t __http_msg_get_header(http_msg_t *self, char *key, str_t *pvalue) {
    char *hdr_val = http_headers_get_value(&self->headers, key);
    if (hdr_val != NULL) {
        if (strnlen(hdr_val, HTTP_HEADER_VALUE_MAX_SIZE) >= pvalue->len) {
            return error(CODE_OVERFLOW, "http header value exceeds allocated string length");
        }
        return strset(pvalue, hdr_val, strnlen(hdr_val, HTTP_HEADER_VALUE_MAX_SIZE));
    }
    return CODE_NOT_FOUND;
}

static code_t __http_msg_set_header(http_msg_t *self, char *key, str_t *pvalue) {
    return http_headers_set(&self->headers, key, pvalue->text) != NULL ? CODE_SUCCESS : CODE_ALLOC_FAIL;
}




//======== HTTP_REQUEST ========//
static void __http_req_reset(http_req_t *self) {
    __http_msg_reset(&self->base);
    self->state = HTTP_REQ_STATE_UNSENT;
    self->error = HTTP_REQ_ERR_NONE;
    self->method = HTTP_REQ_METHOD_GET;
    hashtable_clear(&self->query, true);
}

static void __http_req_clear(http_req_t *self) {
    __http_req_reset(self);
    url_dispose(&self->url);
}

static code_t __http_req_get_header(http_conn_t *self, char *key, str_t *pvalue) {
    return __http_msg_get_header(&self->req.base, key, pvalue);
}

static code_t __http_req_set_header(http_conn_t *self, char *key, str_t *value) {
    return __http_msg_set_header(&self->req.base, key, value);
}

static code_t __http_req_get_query_value(http_conn_t *conn, char *key, str_t *pvalue) {
    char *value;
    if (hashtable_try_get(&conn->req.query, key, (void **)&value)) {
        if (value != NULL) {
            return strset(pvalue, value, strnlen(value, HTTP_QUERY_VALUE_MAX_SIZE));
        } else {
            return CODE_NULL_REF;
        }
    } else {
        return CODE_NOT_FOUND;
    }
}

void http_req_init(http_req_t *self) {
    __http_msg_init(&self->base);
    self->state = HTTP_REQ_STATE_UNSENT;
    self->error = HTTP_REQ_ERR_NONE;
    self->method = HTTP_REQ_METHOD_GET;
    self->impl = NULL;
    self->content_type = NULL;
    self->get_header = __http_req_get_header;
    self->set_header = __http_req_set_header;
    self->get_query_value = __http_req_get_query_value;
    url_init(&self->url);

    hashtable_config_t query_cfg = HASHTABLE_CONFIG_DEF();
    debug_name_set(&query_cfg, "http_req_query");
    query_cfg.key_type = HASHTABLE_KEY_STR;
    query_cfg.init_capacity = 6;
    hashtable_init(&self->query, &query_cfg);
}

void http_req_make(http_req_t *self, http_req_method_t method, const char *uri, const char *content) {
    __http_req_clear(self);
    self->method = method;
    url_parse(uri, &self->url);
}




//======== HTTP_RESPONSE ========//
code_t __http_rsp_get_header(http_conn_t *self, char *key, str_t *pvalue) {
    return __http_msg_get_header(&self->rsp.base, key, pvalue);
}

code_t __http_rsp_set_header(http_conn_t *self, char *key, str_t *value) {
    return __http_msg_set_header(&self->rsp.base, key, value);
}

static void __http_rsp_reset(http_rsp_t *self) {
    __http_msg_reset(&self->base);
    self->status_code = 0;
}

void http_rsp_init(http_rsp_t *self) {
    __http_msg_init(&self->base);
    self->get_header = __http_rsp_get_header;
    self->set_header = __http_rsp_set_header;
    self->status_code = HTTP_RSP_CODE_200_OK;
    self->impl = NULL;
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
    http_headers_dispose(&self->req.base.headers);
    http_headers_dispose(&self->rsp.base.headers);
    bin_stream_dispose(&self->req.base.content, false);
    bin_stream_dispose(&self->rsp.base.content, false);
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
    if (url->path != NULL && !strncmp(url->path, HTTP_URL_PATH_ROOT, 2)) {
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
        __url_buf = mem->alloc(HTTP_URL_BUFFER_START_SIZE);
        __url_buf_len = HTTP_URL_BUFFER_START_SIZE;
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
        // warn("url_parse: failed to parse scheme");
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
        // warn("url_parse: failed to parse host");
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
        if (strempty((char *)path_start)) {
            result->path = HTTP_URL_PATH_ROOT;
        } else {
            len_t path_len = strnlen(path_start, HTTP_URL_MAX_LEN);

            if (path_len < 2) {
                result->path = HTTP_URL_PATH_ROOT;
            } else {
                result->path = mem->alloc(path_len + 1);
                memccpy(result->path, path_start, '\0', path_len);
                result->path[path_len] = '\0';
            }
        }
    }

    if (strempty(result->path)) {
        result->path = HTTP_URL_PATH_ROOT;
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
    hashtable_config_t config = HASHTABLE_CONFIG_DEF();
    config.key_type = HASHTABLE_KEY_STR;
    config.key_size = 0;
    config.init_capacity = 10; // TODO: avg header count
    hashtable_init(&self->table, &config);
    self->count = 0;
    self->size = 0;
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
            
            hashtable_clear(&self->table, false);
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

static void *__http_headers_iterator_next(iterator_t *it) {
    http_headers_t *self = it->container;
    hashtable_t *table = &self->table;
    index_t i = (index_t)it->state;

    while (i < table->capacity) {
        i++;
        if (table->entries[i].key != NULL) {
            it->state = (ptr_t)i;
            // instead of using the hashtable entry, we'll use the header directly
            return &table->entries[i].value;
        }
    }
    return iterator_end(it);
}

code_t http_headers_get_iterator(http_headers_t *self, iterator_t *it) {
    // this is just like the hashtable iterator, but we're iterating over the values instead of the entries
    // since the values themselves are key-value pairs (headers)

    // TODO: this brings up a good point though that we're doubling the header key storage
    // it is stored in the hashtable entry and in the header itself... 
    // it's a convenience so that we can return a clean header_t* from the hashtable without needing to copy the key
    // but is it worth it? we could just store the key in the hashtable and have the value be the header value
    // less elegant to work with, but more efficient
    iterator_init(it, self, __http_headers_iterator_next);
    it->state = (ptr_t)-1;
    return CODE_SUCCESS;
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
static char *__http_server_get_tag(void *self) {
    return http_server_print_state((http_server_t *)self);
}

static void __http_server_on_started(http_server_t *server) {
    component_debug(&server->log, "http server started on ip: %s", ip_addr_print(&server->binding->ip));
}

static void __http_server_on_client_connect(http_server_t *server, ipv4_conn_t *conn) {
    component_debug(&server->log, "http server client connected: %s", ip_addr_print(&conn->remote_addr));
}

static void __http_server_on_client_disconnect(http_server_t *server, ipv4_conn_t *conn) {
    component_debug(&server->log, "http server client disconnected: %s", ip_addr_print(&conn->remote_addr));
}

static void __http_server_on_req(http_server_t *server, http_conn_t *client) {
    component_debug(&server->log, "http server received request: %s %s", http_req_method_to_str(client->req.method), client->req.url.path);
    if (!strempty(client->req.url.query)) {
        component_debug(&server->log, "parsing query: %s", client->req.url.query);

        len_t query_len = strnlen(client->req.url.query, HTTP_QUERY_MAX_LEN);
        char *pstart = client->req.url.query;
        if (*pstart == '?') {
            pstart++;
        }
        char *p = pstart;
        char *key_start = p;
        char *key_end = NULL;
        char *val_start = NULL;
        char *val_end = NULL;

        while (p && *p != '\0' && (p - pstart) < query_len) {
            if (*p == '=') {
                key_end = p;
                val_start = p + 1;
            } else if (*p == '&') {
                val_end = p;
                if (key_end != NULL) {
                    char *key = mem->strndup(key_start, key_end - key_start);
                    char *val = mem->strndup(val_start, val_end - val_start);
                    hashtable_insert(&client->req.query, key, val);
                    component_debug(&server->log, "parsed query: %s=%s", key, val);
                }
                key_start = p + 1;
            } else {
                p++;
            }
        }
    }
}

static void __http_server_on_rsp(http_server_t *server, http_conn_t *client) {
    if (client->rsp.base.content_len == 0) {
        client->rsp.base.content_len = http_calc_content_len(&client->rsp.base);
    }

    component_debug(&server->log, "sending http response: status=%i, content_len=%i", client->rsp.status_code, client->rsp.base.content_len);
}

static void __http_server_on_shutdown(http_server_t *server) {
    component_debug(&server->log, "http server shutting down on ip: %s", ip_addr_print(&server->binding->ip));
}

static int __http_route_comparer(void *a, void *b) {
    // TODO: url wildcard matching
    http_server_route_t *route_a = (http_server_route_t *)a;
    http_server_route_t *route_b = (http_server_route_t *)b;
    if (route_a->method != route_b->method) {
        return route_a->method - route_b->method;
    } else {
        return strcmp(route_a->path, route_b->path);
    }
}

code_t http_server_init(http_server_t *self, ipv4_binding_t *binding, http_server_config_t *config) {
    self->state = HTTP_SERVER_STATE_UNINITIALIZED;

    log_config_t log_config = LOG_CONFIG_CREATE_ARGS_DEF();
    log_config.panic_on_fatal = true;
    log_config.get_tag = __http_server_get_tag;
    component_log_init(&self->log, self, "http_server", &log_config);

    component_debug(&self->log, "initializing http server");
    
    self->binding = binding;
    self->port = config->port;
    self->scheme = config->scheme;
    event_init(&self->on_connected);
    event_init(&self->on_disconnected);
    event_init(&self->on_startup);
    event_init(&self->on_shutdown);
    event_init(&self->on_error);
    event_init(&self->on_request);
    self->impl = NULL;

    hashtable_config_t hash_config = HASHTABLE_CONFIG_DEF();
    debug_name_set(&hash_config, "http_server_routes");
    hash_config.key_type = HASHTABLE_KEY_CUSTOM;
    hash_config.init_capacity = 10;
    hash_config.key_comparer = __http_route_comparer;
    hashtable_init(&self->routes, &hash_config);

    hal_http_server_config_t hal_config = { 
        .status_tagger = __http_server_get_tag,
        .on_started = __http_server_on_started,
        .on_client_connect = __http_server_on_client_connect,
        .on_client_disconnect = __http_server_on_client_disconnect,
        .on_req = __http_server_on_req,
        .on_rsp = __http_server_on_rsp,
        .on_shutdown = __http_server_on_shutdown
    };
    
    code_t result = hal_http_server_init(self, config, &hal_config);
    if (!FAILURE) {
        self->state = HTTP_SERVER_STATE_STOPPED;
    } else {
        http_server_error(self, result, HTTP_SERVER_EVENT_TYPE_INIT, HTTP_SERVER_REASON_INIT_FAILED, &result);
    }
    return result;
}

char *http_server_print_state(http_server_t *self) {
    switch (self->state) {
        case HTTP_SERVER_STATE_UNINITIALIZED:
            return "uninitialized";
        case HTTP_SERVER_STATE_STOPPED:
            return "stopped";
        case HTTP_SERVER_STATE_STARTING:
            return "starting";
        case HTTP_SERVER_STATE_RUNNING:
            return "running";
        case HTTP_SERVER_STATE_STOPPING:
            return "stopping";
        default:
            return "unknown";
    }
}

code_t http_server_start(http_server_t *self) {
    if (self->state < HTTP_SERVER_STATE_STOPPED) {
        return component_error(&self->log, CODE_INVALID_STATE, "server is not initialized or in an invalid state: %d", self->state);
    } else if (self->state > HTTP_SERVER_STATE_STOPPED) {
        return component_error(&self->log, CODE_INVALID_STATE, "server is not in a stopped state: %d", self->state);
    }

    self->state = HTTP_SERVER_STATE_STARTING;

    code_t result = hal_http_server_start(self);
    if (FAILURE) {
        // let the hal decide when the server is running
        // self->state = HTTP_SERVER_STATE_RUNNING;
    // } else {
        self->state = HTTP_SERVER_STATE_STOPPED;
        http_server_error(self, result, HTTP_SERVER_EVENT_TYPE_STARTUP, HTTP_SERVER_REASON_STARTUP_FAILED, &result);
    }
    return result;
}

WEAK code_t hal_http_server_reg_route(http_server_t *self, http_server_route_t *route) {
    return CODE_UNHANDLED;
}

WEAK code_t hal_http_server_unreg_route(http_server_t *self, http_server_route_t *route) {
    return CODE_UNHANDLED;
}

code_t http_server_reg_route(http_server_t *self, http_req_method_t method, char *path, 
    http_server_route_handler_t handler, void *context) {
    validate(handler != NULL);
    validate(!strempty(path));
    validate(method >= 0);

    http_server_route_t *route = mem->alloc(sizeof(http_server_route_t));
    route->method = method;
    route->path = mem->strdup(path);
    route->handler = handler;
    route->context = context;

    if (hashtable_contains_key(&self->routes, route)) {
        return component_error(&self->log, CODE_KEY_EXISTS, "route already registered: method=%s path=%s", 
            http_req_method_to_str(method), path);
    }
    
    hashtable_insert(&self->routes, route, route);
        
    code_t result = hal_try(hal_http_server_reg_route(self, route));

    if (result == CODE_UNHANDLED) {
        // TODO: implement this, built in system for looking up handlers by path if the 
        // hal doesn't support it
        return component_error(&self->log, CODE_UNIMPLEMENTED, "hal does not implement hal_http_server_reg_route and no built-in handler system is available");
    } else if (!FAILURE) {
        component_info(&self->log, "http server registered user handler: method=%s path=%s", 
            http_req_method_to_str(method), path);
    } else {
        component_error(&self->log, result, "http server failed to register user handler: method=%s path=%s", 
            http_req_method_to_str(method), path);
    }

    return result;
}

code_t http_server_unreg_route(http_server_t *self, http_req_method_t method, char *path) {
    validate(!strempty(path));
    validate(method >= 0);

    http_server_route_t route = {
        .method = method,
        .path = path,
        .handler = NULL,
        .context = NULL
    };

    if (!hashtable_contains_key(&self->routes, &route)) {
        return component_error(&self->log, CODE_NOT_FOUND, "route not found: method=%s path=%s", 
            http_req_method_to_str(method), path);
    }

    if_try(hal_http_server_unreg_route(self, &route)) {
        http_server_route_t *registered_route = hashtable_get(&self->routes, &route);
        mem->free(registered_route->path);
        mem->free(registered_route);
        if_try(hashtable_remove(&self->routes, &route)) {
            component_info(&self->log, "http server unregistered route: method=%s path=%s", 
                http_req_method_to_str(method), path);
            return CODE_SUCCESS;
        } else {
            return component_error(&self->log, _os_code, "failed to remove route from hashtable: method=%s path=%s", 
                http_req_method_to_str(method), path);
        }
    } else if (_os_code == CODE_UNHANDLED) {
        return component_error(&self->log, CODE_UNIMPLEMENTED, "hal does not implement hal_http_server_unreg_route and no built-in handler system is available");
    } else {
        return component_error(&self->log, _os_code, "failed to unregister route: method=%s path=%s", 
            http_req_method_to_str(method), path);
    }
}

void http_server_error(http_server_t *self, code_t error_code, http_server_event_type_t event, 
    http_server_failure_reason_t reason, void *args) {
    http_server_failure_t failure = {
        .error_code = error_code,
        .event_type = event,
        .reason = reason,
        .args = args
    };
    event_emit(&self->on_error, self, &failure);
}

code_t http_server_update(http_server_t *self) {
    if (self->state < HTTP_SERVER_STATE_STARTING) {
        return component_error(&self->log, CODE_INVALID_STATE, "server is in an invalid state: %d", self->state);
    }

    return hal_http_server_update(self);
}

code_t http_server_stop(http_server_t *self) {
    // TODO: attempt to abort any requests in progress?
    if (self->state != HTTP_SERVER_STATE_RUNNING) {
        return component_error(&self->log, CODE_INVALID_STATE, "server is not in a running state: %d", self->state);
    }

    component_info(&self->log, "stopping http server");

    self->state = HTTP_SERVER_STATE_STOPPING;

    code_t result = hal_http_server_stop(self);
    if (!FAILURE) {
        self->state = HTTP_SERVER_STATE_STOPPED;
    } else {
        self->state = HTTP_SERVER_STATE_RUNNING;
        http_server_error(self, result, HTTP_SERVER_EVENT_TYPE_SHUTDOWN, HTTP_SERVER_REASON_STARTUP_FAILED, &result);
    }
    return result;
}

code_t http_server_dispose(http_server_t *self) {
    // TODO: should unregister any route handlers with the hal
    code_t result = CODE_UNHANDLED;

    if (self->state == HTTP_SERVER_STATE_STARTING || self->state == HTTP_SERVER_STATE_RUNNING) {
        component_warn(&self->log, "disposing server that is still running");
        result = try(http_server_stop(self));
    }

    ticks_t start = hal_get_ticks();
    time_base_t elapsed = 0;
    // TODO: configurable shutdown timeout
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
