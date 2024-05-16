#pragma once

#include "t3/core.h"
#include "t3/stream.h"

typedef enum {
    DATATYPE_LIST,
    DATATYPE_MAP,
    DATATYPE_OBJECT,

    DATATYPE_NULL,
    DATATYPE_BOOL,
    DATATYPE_TRUE,
    DATATYPE_FALSE,

    DATATYPE_UINT,
    DATATYPE_INT,
    DATATYPE_UINT8,
    DATATYPE_INT8,
    DATATYPE_UINT16,
    DATATYPE_INT16,
    DATATYPE_UINT32,
    DATATYPE_INT32,
    DATATYPE_UINT64,
    DATATYPE_INT64,

    DATATYPE_STRING,
    DATATYPE_DATETIME,
    DATATYPE_DATE,
    DATATYPE_TICKS,
    DATATYPE_TIME,
    DATATYPE_TIME_PREC,
    DATATYPE_TIMESPAN,
    DATATYPE_DECIMAL,
    DATATYPE_CURRENCYSTR,
    DATATYPE_SINGLE_STR,
    DATATYPE_DOUBLE_STR,

    DATATYPE_FLOAT32,
    DATATYPE_FLOAT64,
    DATATYPE_FLOAT = DATATYPE_FLOAT32,
    DATATYPE_SINGLE = DATATYPE_FLOAT32,
    DATATYPE_DOUBLE = DATATYPE_FLOAT64,

    DATATYPE_CURRENCY,

    DATATYPE_BLOB,

    // special datatypes where the value is meaningful
    // DATATYPE_LEN* are used to specify the length of the following data list/blob/etc.
    // the size can be calculated by subtracting DATATYPE_LEN (i.e. DATATYPE_LEN8(108) - DATATYPE_LEN(100) = 8bits)
    DATATYPE_LEN = 100,
    DATATYPE_LEN8 = 108,
    DATATYPE_LEN16 = 116,
    DATATYPE_LEN32 = 132,
    DATATYPE_LEN64 = 164,

    // datatype aliases need to come last because they reset the enum auto-increment
    DATATYPE_SCHAR = DATATYPE_INT8,
    DATATYPE_UCHAR = DATATYPE_UINT8,

} datatype_t;

typedef struct {
    datatype_t len_type;
    void *len_data;
} datatype_len_t;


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


len_t datatype_get_size(datatype_t datatype, len_t size_hint);
bool datatype_is_len(datatype_t datatype);
len_t datatype_get_len(datatype_t len_datatype, void *plen_value);
len_t datatype_calc_size(datatype_t len_datatype, void *plen_value, len_t member_size);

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

stream_t *bin_stream_create(len_t size, bool auto_expand, bool async);
void *bin_stream_init(stream_t *stream, bytes_t *read_or_shared_buf, bytes_t *write_or_null_buf, bool auto_expand);


