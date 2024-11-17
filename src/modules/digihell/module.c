#include "t3/modules/digihell/module.h"
#include "t3/core/log.h"


digihell_module_t mod = { 
    .base = { 
        .id = 0xdead, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading digihell_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &digihell_init;
    mod.base.start = &digihell_start;
    mod.base.get_comm_streams = &digihell_get_streams;
    mod.base.stop = &digihell_stop;
    mod.base.update = &digihell_update;

    return &mod.base;
}

