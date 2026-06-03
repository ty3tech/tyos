#pragma once


#include "t3/sys/comm.h"


#if OS_CAPS(SYS_SYSCOM)


extern runtime_info_t syscomm_msg_error_runtime;

typedef struct {
    syscomm_msg_t base;
    syscomm_msg_id_t req_msg_id;
    code_t error_code;
    char *error_msg;
} syscomm_msg_error_t;


syscomm_msg_error_t *syscomm_msg_error_req_create(syscomm_msg_id_t req_msg_id, code_t error_code, char *error_msg);
void syscomm_msg_error_req_init(syscomm_msg_error_t *self, syscomm_msg_id_t req_msg_id, code_t error_code, char *error_msg);

#endif
