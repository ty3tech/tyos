#pragma once

#include "t3/net/core.h"






void http_client_init(http_client_t *self);
code_t http_client_get(http_client_t *self, const char *uri);
void http_client_update(http_client_t *self);

void http_headers_init(http_headers_t *self);
http_header_t *http_headers_parse(http_headers_t *self, const char *raw);
http_header_t *http_header_read(http_headers_t *self, const char *name);
void http_headers_dispose(http_headers_t *self);

void http_req_dispose(http_req_t *self);

void url_init(url_t *url);
code_t url_parse(const char *url, url_t *result);
str_t url_print(url_t url);
void url_dispose(void *impl);
