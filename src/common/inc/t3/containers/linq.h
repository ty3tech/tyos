#pragma once


#include "t3_common.h"
#include "t3/containers/core.h"


typedef bool(*linq_predicate_t)(void *value, void *args);

code_t remove_all(iterator_t *it, linq_predicate_t predicate, void *args);