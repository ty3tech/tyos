#include "t3/modules/tests/display_test/module.h"

display_test_module_t mod = { 
    .base = { 
        .id = DISPLAY_TEST_MODULE_ID_VAL, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading display_test_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &display_test_init;
    mod.base.start = &display_test_start;
    mod.base.get_comm_streams = &display_test_get_streams;
    mod.base.stop = &display_test_stop;
    mod.base.update = &display_test_update;
    
    return &mod.base;
}