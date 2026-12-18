#include "t3/modules/spi_loopback/module.h"


static proc_t __module_proc = {0};


static code_t __module_load(module_t *self) {
    // spi_loopback_mod.base.sys will be initialized at this point and any additional loading can be done
    debug("loading spi_loopback_module %x", spi_loopback_mod.base.id);
    spi_loopback_mod.base.impl = &spi_loopback_mod;
    spi_loopback_mod.base.init = spi_loopback_init;
    spi_loopback_mod.base.start = spi_loopback_start;
    spi_loopback_mod.base.enable = spi_loopback_enable;
    spi_loopback_mod.base.update = spi_loopback_update;
    spi_loopback_mod.base.get_comm_streams = spi_loopback_get_streams;
    spi_loopback_mod.base.stop = spi_loopback_stop;
    spi_loopback_mod.base.dispose = spi_loopback_dispose;

    return CODE_SUCCESS;
}


spi_loopback_module_t spi_loopback_mod = { 
    .base = { 
        debug_name_init("spi_loopback_module")
        .id = ID_MOD_SPI_LOOPBACK_VAL, 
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
        .module = &spi_loopback_mod.base,
    });
}
STARTUP_TASK(__register_module, PRIORITY_MIN, NULL);