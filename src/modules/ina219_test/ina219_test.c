#include "t3/modules/ina219_test/module.h"


static void __init_comm() {
    // TODO: init comm components, messages, etc.
}


code_t ina219_test_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    __init_comm();
    return CODE_SUCCESS;
}

code_t ina219_test_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    send = NULL;
    recv = NULL;
    
    return CODE_SUCCESS;
}

code_t ina219_test_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t ina219_test_update() {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t ina219_test_stop() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}