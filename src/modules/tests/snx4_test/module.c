#include "t3/modules/tests/snx4_test/module.h"

snx4_test_module_t snx4_test_module = { 
    .base = { 
        debug_name_init("snx4_test_module")
        .id = SNx4165_TEST_ID_VAL, 
        .start = NULL, 
        .stop = NULL,
    } 
};

static code_t __module_load() {
    // mod.base.sys will be initialized at this point and any additional loading can be done
    snx4_test_module.base.impl = &snx4_test_module;
    snx4_test_module.base.load = &__module_load;
    snx4_test_module.base.init = &snx4_test_init;
    snx4_test_module.base.start = &snx4_test_start;
    snx4_test_module.base.get_comm_streams = &snx4_test_get_streams;
    snx4_test_module.base.stop = &snx4_test_stop;
    snx4_test_module.base.update = &snx4_test_update;

    return CODE_SUCCESS;
}

#ifndef T3_CONFIGURE_ENV
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &snx4_test_module.base,
    });
}
#endif
