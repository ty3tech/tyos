#include "t3/modules/cli_table_test/module.h"


static code_t __module_load(module_t *self) {
    debug("loading cli_table_test_module %x", cli_table_test_mod.base.id);
    cli_table_test_mod.base.impl = &cli_table_test_mod;
    cli_table_test_mod.base.init = cli_table_test_init;
    cli_table_test_mod.base.start = cli_table_test_start;
    cli_table_test_mod.base.enable = cli_table_test_enable;
    cli_table_test_mod.base.update = cli_table_test_update;
    cli_table_test_mod.base.get_comm_streams = cli_table_test_get_streams;
    cli_table_test_mod.base.stop = cli_table_test_stop;
    cli_table_test_mod.base.dispose = cli_table_test_dispose;

    return CODE_SUCCESS;
}


cli_table_test_module_t cli_table_test_mod = {
    .base = {
        debug_name_init("cli_table_test_module")
        .id = ID_MOD_CLI_TABLE_TEST_VAL,
        .load = __module_load,
        .requirements = (module_requirement_t[]) {

        }
    }
};


// registers the module automatically on system startup
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &cli_table_test_mod.base,
    });
}
