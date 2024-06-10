#include "t3/net/http.h"


void http_req_init(http_req_t *self) {
    self->method = HTTP_METHOD_GET;
    self->state = HTTP_REQ_UNSENT;
    url_init(&self->url);
    stra(&self->headers, NULL);
    stra(&self->content, NULL);
}

void http_client_init(http_client_t *self) {
    http_req_init(&self->req);
    self->impl = NULL;

    hal_http_client_init(self);
}

code_t http_client_get(http_client_t *self, const char *uri) {
    hal_http_client_get(self, uri);
}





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