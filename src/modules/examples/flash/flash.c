#include "t3/modules/examples/flash/module.h"



code_t flash_example_init() {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    return CODE_SUCCESS;
}

code_t flash_example_get_streams(stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t flash_example_start() {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t flash_example_update() {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t flash_example_stop() {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t flash_example_dispose() {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}