#include "t3/modules/menu/module.h"

menu_module_t mod_inst = { 
    .base = { 
        .id = 0xfead, 
        .start = NULL, 
        .stop = NULL ,
    } 
};


module_t *module_load() {
    debug("loading menu_module %x", mod_inst.base.id);
    mod_inst.base.impl = &mod_inst;
    mod_inst.base.init = &menu_init;
    // mod_inst.base.start = &module_run;
    // mod_inst.base.stop = &module_halt;
    mod_inst.base.update = &menu_update;
    
    return &mod_inst.base;
}