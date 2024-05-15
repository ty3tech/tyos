#pragma once

#include "t3/core.h"
#include "t3/stream.h"

typedef enum {
    DATATYPE_LIST = 0xE0,
    DATATYPE_MAP = 0xE1,
    DATATYPE_OBJECT = 0xE2,

    DATATYPE_NULL = 0x00,
    DATATYPE_TRUE = 0x01,
    DATATYPE_FALSE = 0x02,

    DATATYPE_UINT = 0x10,
    DATATYPE_INT = 0x11,
    DATATYPE_UINT8 = 0x20,  // (BYTE) (unsigned byte) Is the default format for the BYTE type
    DATATYPE_INT8 = 0x21,  // (BYTE) (signed byte, from -128 to +127. The 0x80 is the sign bit, so the range in hex is from 0x80 [-128] to 0x7F [127], being 0x00 = 0 and 0xFF = -1)
    DATATYPE_UINT16 = 0x40,  // (WORD) (unsigned integer) Is the default format for the WORD type
    DATATYPE_INT16 = 0x41,  // (WORD) (signed integer)
    DATATYPE_UINT32 = 0x60,  // (DWORD) (unsigned integer) Is the default format for the DWORD type
    DATATYPE_INT32 = 0x61,  // (DWORD) (signed integer)
    DATATYPE_UINT64 = 0x80,  // (QWORD) (unsigned integer) Is the default format for the QWORD type
    DATATYPE_INT64 = 0x81,  // (QWORD) (signed integer)

    DATATYPE_SCHAR = DATATYPE_INT8,
    DATATYPE_UCHAR = DATATYPE_UINT8,

    DATATYPE_STRING = 0xA0,  // (STRING) Raw String
    DATATYPE_DATETIME = 0xA1,  // (STRING) iso8601 format -- YYYY-MM-DD HH:MM:SS
    DATATYPE_DATE = 0xA2,  // (STRING) iso8601 format -- YYYY-MM-DD
    DATATYPE_TIME = 0xA3,  // (STRING) iso8601 format -- HH:MM:SS
    DATATYPE_DECIMAL = 0xA4,  // (STRING) High precision number - used for generic decimal values and for those ones that cannot be represented in the float64 format.
    DATATYPE_CURRENCYSTR = 0xA5,  // (STRING) With currency unit/symbol - check for some iso standard format
    DATATYPE_SINGLE_STR = 0xA6,  // (STRING) Can be restored to float32
    DATATYPE_DOUBLE_STR = 0xA7,  // (STRING) May be restored to float64

    DATATYPE_FLOAT32 = 0x62,  // (DWORD) 
    DATATYPE_FLOAT64 = 0x82,  // (QWORD) 
    DATATYPE_FLOAT = DATATYPE_FLOAT32,
    DATATYPE_SINGLE = DATATYPE_FLOAT32,
    DATATYPE_DOUBLE = DATATYPE_FLOAT64,

    DATATYPE_CURRENCY = 0x83,  // (QWORD)

    DATATYPE_BLOB = 0xC0,  // (BLOB) Raw Blob

    DATATYPE_BOOL = 0x80061,  // (DWORD) The value may be 0 or 1
} datatype_t;

typedef struct {
    bytes_t *data;
    stream_t *stream;
    len_t len;
    len_t pos; // TODO: should pos be signed so it can be negative? i.e. before reading/writing starts, after reset, etc.
    bool auto_expand;
} bin_reader_t;

typedef struct {
    bytes_t *data;
    stream_t *stream;
    len_t len;
    len_t pos;
    bool auto_expand;
} bin_writer_t;


len_t get_datatype_size(datatype_t datatype, len_t size_hint);
code_t bin_read_datatype_into(bin_reader_t *self, datatype_t datatype, void *pvalue);
bytes_t *bin_read_datatype(bin_reader_t *self, datatype_t datatype);

bin_reader_t *bin_reader_create(bytes_t *data, len_t len, bool auto_expand);
bin_writer_t *bin_writer_create(bytes_t *data, len_t len, bool auto_expand);

void bin_reader_init(bin_reader_t *self, bytes_t *data, len_t len, bool auto_expand);
void bin_writer_init(bin_writer_t *self, bytes_t *data, len_t len, bool auto_expand);

void bin_reader_reset(bin_reader_t *self, len_t len);
void bin_writer_reset(bin_writer_t *self, len_t len);

bytes_t *bin_read(bin_reader_t *self, len_t size);
code_t bin_read_into(bin_reader_t *self, void *buf, len_t size);
code_t bin_read_byte_into(bin_reader_t *self, byte_t *out);
code_t bin_read_uint32(bin_reader_t *self, int *out);
code_t bin_read_int32(bin_reader_t *self, int *out);

code_t bin_write(bin_writer_t *self, byte_t *pvalue, len_t size);
code_t bin_write_byte(bin_writer_t *self, byte_t value);


