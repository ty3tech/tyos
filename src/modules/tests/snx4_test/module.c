#include "t3/modules/tests/snx4_test/module.h"



static code_t __module_load() {
    // mod.base.sys will be initialized at this point and any additional loading can be done
    snx4_test_module.base.impl = &snx4_test_module;
    snx4_test_module.base.load = &__module_load;
    snx4_test_module.base.init = &snx4_test_init;
    snx4_test_module.base.start = &snx4_test_start;
    snx4_test_module.base.get_comm_streams = &snx4_test_get_streams;
    snx4_test_module.base.stop = &snx4_test_stop;
    snx4_test_module.base.update = &snx4_test_update;

    return CODE_SUCCESS;
}

#ifndef T3_CONFIGURE_ENV
__attribute__((constructor)) static void __register_module() {
    module_register((module_reg_t){
        .module = &snx4_test_module.base,
    });
}
#endif


snx4_test_module_t snx4_test_module = { 
    .base = { 
        debug_name_init("snx4_test_module")
        .id = SNx4165_TEST_ID_VAL, 
        .load = __module_load,
        .requirements = (module_requirement_t[]) {
            {
                debug_name_init("snx4165")
                .req_id = SNx4_MOD_REQ_SNx4165,
                .is_optional = false,
                .req_type = MOD_REQ_GPIO,
                .req_count = 4,
                .default_values = (inst_num_t[]){ 14, 15, 12, 13 },
                .sub_reqs = (module_requirement_t[]){
                    {
                        debug_name_init("sh_ld")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4165_SH_LD,
                        .default_values = (inst_num_t[]){ 14 },
                    },
                    {
                        debug_name_init("clk")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4165_CLK,
                        .default_values = (inst_num_t[]){ 15 },
                    },
                    {
                        debug_name_init("clk_inh")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4165_CLK_INH,
                        .default_values = (inst_num_t[]){ 12 },
                    },
                    {
                        debug_name_init("qh")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4165_QH,
                        .default_values = (inst_num_t[]){ 13 },
                    },
                }
            },
            {
                debug_name_init("snx4595")
                .req_id = SNx4_MOD_REQ_SNx4595,
                .is_optional = false,
                .req_type = MOD_REQ_GPIO,
                .req_count = 3,
                .default_values = (inst_num_t[]){ 26, 27, 2 },
                .sub_reqs = (module_requirement_t[]){
                    {
                        debug_name_init("rclk")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4595_RCLK,
                        .default_values = (inst_num_t[]){ 26 },
                    },
                    {
                        debug_name_init("srclk")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4595_SRCLK,
                        .default_values = (inst_num_t[]){ 27 },
                    },
                    {
                        debug_name_init("ser")
                        .is_optional = false,
                        .req_count = 1,
                        .req_type = MOD_REQ_GPIO,
                        .req_id = SNx4_MOD_REQ_SNx4595_SER,
                        .default_values = (inst_num_t[]){ 2 },
                    },
                }
            }
        }
    } 
};

