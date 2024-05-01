#include "t3/modules/comm/module.h"

comm_module_t mod = { 
    .base = { 
        .id = 0xc01d, 
        .stop = NULL,
    } 
};


module_t *module_load() {
    debug("loading comm_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &comm_init;
    mod.base.start = &comm_start;
    // mod_inst.base.stop = &module_halt;
    mod.base.update = &comm_update;
    mod.base.get_comm_streams = &comm_get_streams;
    
    return &mod.base;
}