#pragma once

#include "t3/core.h"
#include "t3/stream.h"


// TODO: this could move back to t3/core if event_manager didn't require it...
typedef enum {
    DATATYPE_LIST,
    DATATYPE_MAP,
    DATATYPE_OBJECT,
    DATATYPE_PTR,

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

typedef enum {
    // the default behavior is to throw an error if the data bounds are exceeded
    DATABOUNDS_ERROR,
    // the data bounds are automatically expanded to fit the new data
    DATABOUNDS_EXPAND,
    // the data bounds are automatically wrapped around to the beginning of the data
    DATABOUNDS_WRAP,
} databounds_behavior_t;


typedef struct {
    datatype_t len_type;
    void *len_data;
} datatype_len_t;


typedef struct {
    len_t xoffset;
    len_t yoffset;
    len_t width;
    len_t height;
    databounds_behavior_t bounds_behavior;
} databounds_t;

typedef struct {
    len_t width;
    len_t height;
    uint8_t bytes_per_unit;
    databounds_t bounds;
} data_selection_t;

typedef struct {
    bytes_t *data;
    len_t len;
    len_t pos; // TODO: should pos be signed so it can be negative? i.e. before reading/writing starts, after reset, etc.
    databounds_behavior_t bounds_behavior;
} bin_reader_t;

typedef struct {
    bytes_t *data;
    len_t len;
    len_t pos;
    data_selection_t selection;
    databounds_behavior_t bounds_behavior;
} bin_writer_t;

typedef struct {
    bin_writer_t writer;
    bin_reader_t reader;
} ring_buffer_t;


extern bytes_t *bytes_alloc(len_t len);
bytes_t *bytes_wrap(byte_t *buf, len_t len, bool allocd);
void bytes_init(bytes_t *bytes, byte_t *buf, len_t len, bool allocd);
void bytes_write(bytes_t *bytes, len_t insert_at, len_t len, len_t *buf);
extern code_t bytes_realloc(bytes_t *self, len_t new_len);
extern code_t bytes_grow(bytes_t *self, len_t add_len);
extern code_t bytes_shrink(bytes_t *self, len_t sub_len);
len_t bytes_copy(bytes_t *dest, bytes_t *src, len_t start, len_t end);
len_t bytes_fill(byte_t *buf, len_t buf_size, len_t start, byte_t *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bytes_select(bytes_t *bytes, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, databounds_t bounds);
void bytes_dispose(void *impl);

bool data_selection_is_valid(data_selection_t *selection);

len_t datatype_get_size(datatype_t datatype, len_t size_hint, void *pvalue);
bool datatype_is_len(datatype_t datatype);
bool datatype_is_int(datatype_t datatype);
bool datatype_is_float(datatype_t datatype);
len_t datatype_get_len(datatype_t len_datatype, void *plen_value);
len_t datatype_calc_size(datatype_t len_datatype, void *plen_value, len_t member_size);
char *datatype_to_string(datatype_t datatype, void *pvalue, len_t size);

bin_reader_t *bin_reader_create(bytes_t *data, len_t len, databounds_behavior_t bounds_behavior);
bin_reader_t *bin_reader_from(bin_writer_t *writer);
void bin_reader_init(bin_reader_t *self, bytes_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_reader_reset(bin_reader_t *self, len_t len);
len_t bin_read(bin_reader_t *self, len_t size, bytes_t *dest);
code_t bin_read_into(bin_reader_t *self, void *buf, len_t size);
code_t bin_read_byte_into(bin_reader_t *self, byte_t *out);
code_t bin_read_uint32(bin_reader_t *self, int *out);
code_t bin_read_int32(bin_reader_t *self, int *out);
void bin_reader_dispose(void *impl);
code_t bin_read_datatype_into(bin_reader_t *self, datatype_t datatype, void *pvalue);
len_t bin_read_datatype(bin_reader_t *self, datatype_t datatype, bytes_t *dest);

bin_writer_t *bin_writer_create(bytes_t *data, len_t len, databounds_behavior_t bounds_behavior);
bin_writer_t *bin_writer_from(bin_reader_t *reader);
void bin_writer_init(bin_writer_t *self, bytes_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_writer_reset(bin_writer_t *self, len_t len);
code_t bin_write(bin_writer_t *self, byte_t *pvalue, len_t size);
code_t bin_write_byte(bin_writer_t *self, byte_t value);
code_t bin_writer_select(bin_writer_t *writer, len_t row_width, uint8_t bytes_per_unit, databounds_t bounds);
void bin_writer_deselect(bin_writer_t *writer);
void bin_writer_dispose(void *impl);
code_t bin_fill(bin_writer_t *self, byte_t *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bin_fill_selection(bin_writer_t *self, byte_t *pattern, len_t pattern_size);

stream_t *bin_stream_create(len_t size, databounds_behavior_t bounds_behavior, bool async);
void *bin_stream_init(stream_t *stream, bytes_t *read_or_shared_buf, bytes_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void *bin_stream_init_from_readers(stream_t *stream, bin_reader_t *reader, bin_writer_t *writer, databounds_behavior_t bounds_behavior);
void *bin_stream_init_from_rbuf(stream_t *stream, ring_buffer_t *rbuf);
void bin_stream_change_buffers(stream_t *stream, bytes_t *read_or_shared_buf, bytes_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_dispose(stream_t *stream, bool keep_stream);

ring_buffer_t *ring_buffer_create(len_t size, bytes_t *buf);
void ring_buffer_init(ring_buffer_t *self, len_t size, bytes_t *buf);
bool ring_buffer_can_read(ring_buffer_t *self);
code_t ring_buffer_write(ring_buffer_t *self, void *pvalue, len_t len);
code_t ring_buffer_write_byte(ring_buffer_t *self, byte_t value);
code_t ring_buffer_read(ring_buffer_t *self, byte_t *pvalue, len_t len);
code_t ring_buffer_read_byte(ring_buffer_t *self, byte_t *pvalue);
