#pragma once


#include "t3/sys/comm.h"


typedef struct {
    syscomm_msg_t base;
    ~[fields_def]~
} syscomm_msg_~[name]~_t;


void syscomm_msg_~[name]~_init(syscomm_msg_~[name]~_t *self~[init_args]~);