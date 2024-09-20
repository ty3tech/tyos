#include "t3/modules/tests/snx4_test/module.h"

snx4_test_module_t mod = { 
    .base = { 
        .id = SNx4165_TEST_ID_VAL, 
        .start = NULL, 
        .stop = NULL,
    } 
};

static code_t __module_load() {
    // mod.base.sys will be initialized at this point and any additional loading can be done
    return CODE_SUCCESS;
}

__attribute__((constructor)) static void __register_module() {
    mod.base.impl = &mod;
    mod.base.load = &__module_load;
    mod.base.init = &snx4_test_init;
    mod.base.start = &snx4_test_start;
    mod.base.get_comm_streams = &snx4_test_get_streams;
    mod.base.stop = &snx4_test_stop;
    mod.base.update = &snx4_test_update;

    module_register((module_reg_t){
        .module = &mod.base,
    });
}

