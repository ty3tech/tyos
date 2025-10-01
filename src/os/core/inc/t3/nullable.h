#pragma once


#include "t3/core.h"


#if OS_CAPS(CORE_NULLABLE)

typedef struct {
    bool has_value;
} nullable_t;

typedef struct {
    bool has_value;
    uint64_t value;
} nullable_uint64_t;

typedef struct {
    bool has_value;
    uint32_t value;
} nullable_uint32_t;

typedef struct {
    bool has_value;
    uint16_t value;
} nullable_uint16_t;

typedef struct {
    bool has_value;
    uint8_t value;
} nullable_uint8_t;

typedef struct {
    bool has_value;
    int64_t value;
} nullable_int64_t;

typedef struct {
    bool has_value;
    int32_t value;
} nullable_int32_t;

typedef struct {
    bool has_value;
    int16_t value;
} nullable_int16_t;

typedef struct {
    bool has_value;
    int8_t value;
} nullable_int8_t;

typedef struct {
    bool has_value;
    bool value;
} nullable_bool_t;
#define NULLABLE_BOOL(_value) ((nullable_bool_t){.has_value = true, .value = _value})

typedef struct {
    bool has_value;
    float value;
} nullable_float_t;

typedef struct {
    bool has_value;
    double value;
} nullable_double_t;

// TODO: not sure this one is necessary
typedef struct {
    bool has_value;
    char* value;
} nullable_string_t;



#define __DEFAULT_VALUE_bool (bool)0
#define __DEFAULT_VALUE__Bool __DEFAULT_VALUE_bool
#define __DEFAULT_VALUE_char (char)0
#define __DEFAULT_VALUE_short (short)0
#define __DEFAULT_VALUE_int (int)0
#define __DEFAULT_VALUE_long (long)0
#define __DEFAULT_VALUE_float (float)0.0f
#define __DEFAULT_VALUE_double (double)0.0
#define __DEFAULT_VALUE_int8 (int8_t)0
#define __DEFAULT_VALUE_int16 (int16_t)0
#define __DEFAULT_VALUE_int32 (int32_t)0
#define __DEFAULT_VALUE_int64 (int64_t)0
#define __DEFAULT_VALUE_uint8 (uint8_t)0
#define __DEFAULT_VALUE_uint16 (uint16_t)0
#define __DEFAULT_VALUE_uint32 (uint32_t)0
#define __DEFAULT_VALUE_uint64 (uint64_t)0
#define __DEFAULT_VALUE_ptr NULL
#define __DEFAULT_VALUE_string NULL
#define __DEFAULT_VALUE_str NULL

#define DEFAULT_VALUE(_type) (__DEFAULT_VALUE_##_type)

#define NULLABLE_EMPTY(_type) ((nullable_##_type##_t){.has_value = false, .value = DEFAULT_VALUE(_type)})
#define NULLABLE(_type, _value) ((nullable_##_type##_t){.has_value = true, .value = _value})
#define NULLABLE_GET(_nullable, _default) ((_nullable).has_value ? (_nullable).value : _default)

// int64 is arbitrary to ensure it reserves at least 8 bytes (largest nullable) of value
void nullable1_set(void *nullable, bool value);
void nullable8_set(void *nullable, int8_t value);
void nullable16_set(void *nullable, int16_t value);
void nullable32_set(void *nullable, int32_t value);
void nullable64_set(void *nullable, int64_t value);
void nullablef_set(void *nullable, float value);
void nullabled_set(void *nullable, double value);

void nullable_set(void *nullable, datatype_t, int64_t value);
void nullable_clear(void *nullable, datatype_t);

#endif