#include "t3/modules/sensortive/module.h"
#include "t3/log.h"
#include "t3/time.h"
#include "t3/net/scan.h"
#include "t3/net/wifi_client.h"

#define WIFI_SSID "whatamesh"
#define SCAN_RETRY_DELAY_S 5


static void __start_wifi_scan(void *state);


static wifi_scanner_t __wifi_scanner;
static wifi_client_t __wifi_client;
wifi_access_point_t __last_result;
static bool __new_result = false;
id32_t __restart_func_id = 0;

static void __join_ap(wifi_access_point_t *ap) {
    code_t result = wifi_client_join_ap(&__wifi_client, ap, str(WIFI_PWD));

    if (result == CODE_SUCCESS) {
        debug("successfully connected to whatamesh!");
    } else {
        error(CODE_ERROR, "failed to connect to whatamesh network");

        __restart_func_id = os_reg_timed_func(to_ticks(SCAN_RETRY_DELAY_S, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
    }
}

static void __print_scan_result(wifi_access_point_t *ap) {
    debug("[scan result] ssid: %s rssi: %4d chan: %3d mac: %02x:%02x:%02x:%02x:%02x:%02x sec: %u",
        ap->ssid.text, ap->rssi, ap->channel,
        ap->bssid[0], ap->bssid[1], ap->bssid[2], 
        ap->bssid[3], ap->bssid[4], ap->bssid[5],
        ap->auth_caps);

    if (!strcmp(ap->ssid.text, WIFI_SSID)) {
        debug("found whatamesh network, connecting...");
        if (__wifi_scanner.state == WIFI_SCAN_STATE_SCANNING) {
            wifi_scanner_stop(&__wifi_scanner);
            os_stop_timed_func(__restart_func_id);
        }

        __join_ap(ap);
    }
}

static void __motion_sensor_activated(void *sender, void *args) {
    sensor_t *sensor = args;
    debug("sensor activated!");
}

static void __on_wifi_scan_result(wifi_scanner_t *scanner, wifi_access_point_t result) {
    __last_result = result;
    if (scanner->config.update_mode != WIFI_UPDATE_MODE_IRQ) {
        // safe to log in polling mode as we are on the main thread
        __print_scan_result(&__last_result);
    } else {
        __new_result = true;
    }
}

static void __on_wifi_scan_finished(wifi_scanner_t *scanner) {
    debug("scan finished, restarting in 5 seconds");

    __restart_func_id = os_reg_timed_func(to_ticks(SCAN_RETRY_DELAY_S, TIME_PREC_S), 0, __start_wifi_scan, &__wifi_scanner);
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
    wifi_client_init(&__wifi_client);
    
    wifi_scanner_init(&__wifi_scanner);
    __wifi_scanner.config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    __wifi_scanner.config.update_mode = WIFI_UPDATE_MODE_IRQ;
    // strcpy(__wifi_scanner.config.ssid, "whatamesh");
    // __wifi_scanner.config.ssid_len = strlen("whatamesh");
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
    if (__new_result) {
        __new_result = false;
        __print_scan_result(&__last_result);
    }

    // sensor_update(&mod.motion_sensor);

    wifi_scanner_update(&__wifi_scanner);

    return CODE_SUCCESS;
}

code_t sensortive_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}