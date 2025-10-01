#include "t3/nullable.h"
#include "t3/core/mem.h"


#if OS_CAPS(CORE_NULLABLE)

void nullable_clear(void *nullable, datatype_t datatype) {
    len_t size = datatype_get_size(datatype, 1, NULL);
    mem->set(nullable + (sizeof(bool)), 0, size);
    ((nullable_t *)nullable)->has_value = false;
}

void nullable_set(void *nullable, datatype_t datatype, int64_t value) {
    // allows NULL to be a valid value, use clear to unset
    len_t size = datatype_get_size(datatype, 1, &value);
    mem->cpy(nullable + 2, &value, size);
    ((nullable_t *)nullable)->has_value = true;
}

void nullable1_set(void *nullable, bool value) {
    nullable_set(nullable, DATATYPE_BOOL, value);
}

void nullable8_set(void *nullable, int8_t value) {
    nullable_set(nullable, DATATYPE_INT8, value);
}

void nullable16_set(void *nullable, int16_t value) {
    nullable_set(nullable, DATATYPE_INT16, value);
}

void nullable32_set(void *nullable, int32_t value) {
    nullable_set(nullable, DATATYPE_INT32, value);
}

void nullable64_set(void *nullable, int64_t value) {
    nullable_set(nullable, DATATYPE_INT64, value);
}

void nullablef_set(void *nullable, float value) {
    nullable_set(nullable, DATATYPE_FLOAT32, value);
}

void nullabled_set(void *nullable, double value) {
    nullable_set(nullable, DATATYPE_FLOAT64, value);
}

#endif