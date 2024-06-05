#include "t3/modules/sensortive/module.h"
#include "t3/log.h"


static void __motion_sensor_activated(void *sender, void *args) {
    sensor_t *sensor = args;
    debug("sensor activated!");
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
    sensor_init(&mod.motion_sensor, config);
    event_subscribe(&mod.motion_sensor.on_activated, &__motion_sensor_activated);
    event_subscribe(&mod.motion_sensor.on_deactivated, &__motion_sensor_deactivated);

    __init_comm();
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
    sensor_update(&mod.motion_sensor);

    return CODE_SUCCESS;
}

code_t sensortive_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}