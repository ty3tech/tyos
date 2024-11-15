#include "env.h"
#include "t3/sys/os.h"
// #include "t3/modules/tests/snx4_test/module.h"
#include "t3/modules/tests/blink/module.h"
// #include "t3/modules/tests/unit_test/module.h"
// #include "t3/modules/tests/wifi/module.h"



void configure_env() {
    // module_register((module_reg_t){
    //     .module = &wifi_module.base,
    // });
    module_register((module_reg_t){
        .module = &blink_mod.base
    });
    // module_register((module_reg_t){
    //     .module = &unit_test_mod.base
    // });
}