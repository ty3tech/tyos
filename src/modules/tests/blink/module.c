#include "t3/modules/tests/blink/module.h"
#include "t3/core/time.h"
#include "t3/core/log.h"
#include "t3/io/board.h"
#include "t3/sys/kernel.h"



static code_t __module_load() {
    // mod.base.sys will be initialized at this point and any additional loading can be done
    blink_mod.base.impl = &blink_mod;
    blink_mod.base.init = &blink_init;
    blink_mod.base.start = &blink_start;
    blink_mod.base.get_comm_streams = &blink_get_streams;
    blink_mod.base.stop = &blink_stop;
    blink_mod.base.update = &blink_update;

    return CODE_SUCCESS;
}



blink_mod_t blink_mod = { 
    .base = { 
        debug_name_init("blink_module")
        .id = MOD_ID_BLINK_VAL, 
        .load = __module_load,
        .requirements = (module_requirement_t[]){
            {
                debug_name_init("blink_led"),
                .is_optional = false,
                .req_count = 1,
                .req_type = MOD_REQ_GPIO,
                .req_id = BLINK_REQ_LED
            }
        }
    } 
};


#ifndef T3_CONFIGURE_ENV
// registers the module automatically on system startup
// only use this method if the module is not being loaded dynamically
// using environment config, otherwise it will be registered twice!
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &blink_mod.base,
    });
}
#endif