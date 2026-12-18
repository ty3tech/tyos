#include "t3/modules/tests/display_test/module.h"



static code_t __module_load(module_t *self) {
    debug("loading display_test_module %x", display_test_mod.base.id);
    display_test_mod.base.impl = &display_test_mod;
    display_test_mod.base.init = &display_test_init;
    display_test_mod.base.start = &display_test_start;
    display_test_mod.base.get_comm_streams = &display_test_get_streams;
    display_test_mod.base.stop = &display_test_stop;
    display_test_mod.base.update = &display_test_update;
    display_test_mod.base.enable = &display_test_enable;
    
    return CODE_SUCCESS;
}

display_test_module_t display_test_mod = { 
    .base = { 
        debug_name_init("display_test_module")
        .id = DISPLAY_TEST_MODULE_ID_VAL, 
        .load = __module_load,
    } 
};


// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
// __attribute__((constructor)) static void __register_module() {
//     module_register((module_reg_t){
//         .module = &display_test_mod.base,
//     });
// }
static void __register_module(void *args) {
    module_register((module_reg_t){
        .module = &display_test_mod.base,
    });
}
STARTUP_TASK(__register_module, PRIORITY_MIN, NULL);