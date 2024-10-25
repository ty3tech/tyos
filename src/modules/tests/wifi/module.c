#include "t3/modules/tests/wifi/module.h"

wifi_module_t mod = { 
    .base = { 
        .id = 0,  // TODO: how to reference const id's
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading wifi_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &wifi_init;
    mod.base.start = &wifi_start;
    mod.base.get_comm_streams = &wifi_get_streams;
    mod.base.stop = &wifi_stop;
    mod.base.update = &wifi_update;
    
    return &mod.base;
}