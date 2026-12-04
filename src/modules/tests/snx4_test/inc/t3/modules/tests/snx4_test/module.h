#pragma once

#include "ids.h"
#include "t3/core.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
#include "t3/sys/modules.h"



typedef enum {
    SNx4_MOD_REQ_SNx4165,
    SNx4_MOD_REQ_SNx4165_SH_LD,
    SNx4_MOD_REQ_SNx4165_CLK,
    SNx4_MOD_REQ_SNx4165_CLK_INH,
    SNx4_MOD_REQ_SNx4165_QH,
    SNx4_MOD_REQ_SNx4595,
    SNx4_MOD_REQ_SNx4595_RCLK,
    SNx4_MOD_REQ_SNx4595_SRCLK,
    SNx4_MOD_REQ_SNx4595_SER,
} snx4_mod_req_t;


typedef struct {
    module_t base;
} snx4_test_module_t;


extern snx4_test_module_t snx4_test_module;


code_t snx4_test_init();
code_t snx4_test_get_streams(stream_t **send, stream_t **recv);
code_t snx4_test_start();
code_t snx4_test_update();
code_t snx4_test_stop();



