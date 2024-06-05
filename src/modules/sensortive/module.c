#include "t3/modules/sensortive/module.h"

sensortive_module_t mod = { 
    .base = { 
        .id = 0,  // TODO: how to reference const id's
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading sensortive_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &sensortive_init;
    mod.base.start = &sensortive_start;
    mod.base.get_comm_streams = &sensortive_get_streams;
    mod.base.stop = &sensortive_stop;
    mod.base.update = &sensortive_update;
    
    return &mod.base;
}