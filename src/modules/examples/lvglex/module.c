#include "t3/modules/examples/lvglex/module.h"



static code_t __module_load() {
    // lvglex_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading lvglex_module %x", lvglex_mod.base.id);
    lvglex_mod.base.impl = &lvglex_mod;
    lvglex_mod.base.init = lvglex_init;
    lvglex_mod.base.start = lvglex_start;
    lvglex_mod.base.enable = lvglex_enable;
    lvglex_mod.base.update = lvglex_update;
    lvglex_mod.base.get_comm_streams = lvglex_get_streams;
    lvglex_mod.base.stop = lvglex_stop;
    lvglex_mod.base.dispose = lvglex_dispose;

    return CODE_SUCCESS;
}


lvglex_module_t lvglex_mod = { 
    .base = { 
        debug_name_init("lvglex_module")
        .id = ID_MOD_LVGLEX_VAL,
        .load = __module_load,
        .requirements = (module_requirement_t[]) {
            
        }
    } 
};


// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
static void __register_module(void *args) {
    module_register((module_reg_t){
        .module = &lvglex_mod.base,
    });
}
STARTUP_TASK(__register_module, PRIORITY_MIN, NULL);