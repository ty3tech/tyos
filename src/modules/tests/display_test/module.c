#include "t3/modules/tests/display_test/module.h"



static code_t __module_load() {
    debug("loading display_test_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &display_test_init;
    mod.base.start = &display_test_start;
    mod.base.get_comm_streams = &display_test_get_streams;
    mod.base.stop = &display_test_stop;
    mod.base.update = &display_test_update;
    mod.base.enable = &display_test_enable;
    
    return CODE_SUCCESS;
}

display_test_module_t mod = { 
    .base = { 
        debug_name_init("display_test_module"),
        .id = DISPLAY_TEST_MODULE_ID_VAL, 
        .load = __module_load,
    } 
};


// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &mod.base,
    });
}