#pragma once


#include "t3/rp2/core.h"
#include "t3/core/time.h"
#include "t3/core/stream.h"
#include "t3/sys/kernel.h"


bool wait_for_stream_op(stream_t *stream, char *op_name, void *inst, bool (*op)(void *inst));