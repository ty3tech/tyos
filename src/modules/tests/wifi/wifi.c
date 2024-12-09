#include "t3/modules/tests/wifi/module.h"
#include "t3/core/log.h"
#include "t3/core/mem.h"
#include "t3/core/time.h"
#include "t3/net/wifi_scan.h"
#include "t3/net/wifi_client.h"
#include "t3/net/http.h"

#define TIMED_FUNC_DELAY_SEC 3



// id32_t restart_func_id = 0;


//======== MODULE ========//
static void *__init_syscomm() {
    // TODO: init comm components, messages, etc.
    return NULL;
}

#if TEST_ENABLE_MOTION_SENSOR
static void *__motion_sensor_activated(event_t *event, void *sender, void *args, void *state) {
    sensor_t *sensor = args;
    debug("sensor activated!");
    return NULL;
}

static void *__motion_sensor_deactivated(event_t *event, void *sender, void *args, void *state) {
    sensor_t *sensor = args;
    debug("sensor deactivated!");
    return NULL;
}
#endif

code_t wifi_init() {
    __init_syscomm();

#if TEST_ENABLE_MOTION_SENSOR
    debug("initializing sensors");
    sensor_config_t config = {
        .trigger_pin = board_claim_pin(sys.board, 15),
        .deactivate_delay = to_ticks(1, TIME_PREC_S)
    };
    sensor_init(&wifi_module.motion_sensor, config);
    event_subscribe(&wifi_module.motion_sensor.on_activated, &__motion_sensor_activated, NULL);
    event_subscribe(&wifi_module.motion_sensor.on_deactivated, &__motion_sensor_deactivated, NULL);
#endif

#if TEST_ENABLE_WIFI_CLIENT
    init_wifi_client_test();
#endif

#if TEST_ENABLE_AP_SCAN
    init_ap_scan_test();
#endif

#if TEST_ENABLE_HTTP_CLIENT
    init_http_client_test();
#endif

#if TEST_ENABLE_HTTP_SERVER
    init_http_server_test();
#endif

    // irq_t *irq = board_get_irq_type(sys.board, IRQ_TYPE_GPIO, 15);
    // actor_queue_t *queue;
    // actor_queue_add_irq(irq, IRQ_PRIORITY_USER_DEF, queue);

    return CODE_SUCCESS;
}

code_t wifi_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_SUCCESS;
}

code_t wifi_start() {
    



#if TEST_ENABLE_WIFI_CLIENT && !TEST_ENABLE_AP_SCAN
    wifi_client_test_connect();
#elif TEST_ENABLE_AP_SCAN
    start_wifi_scan(NULL);
#else
#error "no wifi test enabled"
#endif
    // TODO: called on first frame when the module should start functioning


    return CODE_SUCCESS;
}

code_t wifi_update() {
    // TODO: called every frame while the module is still running
#if TEST_ENABLE_MOTION_SENSOR
    sensor_update(&wifi_module.motion_sensor);
#endif

#if TEST_ENABLE_AP_SCAN
    update_ap_scan_test();
#endif

#if TEST_ENABLE_TCP_CLIENT
    update_tcp_client_test();
#endif

#if TEST_ENABLE_WIFI_CLIENT
    update_wifi_client_test();
#endif

#if TEST_ENABLE_HTTP_CLIENT
    update_http_client_test();
#endif

#if TEST_ENABLE_HTTP_SERVER
    update_http_server_test();
#endif

    // if (__http_client.req.state == HTTP_REQ_STATE_COMPLETED) {
        
    //     debug("http request completed with content:\n%s", __http_client.rsp.content.read_to_end(&__http_client.rsp.content));
    //     http_client_reset(&__http_client, false);
    //     os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __make_http_req, &__http_client);
    // }

    return CODE_SUCCESS;
}

code_t wifi_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    code_t result = CODE_SUCCESS;
#if TEST_ENABLE_HTTP_SERVER
    result = try(stop_http_server_test());
#endif

    return result;
}

code_t wifi_dispose() {
    code_t result = CODE_SUCCESS;
#if TEST_ENABLE_HTTP_SERVER
    result = try(dispose_http_server_test());
#endif

    return result;
}