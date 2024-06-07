#include "t3/modules/sensortive/module.h"
#include "t3/log.h"
#include "t3/time.h"
#include "t3/net/scan.h"

static void __start_wifi_scan(void *state);


static wifi_scanner_t __wifi_scanner;
wifi_scan_result_t *__last_result;
id32_t __restart_func_id = 0;

static void __print_scan_result(wifi_scan_result_t *result) {
    debug("[scan result] ssid: %s rssi: %4d chan: %3d mac: %02x:%02x:%02x:%02x:%02x:%02x sec: %u",
        __last_result->ssid, __last_result->rssi, __last_result->channel,
        __last_result->bssid[0], __last_result->bssid[1], __last_result->bssid[2], 
        __last_result->bssid[3], __last_result->bssid[4], __last_result->bssid[5],
        __last_result->auth_mode);
}

static void __motion_sensor_activated(void *sender, void *args) {
    sensor_t *sensor = args;
    debug("sensor activated!");
}

static void __on_wifi_scan_result(wifi_scanner_t *scanner, wifi_scan_result_t *result) {
    if (scanner->config.update_mode == WIFI_UPDATE_MODE_IRQ) {
        // careful, we are on an interrupt context and can't do much here
        __last_result = result;
    } else {
        // safe to log in polling mode as we are on the main thread
        __print_scan_result(result);
    }
}

static void __on_wifi_scan_finished(wifi_scanner_t *scanner) {
    debug("scan finished, restarting in 5 seconds");

    __restart_func_id = os_reg_timed_func(to_ticks(5, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
}


static void __start_wifi_scan(void *state) {
    info("starting wifi scan");
    wifi_scanner_start(&__wifi_scanner, __on_wifi_scan_result, __on_wifi_scan_finished);
}

static void __motion_sensor_deactivated(void *sender, void *args) {
    sensor_t *sensor = args;
    debug("sensor deactivated!");
}

static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t sensortive_init() {
    debug("initializing sensors");

    sensor_config_t config = {
        .trigger_pin = board_claim_pin(sys.board, 15),
        .deactivate_delay = to_ticks(1, TIME_PREC_S)
    };
    // sensor_init(&mod.motion_sensor, config);
    // event_subscribe(&mod.motion_sensor.on_activated, &__motion_sensor_activated);
    // event_subscribe(&mod.motion_sensor.on_deactivated, &__motion_sensor_deactivated);

    __init_comm();

    debug("initializing wifi scanner");
    wifi_scanner_init(&__wifi_scanner);
    __wifi_scanner.config.scan_type = SCAN_TYPE_ACTIVE;
    __wifi_scanner.config.update_mode = WIFI_UPDATE_MODE_IRQ;
    strcpy(__wifi_scanner.config.ssid, "whatamesh");
    __wifi_scanner.config.ssid_len = strlen("whatamesh");
    __start_wifi_scan(&__wifi_scanner);

    return CODE_SUCCESS;
}

code_t sensortive_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;
    
    return CODE_SUCCESS;
}

code_t sensortive_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t sensortive_update() {
    // TODO: called every frame while the module is still running
    if (__last_result != NULL) {
        __print_scan_result(__last_result);
        __last_result = NULL;
    }

    // sensor_update(&mod.motion_sensor);

    if (__wifi_scanner.scan_in_progress) {
        wifi_scanner_update(&__wifi_scanner);
    }

    return CODE_SUCCESS;
}

code_t sensortive_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}