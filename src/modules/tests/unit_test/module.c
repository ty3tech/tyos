#include "t3/modules/tests/unit_test/module.h"



static code_t __module_load() {
    // unit_test_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading unit_test_module %x", unit_test_mod.base.id);
    unit_test_mod.base.impl = &unit_test_mod;
    unit_test_mod.base.init = unit_test_init;
    unit_test_mod.base.start = unit_test_start;
    unit_test_mod.base.get_comm_streams = unit_test_get_streams;
    unit_test_mod.base.stop = unit_test_stop;
    unit_test_mod.base.update = unit_test_update;

    return CODE_SUCCESS;
}

unit_test_module_t unit_test_mod = { 
    .base = { 
        debug_name_init("unit_test_module")
        .id = ID_MOD_UNIT_TEST_VAL, 
        .load = __module_load,
        .requirements = (module_requirement_t[]) {
            
        }
    } 
};


#ifndef T3_CONFIGURE_ENV
// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &unit_test_module_t.base,
    });
}
#endif