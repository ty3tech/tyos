#include "t3/net/http.h"
#include "t3/events.h"
#include "t3/log.h"
#include "t3/shared/hash.h"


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
static void __http_req_dispose(void *impl) {
    http_req_t *self = impl;
    url_dispose(&self->url);
    http_headers_dispose(&self->headers);
    self->headers.count = 0;
    bin_stream_dispose(&self->content, true);
    self->state = HTTP_REQ_STATE_UNSENT;
}

void http_req_init(http_req_t *self) {
    self->method = HTTP_METHOD_GET;
    self->state = HTTP_REQ_STATE_UNSENT;
    url_init(&self->url);
    http_headers_init(&self->headers);
    // http_headers_init(&self->headers);
    // don't bother init headers, they are initialized in http_headers_parse
    // http_headers_init(&self->headers);
    // stra(&self->headers, NULL);
    bin_stream_init(&self->content, NULL, NULL, DATABOUNDS_EXPAND);
}

void http_req_dispose(http_req_t *self) {
    __http_req_dispose(self);
}

void http_req_make(http_req_t *self, http_method_t method, const char *uri, const char *content) {
    http_req_dispose(self);
    self->method = method;
    url_parse(uri, &self->url);
}



//======== HTTP_RESPONSE ========//
void http_rsp_init(http_rsp_t *self) {
    self->status_code = 0;
    http_headers_init(&self->headers);
    bin_stream_init(&self->content, NULL, NULL, DATABOUNDS_EXPAND);
}

void http_rsp_dispose(http_rsp_t *self) {
    http_headers_dispose(&self->headers);
    self->headers.count = 0;
    bin_stream_dispose(&self->content, true);
    self->status_code = 0;
}

void http_rsp_init_content(http_rsp_t *self, len_t content_len) {
    bin_stream_dispose(&self->content, true);
    bin_stream_change_buffers(&self->content, bytes_alloc(content_len), NULL, DATABOUNDS_EXPAND);
}

code_t http_rsp_receive_content(http_rsp_t *self, void *pdata, len_t chunk_size) {
    bin_writer_t *writer = self->content.output;
    if (writer->pos + chunk_size > writer->data->size) {
        self->content.write(&self->content, pdata, writer->data->size - writer->pos);
        return error(CODE_OVERFLOW, "received more content than specified in content_len");
    } else {
        self->content.write(&self->content, pdata, chunk_size);
        return CODE_SUCCESS;
    }
}





//======== HTTP_CLIENT ========//
void http_client_init(http_client_t *self) {
    http_req_init(&self->req);
    http_rsp_init(&self->rsp);
    self->impl = NULL;
    event_init(&self->on_headers_received);
    event_init(&self->on_content_received);
    event_init(&self->on_req_completed);

    hal_http_client_init(self);
}

code_t http_client_get(http_client_t *self, const char *uri) {
    hal_http_client_get(self, uri);
}

void http_client_update(http_client_t *self) {
    hal_http_client_update(self);
}

void http_client_dispose_req(http_client_t *self) {
    http_req_dispose(&self->req);
    http_rsp_dispose(&self->rsp);
}





//======== URL ========//
void url_init(url_t *url) {
    url->scheme = NET_SCHEME_HTTP;
    url->host = STR_EMPTY;
    url->port = 0;
    url->path = STR_EMPTY;
    url->query = STR_EMPTY;
    url->fragment = STR_EMPTY;
}

void url_dispose(void *impl) {
    if (impl == NULL) {
        return;
    }
    url_t *url = (url_t *)impl;
    str_dispose(&url->host);
    str_dispose(&url->path);
    str_dispose(&url->query);
    str_dispose(&url->fragment);
    url->scheme = NET_SCHEME_HTTP;
    url->port = 0;
}

str_t url_print(url_t url) {
    char *scheme = url.scheme == NET_SCHEME_HTTP ? "http" : "https";
    char *query = url.query.len > 0 ? "?" : "";
    char *fragment = url.fragment.len > 0 ? "#" : "";

    text_t buf = {0};
    int len = sprintf(buf, "%s://%s:%u%s%s%s%s", scheme, url.host.text, url.port, url.path.text, query, url.query.text, fragment, url.fragment.text);
    return strl(buf, len);
}

code_t url_parse(const char *url, url_t *result) {
    url_dispose(result);

    const char *scheme_end = strchr(url, ':');
    if (scheme_end == NULL) {
        return error(CODE_PARSE_FAIL, "failed to parse url scheme");
    }

    if (strncmp(url, "http", scheme_end - url) == 0) {
        result->scheme = NET_SCHEME_HTTP;
    } else if (strncmp(url, "https", scheme_end - url) == 0) {
        result->scheme = NET_SCHEME_HTTPS;
    } else {
        return error(CODE_PARSE_FAIL, "unsupported url scheme");
    }

    const char *host_start = scheme_end + 3;
    const char *host_end = strchr(host_start, '/');
    if (host_end == NULL) {
        host_end = strchr(host_start, '\0');
        
        if (host_end <= host_start) {
            return error(CODE_PARSE_FAIL, "failed to parse url host");
        }
    } else {
        strla(&result->host, host_start, host_end - host_start);
        // result->host = strl(host_start, host_end - host_start);
    }

    const char *port_start = strchr(host_start, ':');
    if (port_start != NULL && port_start < host_end) {
        result->port = atoi(port_start + 1);
        strla(&result->host, host_start, port_start - host_start);
        // result->host = strl(host_start, port_start - host_start);
    } else {
        result->port = result->scheme == NET_SCHEME_HTTP ? 80 : 443;
        strla(&result->host, host_start, host_end - host_start);
        // result->host = strl(host_start, host_end - host_start);
    }

    const char *path_start = host_end;
    const char *query_start = strchr(path_start, '?');
    const char *fragment_start = strchr(path_start, '#');

    if (query_start != NULL) {
        strla(&result->path, path_start, query_start - path_start);
        strla(&result->query, query_start + 1, fragment_start - query_start);
        // result->query = strl(query_start + 1, fragment_start - query_start);
    } else if (fragment_start != NULL) {
        strla(&result->path, path_start, fragment_start - path_start);
        // result->path = strl(path_start, fragment_start - path_start);
        strla(&result->fragment, fragment_start + 1, strlen(fragment_start + 1));
        // result->fragment = strl(fragment_start + 1, strlen(fragment_start + 1));
    } else {
        strla(&result->path, path_start, strlen(path_start));
        // result->path = strl(path_start, strlen(path_start));
    }

    if (result->path.len == 0) {
        strla(&result->path, "/", 1);
        // result->path = strl("/", 1);
    }

    return CODE_SUCCESS;
}





//======== HTTP_HEADERS ========//
void http_headers_init(http_headers_t *self) {
    hashtable_init(&self->table, 192, sizeof(char*), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_ref, HASHTABLE_DEF_FLAGS);
    self->count = 0;
}

void http_headers_dispose(http_headers_t *self) {
    if (hashtable_is_initialized(&self->table)) {
        hashtable_dispose_content(&self->table, true, true, false);
    }
    self->count = 0;
}

http_header_t *http_headers_parse(http_headers_t *self, const char *raw) {
    http_headers_dispose(self);

    len_t len = strlen(raw);

    hashtable_init(&self->table, len, sizeof(char*), HASHTABLE_DEF_HASH_FN, hash_key_compare_by_ref, HASHTABLE_DEF_FLAGS);
    self->count = 0;

    char *start = strchr(raw, '\n') + 1; //skip past initial HTTP/1.1 200 OK
    char *end = NULL;
    char *name_str = NULL;
    char *value_str = NULL;
    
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
            return NULL;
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

        name_str = talloc(name_end - name + 1);
        value_str = talloc(value_end - value + 1);
        strncpy(name_str, name, name_end - name + 1);
        strncpy(value_str, value, value_end - value + 1);

        // debug("parsed header [%s: %s]", name_str, value_str);

        hashtable_insert(&self->table, (void*)name_str, (void*)value_str);

        start = end + 1;
        
        self->count++;
    }
}

http_header_t *http_header_read(http_headers_t *self, const char *name) {

}