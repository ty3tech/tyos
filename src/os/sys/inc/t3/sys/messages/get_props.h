#pragma once


#include "t3/sys/comm.h"
#include "t3/props.h"


#if OS_CAPS_AND(SYS_SYSCOM, CORE_PROPS)


extern runtime_info_t syscomm_msg_get_props_runtime;

typedef struct {
    syscomm_msg_t base;
    len_t group_count;
    len_t prop_count;
    prop_group_t *groups;
    prop_t *props;
} syscomm_msg_get_props_t;


syscomm_msg_get_props_t *syscomm_msg_get_props_req_create();
void syscomm_msg_get_props_req_init(syscomm_msg_get_props_t *self);
void syscomm_msg_get_props_rsp(syscomm_msg_get_props_t *self);

#endif
