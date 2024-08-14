#include "t3/modules/rf_test/module.h"

rf_test_module_t mod = { 
    .base = { 
        .id = 0, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading rf_test_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &rf_test_init;
    mod.base.start = &rf_test_start;
    mod.base.get_comm_streams = &rf_test_get_streams;
    mod.base.stop = &rf_test_stop;
    mod.base.update = &rf_test_update;
    
    return &mod.base;
}