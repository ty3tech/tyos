#include "t3/modules/TEMPLATE/module.h"

menu_module_t mod = { 
    .base = { 
        .id = 0xfead, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading template_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.init = &menu_init;
    mod.base.start = &menu_start;
    mod.base.stop = &menu_exit;
    mod.base.update = &menu_update;
    
    return &mod.base;
}