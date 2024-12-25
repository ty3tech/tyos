#pragma once


#include "t3/net/ip.h"


#if OS_CAPS(NET_HTTP)


#define HTTP_URL_BUFFER_START_SIZE 64
#define HTTP_URL_MAX_LEN 512
#define HTTP_QUERY_MAX_LEN 512
#define HTTP_QUERY_VALUE_MAX_SIZE 512
#define HTTP_URL_PATH_ROOT "/"
#define HTTP_BUFFER_START_SIZE 512
#define HTTP_HEADER_NAME_MAX_SIZE 64
#define HTTP_HEADER_VALUE_MAX_SIZE 512

#define HTTP_HEADER_CONTENT_TYPE "Content-Type"
#define HTTP_HEADER_CONNECTION "Connection"
#define HTTP_HEADER_CONTENT_LENGTH "Content-Length"
#define HTTP_HEADER_TRANSFER_ENCODING "Transfer-Encoding"
#define HTTP_HEADER_ACCEPT "Accept"
#define HTTP_HEADER_ACCEPT_ENCODING "Accept-Encoding"
#define HTTP_HEADER_ACCEPT_LANGUAGE "Accept-Language"
#define HTTP_HEADER_ACCEPT_CHARSET "Accept-Charset"
#define HTTP_HEADER_USER_AGENT "User-Agent"
#define HTTP_HEADER_HOST "Host"
#define HTTP_HEADER_ORIGIN "Origin"
#define HTTP_HEADER_REFERER "Referer"
#define HTTP_HEADER_COOKIE "Cookie"
#define HTTP_HEADER_SET_COOKIE "Set-Cookie"
#define HTTP_HEADER_AUTHORIZATION "Authorization"
#define HTTP_HEADER_WWW_AUTHENTICATE "WWW-Authenticate"
#define HTTP_HEADER_PROXY_AUTHORIZATION "Proxy-Authorization"
#define HTTP_HEADER_IF_MODIFIED_SINCE "If-Modified-Since"
#define HTTP_HEADER_IF_NONE_MATCH "If-None-Match"
#define HTTP_HEADER_IF_MATCH "If-Match"
#define HTTP_HEADER_IF_UNMODIFIED_SINCE "If-Unmodified-Since"
#define HTTP_HEADER_IF_RANGE "If-Range"
#define HTTP_HEADER_RANGE "Range"
#define HTTP_HEADER_ETAG "ETag"
#define HTTP_HEADER_CACHE_CONTROL "Cache-Control"
#define HTTP_HEADER_CONTENT_ENCODING "Content-Encoding"
#define HTTP_HEADER_CONTENT_DISPOSITION "Content-Disposition"
#define HTTP_HEADER_CONTENT_LANGUAGE "Content-Language"
#define HTTP_HEADER_CONTENT_LOCATION "Content-Location"
#define HTTP_HEADER_CONTENT_RANGE "Content-Range"
#define HTTP_HEADER_CONTENT_SECURITY_POLICY "Content-Security-Policy"
#define HTTP_HEADER_CONTENT_SECURITY_POLICY_REPORT_ONLY "Content-Security-Policy-Report-Only"
#define HTTP_HEADER_CONTENT_SECURITY_POLICY_REPORT_URI "Content-Security-Policy-Report-Uri"
#define HTTP_HEADER_CONTENT_TYPE_OPTIONS "X-Content-Type-Options"
#define HTTP_HEADER_X_FRAME_OPTIONS "X-Frame-Options"
#define HTTP_HEADER_X_XSS_PROTECTION "X-XSS-Protection"
#define HTTP_HEADER_STRICT_TRANSPORT_SECURITY "Strict-Transport-Security"
#define HTTP_HEADER_UPGRADE_INSECURE_REQUESTS "Upgrade-Insecure-Requests"
#define HTTP_HEADER_X_FORWARDED_FOR "X-Forwarded-For"
#define HTTP_HEADER_X_FORWARDED_HOST "X-Forwarded-Host"
#define HTTP_HEADER_X_FORWARDED_PROTO "X-Forwarded-Proto"
#define HTTP_HEADER_X_REAL_IP "X-Real-IP"
#define HTTP_HEADER_X_REQUESTED_WITH "X-Requested-With"
#define HTTP_HEADER_X_CSRF_TOKEN "X-CSRF-Token"
#define HTTP_HEADER_X_REQUEST_ID "X-Request-ID"
#define HTTP_HEADER_X_CORRELATION_ID "X-Correlation-ID"

#define HTTP_CONTENT_TYPE_JSON "application/json"
#define HTTP_CONTENT_TYPE_JSON_UTF8 "application/json; charset=utf-8"
#define HTTP_CONTENT_TYPE_FORM "application/x-www-form-urlencoded"
#define HTTP_CONTENT_TYPE_TEXT "text/plain"
#define HTTP_CONTENT_TYPE_HTML "text/html"
#define HTTP_CONTENT_TYPE_XML "application/xml"
#define HTTP_CONTENT_TYPE_OCTET_STREAM "application/octet-stream"
#define HTTP_CONTENT_TYPE_PDF "application/pdf"
#define HTTP_CONTENT_TYPE_ZIP "application/zip"
#define HTTP_CONTENT_TYPE_GZIP "application/gzip"
#define HTTP_CONTENT_TYPE_TAR "application/x-tar"
#define HTTP_CONTENT_TYPE_7Z "application/x-7z-compressed"
#define HTTP_CONTENT_TYPE_RAR "application/x-rar-compressed"
#define HTTP_CONTENT_TYPE_JPEG "image/jpeg"
#define HTTP_CONTENT_TYPE_PNG "image/png"
#define HTTP_CONTENT_TYPE_GIF "image/gif"
#define HTTP_CONTENT_TYPE_BMP "image/bmp"
#define HTTP_CONTENT_TYPE_SVG "image/svg+xml"
#define HTTP_CONTENT_TYPE_MP3 "audio/mpeg"
#define HTTP_CONTENT_TYPE_WAV "audio/wav"
#define HTTP_CONTENT_TYPE_OGG "audio/ogg"
#define HTTP_CONTENT_TYPE_MP4 "video/mp4"
#define HTTP_CONTENT_TYPE_WEBM "video/webm"
#define HTTP_CONTENT_TYPE_OGG_VIDEO "video/ogg"
#define HTTP_CONTENT_TYPE_AVI "video/x-msvideo"
#define HTTP_CONTENT_TYPE_MKV "video/x-matroska"
#define HTTP_CONTENT_TYPE_PPT "application/vnd.ms-powerpoint"
#define HTTP_CONTENT_TYPE_PPTX "application/vnd.openxmlformats-officedocument.presentationml.presentation"
#define HTTP_CONTENT_TYPE_DOC "application/msword"
#define HTTP_CONTENT_TYPE_DOCX "application/vnd.openxmlformats-officedocument.wordprocessingml.document"
#define HTTP_CONTENT_TYPE_XLS "application/vnd.ms-excel"
#define HTTP_CONTENT_TYPE_XLSX "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"

// #define HTTP_RSP_STATUS_CODE_OK 200
// #define HTTP_RSP_STATUS_CODE_NO_CONTENT 204
// #define HTTP_RSP_STATUS_CODE_MULTI_STATUS 207
// #define HTTP_RSP_STATUS_CODE_MOVED_PERMANENTLY 301
// #define HTTP_RSP_STATUS_CODE_FOUND 302
// #define HTTP_RSP_STATUS_CODE_SEE_OTHER 303
// #define HTTP_RSP_STATUS_CODE_NOT_MODIFIED 304
// #define HTTP_RSP_STATUS_CODE_TEMPORARY_REDIRECT 307
// #define HTTP_RSP_STATUS_CODE_PERMANENT_REDIRECT 308
// #define HTTP_RSP_STATUS_CODE_NOT_FOUND 404
// #define HTTP_RSP_STATUS_CODE_BAD_REQUEST 400
// #define HTTP_RSP_STATUS_CODE_UNAUTHORIZED 401
// #define HTTP_RSP_STATUS_CODE_FORBIDDEN 403
// #define HTTP_RSP_STATUS_CODE_REQUEST_TIMEOUT 408
// #define HTTP_RSP_STATUS_CODE_INTERNAL_SERVER_ERROR 500
// #define HTTP_RSP_STATUS_CODE_NOT_IMPLEMENTED 501
// #define HTTP_RSP_STATUS_CODE_SERVICE_UNAVAILABLE 503


#define HTTP_RSP_STATUS_OK "200 OK"
#define HTTP_RSP_STATUS_NO_CONTENT "204 No Content"
#define HTTP_RSP_STATUS_MULTI_STATUS "207 Multi-Status"
#define HTTP_RSP_STATUS_MOVED_PERMANENTLY "301 Moved Permanently"
#define HTTP_RSP_STATUS_FOUND "302 Found"
#define HTTP_RSP_STATUS_SEE_OTHER "303 See Other"
#define HTTP_RSP_STATUS_NOT_MODIFIED "304 Not Modified"
#define HTTP_RSP_STATUS_TEMPORARY_REDIRECT "307 Temporary Redirect"
#define HTTP_RSP_STATUS_PERMANENT_REDIRECT "308 Permanent Redirect"
#define HTTP_RSP_STATUS_BAD_REQUEST "400 Bad Request"
#define HTTP_RSP_STATUS_UNAUTHORIZED "401 Unauthorized"
#define HTTP_RSP_STATUS_FORBIDDEN "403 Forbidden"
#define HTTP_RSP_STATUS_NOT_FOUND "404 Not Found"
#define HTTP_RSP_STATUS_REQUEST_TIMEOUT "408 Request Timeout"
#define HTTP_RSP_STATUS_INTERNAL_SERVER_ERROR "500 Internal Server Error"
#define HTTP_RSP_STATUS_NOT_IMPLEMENTED "501 Not Implemented"
#define HTTP_RSP_STATUS_SERVICE_UNAVAILABLE "503 Service Unavailable"


// https://html.spec.whatwg.org/multipage/parsing.html#character-encodings
#define HTTP_CHARSET_ASCII "us-ascii"
#define HTTP_CHARSET_BIG5 "big5"
#define HTTP_CHARSET_EUC_KR "euc-kr"
#define HTTP_CHARSET_GBK "gbk"
#define HTTP_CHARSET_ISO_2022_JP "iso-2022-jp"
#define HTTP_CHARSET_ISO_8859_1 "iso-8859-1"
#define HTTP_CHARSET_ISO_8859_2 "iso-8859-2"
#define HTTP_CHARSET_ISO_8859_7 "iso-8859-7"
#define HTTP_CHARSET_ISO_8859_8 "iso-8859-8"
#define HTTP_CHARSET_ISO_8859_15 "iso-8859-15"
#define HTTP_CHARSET_SHIFT_JIS "shift_jis"
#define HTTP_CHARSET_UTF8 "utf-8"
#define HTTP_CHARSET_UTF16_BE "utf-16be"
#define HTTP_CHARSET_UTF16_LE "utf-16le"
#define HTTP_CHARSET_UTF16_BE_LE "utf-16be/le"
#define HTTP_CHARSET_WINDOWS_874 "windows-874"
#define HTTP_CHARSET_WINDOWS_1250 "windows-1250"
#define HTTP_CHARSET_WINDOWS_1251 "windows-1251"
#define HTTP_CHARSET_WINDOWS_1252 "windows-1252"
#define HTTP_CHARSET_WINDOWS_1254 "windows-1254"
#define HTTP_CHARSET_WINDOWS_1255 "windows-1255"
#define HTTP_CHARSET_WINDOWS_1256 "windows-1256"
#define HTTP_CHARSET_WINDOWS_1257 "windows-1257"
#define HTTP_CHARSET_WINDOWS_1258 "windows-1258"
#define HTTP_CHARSET_X_USER_DEFINED "x-user-defined"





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


typedef enum {
    HTTP_SERVER_EVENT_TYPE_UNKNOWN,
    HTTP_SERVER_EVENT_TYPE_ERROR,
    HTTP_SERVER_EVENT_TYPE_INIT,
    HTTP_SERVER_EVENT_TYPE_STARTUP,
    HTTP_SERVER_EVENT_TYPE_CLIENT_CONNECTED,
    HTTP_SERVER_EVENT_TYPE_CLIENT_DISCONNECTED,
    HTTP_SERVER_EVENT_TYPE_CONTENT_RECEIVED,
    HTTP_SERVER_EVENT_TYPE_SHUTDOWN,
} http_server_event_type_t;

typedef enum {
    HTTP_SERVER_REASON_UNKNOWN,
    HTTP_SERVER_REASON_ALLOC,
    HTTP_SERVER_REASON_INIT_FAILED,
    HTTP_SERVER_REASON_STARTUP_FAILED,
    HTTP_SERVER_REASON_SHUTDOWN_FAILED,
    HTTP_SERVER_REASON_INVALID_STATE,
    HTTP_SERVER_REASON_UNKNOWN_EVENT,
} http_server_failure_reason_t;

typedef struct {
    http_server_event_type_t event_type;
    http_server_failure_reason_t reason;
    code_t error_code;
    void *args;
} http_server_failure_t;

const char *http_req_method_to_str(http_req_method_t method);
const char *http_rsp_code_to_str(http_rsp_code_t code);
bool http_status_code_is_error(http_rsp_code_t code);

http_header_t *http_header_create(char *name, char *value);
void http_header_dispose(http_header_t *header);

void http_headers_init(http_headers_t *self);
code_t http_headers_parse(http_headers_t *self, const char *raw);
http_header_t *http_headers_get(http_headers_t *self, char *key);
char *http_headers_get_value(http_headers_t *self, char *key);
http_header_t *http_headers_set(http_headers_t *self, char *key, char *value);
code_t http_headers_get_iterator(http_headers_t *self, iterator_t *it);
char *http_headers_print(http_headers_t *self);
void http_headers_dispose(http_headers_t *self);

len_t http_calc_content_len(http_msg_t *msg);
bool http_is_complete(http_msg_t *msg);

code_t http_init_content(http_msg_t *self, len_t content_len, bool set_content_len_hdr);
code_t http_receive_content(http_msg_t *self, void *pdata, len_t chunk_size);

// void http_req_dispose(http_req_t *self);
// void http_rsp_dispose(http_rsp_t *self);
// code_t http_rsp_init_content(http_rsp_t *self, len_t content_len);
// code_t http_rsp_receive_content(http_rsp_t *self, void *pdata, len_t chunk_size);

void url_init(url_t *url);
code_t url_parse(const char *url, url_t *result);
int url_print(url_t *url, char **output);
void url_dispose(void *impl);
code_t url_encode(const char *input, char **output);
code_t url_decode(const char *input, char **output);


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
char *http_server_print_state(http_server_t *self);
code_t http_server_start(http_server_t *self);
code_t http_server_reg_route(http_server_t *self, http_req_method_t method, char *path, 
    void(*handler)(http_server_t *server, http_conn_t *client, void *context), void *context);
code_t http_server_unreg_route(http_server_t *self, http_req_method_t method, char *path);
void http_server_error(http_server_t *self, code_t error_code, http_server_event_type_t event, 
    http_server_failure_reason_t reason, void *args);
code_t http_server_stop(http_server_t *self);
code_t http_server_update(http_server_t *self);
code_t http_server_dispose(http_server_t *self);
#endif

#endif
