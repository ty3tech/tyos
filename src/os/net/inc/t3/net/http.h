#pragma once

#include "t3/net/core.h"






void http_client_init(http_client_t *self);
code_t http_client_get(http_client_t *self, const char *uri);
void http_client_update(http_client_t *self);
void http_client_dispose_req(http_client_t *self);

void http_headers_init(http_headers_t *self);
http_header_t *http_headers_parse(http_headers_t *self, const char *raw);
http_header_t *http_header_read(http_headers_t *self, const char *name);
void http_headers_dispose(http_headers_t *self);

len_t http_get_content_len(stream_t *content);
bool http_is_complete(stream_t *content);

void http_req_dispose(http_req_t *self);

void http_rsp_dispose(http_rsp_t *self);
void http_rsp_init_content(http_rsp_t *self, len_t content_len);
code_t http_rsp_receive_content(http_rsp_t *self, void *pdata, len_t chunk_size);

void url_init(url_t *url);
code_t url_parse(const char *url, url_t *result);
str_t url_print(url_t url);
void url_dispose(void *impl);
