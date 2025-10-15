#pragma once


#include "t3/sys/comm.h"
#include "t3/props.h"


#if OS_CAPS_AND(SYS_SYSCOM, CORE_PROPS)


extern runtime_info_t syscomm_msg_prop_value_runtime;

typedef struct {
    syscomm_msg_t base;
    prop_id_t prop_id;
    bool is_ext;
    void *pvalue;
    len_t len;
} syscomm_msg_prop_value_t;


syscomm_msg_prop_value_t *syscomm_msg_prop_value_req_create(prop_id_t prop_id);
void syscomm_msg_prop_value_set_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id, void *pvalue, len_t len);
void syscomm_msg_prop_value_get_req_init(syscomm_msg_prop_value_t *self, prop_id_t prop_id);
syscomm_msg_prop_value_t *syscomm_msg_prop_value_get_rsp_create(syscomm_msg_prop_value_t *req);
void syscomm_msg_prop_value_get_rsp_init(syscomm_msg_prop_value_t *self);

#endif
