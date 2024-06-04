// #pragma once


// #include "t3/sys/comm.h"
// #include "t3/io/controls.h"

// extern runtime_info_t syscomm_msg_enum_ctrls_runtime;

// typedef struct {
//     ctrl_id_t ctrl_id;
//     ctrl_type_t ctrl_type;
//     bool can_bind;
//     bool can_read;
//     bool can_write;
//     bool can_subscribe;
// } ctrl_info_t;


// typedef struct {
//     syscomm_msg_t base;
//     ctrl_id_t ctrl_info_cnt;
//     ctrl_info_t *ctrl_info;
// } syscomm_msg_enum_ctrls_t;


// void syscomm_msg_enum_ctrls_init(syscomm_msg_enum_ctrls_t *self, 
//     ctrl_id_t ctrl_info_cnt, ctrl_info_t *fields);