#include "t3/modules/tests/snx4_test/module.h"

snx4_test_module_t mod = { 
    .base = { 
        .id = SNx4165_TEST_ID_VAL, 
        .start = NULL, 
        .stop = NULL,
    } 
};

__attribute__((constructor)) static void __register_module() {
    mod.base.impl = &mod;
    mod.base.init = &snx4_test_init;
    mod.base.start = &snx4_test_start;
    mod.base.get_comm_streams = &snx4_test_get_streams;
    mod.base.stop = &snx4_test_stop;
    mod.base.update = &snx4_test_update;

    module_register((module_reg_t){
        .module = &mod.base,
    });
}

module_t *module_load() {
    debug("loading snx4_test %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &snx4_test_init;
    mod.base.start = &snx4_test_start;
    mod.base.get_comm_streams = &snx4_test_get_streams;
    mod.base.stop = &snx4_test_stop;
    mod.base.update = &snx4_test_update;

    return &mod.base;
}