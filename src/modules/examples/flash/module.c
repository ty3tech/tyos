#include "t3/modules/examples/flash/module.h"



static code_t __module_load() {
    // flash_example_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading flash_example_module %x", flash_example_mod.base.id);
    flash_example_mod.base.impl = &flash_example_mod;
    flash_example_mod.base.init = flash_example_init;
    flash_example_mod.base.start = flash_example_start;
    flash_example_mod.base.update = flash_example_update;
    flash_example_mod.base.get_comm_streams = flash_example_get_streams;
    flash_example_mod.base.stop = flash_example_stop;
    flash_example_mod.base.dispose = flash_example_dispose;

    return CODE_SUCCESS;
}


flash_example_module_t flash_example_mod = { 
    .base = { 
        debug_name_init("flash_example_module")
        .id = FLASH_EXAMPLE_MODULE_ID_VAL, 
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
        .module = &flash_example_module_t.base,
    });
}