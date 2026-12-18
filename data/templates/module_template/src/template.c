#include "t3/modules/template/module.h"



code_t template_init(module_t *self, module_reg_t *reg) {
    // TODO: initialize any components, allocate any memory etc. that the module will need to run
    return CODE_SUCCESS;
}

code_t template_get_streams(module_t *self, stream_t **send, stream_t **recv) {
    // TODO: assign comm components to the provided stream refs
    *send = NULL;
    *recv = NULL;

    return CODE_UNIMPLEMENTED;
}

code_t template_start(module_t *self) {
    // TODO: called on first frame when the module should start functioning
    return CODE_SUCCESS;
}

code_t template_enable(module_t *self, bool enabled) {
    // TODO: called when the system is suspending or resuming the module
    // this is a good place to enable or disable any hardware components
    // or other resources that are not needed when the module is not running
    // this is also a good place to start or stop any threads that are not needed
    // when the module is not running
    return CODE_SUCCESS;
}

code_t template_update(module_t *self) {
    // TODO: called every frame while the module is still running
    return CODE_SUCCESS;
}

code_t template_stop(module_t *self) {
    // TODO: called before the module is stopped, used to stop any running processes 
    // but should leave the module in a state where it can be started again
    return CODE_SUCCESS;
}

code_t template_dispose(module_t *self) {
    // TODO: called before the module is unloaded, used to clean up any used resources
    return CODE_SUCCESS;
}