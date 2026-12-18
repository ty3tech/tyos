#include "t3/modules/tsh/module.h"



static code_t __module_load(module_t *self) {
    // tsh.base.sys will be initialized at this point and any additional loading can be done
    debug("loading tsh_module %x", tsh.base.id);
    tsh.base.impl = &tsh;
    tsh.base.init = tsh_init;
    tsh.base.start = tsh_start;
    tsh.base.enable = tsh_enable;
    tsh.base.update = tsh_update;
    tsh.base.get_comm_streams = tsh_get_streams;
    tsh.base.stop = tsh_stop;
    tsh.base.dispose = tsh_dispose;

    return CODE_SUCCESS;
}


tsh_module_t tsh = { 
    .base = { 
        debug_name_init("tsh_module")
        .id = ID_MOD_TSH_VAL, 
        .load = __module_load,
        .requirements = (module_requirement_t[]) {
            
        }
    } 
};


// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &tsh.base,
        .name = "tsh",
    });
}