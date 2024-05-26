#pragma once


#include "t3/sys/comm.h"


typedef struct {
    syscomm_msg_t base;
    syscomm_msg_id_t ack_msg_id;
} syscomm_msg_ack_t;


void syscomm_msg_ack_init(syscomm_msg_ack_t *self);