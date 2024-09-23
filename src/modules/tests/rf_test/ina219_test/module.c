#include "t3/modules/ina219_test/module.h"

ina219_test_module_t mod = { 
    .base = { 
        .id = 0x00, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading ina219_test_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &ina219_test_init;
    mod.base.start = &ina219_test_start;
    mod.base.get_comm_streams = &ina219_test_get_streams;
    mod.base.stop = &ina219_test_stop;
    mod.base.update = &ina219_test_update;
    
    return &mod.base;
}