#pragma once

#include "ids.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"
#include "t3/sys/kernel.h"
#include "t3/sys/messages.h"
#include "t3/io/uart.h"
#include "t3/io/sensors.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/net/wifi_scan.h"
#include "t3/net/wifi_client.h"
#include "t3/net/http.h"


typedef struct {
    module_t base;
    sensor_t motion_sensor;
} wifi_module_t;


extern wifi_module_t wifi_module;

extern wifi_ap_scanner_t wifi_scanner;
extern wifi_client_t wifi_client;
// extern id32_t restart_func_id;


code_t wifi_init();
code_t wifi_get_streams(stream_t **send, stream_t **recv);
code_t wifi_start();
code_t wifi_update();
code_t wifi_stop();
code_t wifi_dispose();

void init_wifi_client_test();
void update_wifi_client_test();
void wifi_client_test_connect();
code_t wifi_client_test_join_ap(wifi_access_point_t *ap);

void init_ap_scan_test();
void update_ap_scan_test();
void start_wifi_scan(void *state);

void init_http_server_test();
void update_http_server_test();
void start_http_server_test();
code_t stop_http_server_test();
code_t dispose_http_server_test();

void init_http_client_test();
void update_http_client_test();
void start_http_client_test();

void init_tcp_client_test();
void update_tcp_client_test();
