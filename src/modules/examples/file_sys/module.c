#include "t3/modules/examples/file_sys/module.h"



static code_t __module_load() {
    // file_sys_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading file_sys_module %x", file_sys_mod.base.id);
    file_sys_mod.base.impl = &file_sys_mod;
    file_sys_mod.base.init = file_sys_init;
    file_sys_mod.base.start = file_sys_start;
    file_sys_mod.base.enable = file_sys_enable;
    file_sys_mod.base.update = file_sys_update;
    file_sys_mod.base.get_comm_streams = file_sys_get_streams;
    file_sys_mod.base.stop = file_sys_stop;
    file_sys_mod.base.dispose = file_sys_dispose;

    return CODE_SUCCESS;
}


file_sys_module_t file_sys_mod = { 
    .base = { 
        debug_name_init("file_sys_module"),
        .id = FILE_SYS_MOD_ID_VAL,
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
        .module = &file_sys_mod.base,
    });
}