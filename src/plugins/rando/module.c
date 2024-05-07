#include "t3/plugins/rando/module.h"


rando_module_t mod = { 
    .base = { 
        .id = 0xdead, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading rando_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &rando_init;
    mod.base.start = &rando_start;
    mod.base.stop = &rando_stop;
    mod.base.update = &rando_update;
    
    return &mod.base;
}