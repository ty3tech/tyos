#pragma once


#include "t3/net/ip.h"


#if OS_CAPS(NET_HTTP)


#define URL_BUFFER_START_SIZE 256
#define HTTP_BUFFER_START_SIZE 512


typedef enum {
    HTTP_CLIENT_EVENT_CONNECTED,
    HTTP_CLIENT_EVENT_DISCONNECTED,
    HTTP_CLIENT_EVENT_CONTENT_RECEIVED,
} http_client_event_t;

typedef enum {
    HTTP_CLIENT_FAILURE_RESPONSE_ALLOC,
} http_client_failure_reason_t;

typedef struct {
    http_client_event_t event;
    http_client_failure_reason_t reason;
    code_t error_code;
    void *args;
} http_client_failure_t;




http_header_t *http_header_create(char *name, char *value);
void http_header_dispose(http_header_t *header);

void http_headers_init(http_headers_t *self);
code_t http_headers_parse(http_headers_t *self, const char *raw);
http_header_t *http_headers_get(http_headers_t *self, char *key);
char *http_headers_get_value(http_headers_t *self, char *key);
http_header_t *http_headers_set(http_headers_t *self, char *key, char *value);
char *http_headers_print(http_headers_t *self);
void http_headers_dispose(http_headers_t *self);

len_t http_get_content_len(stream_t *content);
bool http_is_complete(stream_t *content);

// void http_req_dispose(http_req_t *self);
// void http_rsp_dispose(http_rsp_t *self);
code_t http_rsp_init_content(http_rsp_t *self, len_t content_len);
code_t http_rsp_receive_content(http_rsp_t *self, void *pdata, len_t chunk_size);

void url_init(url_t *url);
code_t url_parse(const char *url, url_t *result);
int url_print(url_t *url, char **output);
void url_dispose(void *impl);


void http_conn_init(http_conn_t *self, ipv4_binding_t *binding, bool async);
void http_conn_bind(http_conn_t *self, ipv4_binding_t *binding);
void http_conn_reset(http_conn_t *self, bool clear_req);
code_t http_conn_end_req(http_conn_t *self, bool disconnect);
void http_conn_dispose(http_conn_t *self);


#if OS_CAPS(NET_HTTP_CLIENT)
void http_client_init(http_client_t *self, ipv4_binding_t *binding, bool async);
code_t http_client_send(http_client_t *self);
code_t http_client_get(http_client_t *self, const char *uri);
void http_client_update(http_client_t *self);
// void http_client_reset(http_client_t *self, bool clear_req);
code_t http_client_end_req(http_client_t *self, bool disconnect);
void http_client_dispose(http_client_t *self);
#endif


#if OS_CAPS(NET_HTTP_SERVER)
code_t http_server_init(http_server_t *self, ipv4_binding_t *binding, http_server_config_t *config);
code_t http_server_start(http_server_t *self);
code_t hal_http_server_reg_handler(http_server_t *self, http_req_method_t method, char *path, 
    http_server_req_handler_t handler);
code_t http_server_stop(http_server_t *self);
code_t http_server_update(http_server_t *self);
code_t http_server_dispose(http_server_t *self);
#endif

#endif
