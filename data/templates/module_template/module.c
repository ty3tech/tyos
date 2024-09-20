#include "t3/modules/TEMPLATE/module.h"

template_module_t mod = { 
    .base = { 
        .id = TEMPLATE_MODULE_ID, 
        .start = NULL, 
        .stop = NULL,
    } 
};


static code_t __module_load() {
    // mod.base.sys will be initialized at this point and any additional loading can be done
    return CODE_SUCCESS;
}


__attribute__((constructor)) static void __register_module() {
    debug("loading template_module %x", mod.base.id);
    mod.base.impl = &mod;
    mod.base.load = &__module_load;
    mod.base.init = &template_init;
    mod.base.start = &template_start;
    mod.base.get_comm_streams = &template_get_streams;
    mod.base.stop = &template_stop;
    mod.base.update = &template_update;
    
    module_register((module_reg_t){
        .module = &mod.base,
    });
}