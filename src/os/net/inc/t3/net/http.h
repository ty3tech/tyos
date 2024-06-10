#pragma once

#include "t3/net/core.h"






void http_client_init(http_client_t *self);
code_t http_client_get(http_client_t *self, const char *uri);

void url_init(url_t *url);
code_t url_parse(const char *url, url_t *result);
str_t url_print(url_t url);
void url_dispose(void *impl);
