#include "t3/modules/gui_test/module.h"

gui_test_module_t mod = { 
    .base = { 
        .id = gui_test_MODULE_ID, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading gui_test_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &gui_test_init;
    mod.base.start = &gui_test_start;
    mod.base.get_comm_streams = &gui_test_get_streams;
    mod.base.stop = &gui_test_stop;
    mod.base.update = &gui_test_update;
    
    return &mod.base;
}