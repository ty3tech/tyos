#include "t3/modules/template/module.h"


static proc_t __module_proc = {0};


static code_t __module_load(module_t *self) {
    // template_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading template_module %x", template_mod.base.id);
    template_mod.base.impl = &template_mod;
    template_mod.base.init = template_init;
    template_mod.base.start = template_start;
    template_mod.base.enable = template_enable;
    template_mod.base.update = template_update;
    template_mod.base.get_comm_streams = template_get_streams;
    template_mod.base.stop = template_stop;
    template_mod.base.dispose = template_dispose;

    return CODE_SUCCESS;
}


template_module_t template_mod = { 
    .base = { 
        debug_name_init("template_module")
        .id = ID_MOD_TEMPLATE_VAL, 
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
        .module = &template_mod.base,
    });
}
STARTUP_TASK(__register_module, PRIORITY_MIN, NULL);