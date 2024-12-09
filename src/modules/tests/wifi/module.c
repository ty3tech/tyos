#include "t3/modules/tests/wifi/module.h"


static code_t __module_load() {
    debug("loading wifi_module %x", wifi_module.base.id);
    wifi_module.base.impl = &wifi_module;
    wifi_module.base.init = &wifi_init;
    wifi_module.base.start = &wifi_start;
    wifi_module.base.get_comm_streams = &wifi_get_streams;
    wifi_module.base.stop = &wifi_stop;
    wifi_module.base.update = &wifi_update;
    wifi_module.base.dispose = &wifi_dispose;
    
    return CODE_SUCCESS;
}


wifi_module_t wifi_module = { 
    .base = { 
        debug_name_init("wifi_module")
        .id = ID_MOD_WIFI_TEST_VAL,
        .load = &__module_load
    } 
};


#ifndef T3_CONFIGURE_ENV
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &wifi_module.base,
    });
}
#endif