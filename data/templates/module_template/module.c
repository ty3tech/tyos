#include "t3/modules/TEMPLATE/module.h"

template_module_t mod = { 
    .base = { 
        .id = TEMPLATE_MODULE_ID, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading template_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &template_init;
    mod.base.start = &template_start;
    mod.base.get_comm_streams = &template_get_streams;
    mod.base.stop = &template_stop;
    mod.base.update = &template_update;
    
    return &mod.base;
}