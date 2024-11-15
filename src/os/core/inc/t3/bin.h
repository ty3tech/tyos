#pragma once

#include "t3/core.h"
#include "t3/stream.h"




typedef enum {
    // the default behavior is to throw an error if the data bounds are exceeded
    DATABOUNDS_ERROR,
    // the data bounds are automatically expanded to fit the new data
    DATABOUNDS_EXPAND,
    // the data bounds are automatically wrapped around to the beginning of the data
    DATABOUNDS_WRAP,
    DATABOUNDS_TRUNCATE,
} databounds_behavior_t;


typedef struct {
    datatype_t len_type;
    void *len_data;
} datatype_len_t;

typedef struct {
    char *buf;
    len_t size;
    bool allocd;
    ibuf_t *ibuf;
} blob_t;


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
    ibuf_t *data;
    len_t len;
    len_t pos; // TODO: should pos be signed so it can be negative? i.e. before reading/writing starts, after reset, etc.
    databounds_behavior_t bounds_behavior;
} bin_reader_t;

typedef struct {
    ibuf_t *data;
    len_t len;
    len_t pos;
    data_selection_t selection;
    databounds_behavior_t bounds_behavior;
} bin_writer_t;

typedef struct {
    bin_writer_t writer;
    bin_reader_t reader;
} ring_buffer_t;


extern ibuf_t *ibuf_alloc(len_t len, datatype_t datatype);
ibuf_t *ibuf_wrap(void *buf, len_t len, datatype_t datatype, bool allocd);
void ibuf_init(ibuf_t *ibuf, void *buf, len_t len, datatype_t datatype, bool allocd);
void ibuf_write(ibuf_t *ibuf, len_t insert_at, len_t len, len_t *buf);
extern code_t ibuf_resize(ibuf_t *self, len_t new_len);
extern code_t ibuf_grow(ibuf_t *self, len_t add_len);
extern code_t ibuf_shrink(ibuf_t *self, len_t sub_len);
len_t ibuf_copy(ibuf_t *dest, ibuf_t *src, len_t start, len_t end);
len_t ibuf_fill(byte_t *buf, len_t buf_size, len_t start, void *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t ibuf_select(ibuf_t *ibuf, data_selection_t *selection, len_t row_width, uint8_t ibuf_per_unit, databounds_t bounds);
void ibuf_dispose(void *impl);

extern bytes_t *bytes_alloc(len_t len);
bytes_t *bytes_wrap(byte_t *buf, len_t len, bool allocd);
void bytes_init(bytes_t *bytes, byte_t *buf, len_t len, bool allocd);
void bytes_write(bytes_t *bytes, len_t insert_at, len_t len, len_t *buf);
extern code_t bytes_resize(bytes_t *self, len_t new_len);
extern code_t bytes_grow(bytes_t *self, len_t add_len);
extern code_t bytes_shrink(bytes_t *self, len_t sub_len);
len_t bytes_copy(bytes_t *dest, bytes_t *src, len_t start, len_t end);
len_t bytes_fill(byte_t *buf, len_t buf_size, len_t start, byte_t *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bytes_select(bytes_t *bytes, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, databounds_t bounds);
void bytes_dispose(void *impl);

extern blob_t *blob_alloc(len_t len);
blob_t *blob_wrap(char *buf, len_t len, bool allocd);
void blob_init(blob_t *bytes, char *buf, len_t len, bool allocd);
void blob_write(blob_t *bytes, len_t insert_at, len_t len, len_t *buf);
extern code_t blob_resize(blob_t *self, len_t new_len);
extern code_t blob_grow(blob_t *self, len_t add_len);
extern code_t blob_shrink(blob_t *self, len_t sub_len);
len_t blob_copy(blob_t *dest, blob_t *src, len_t start, len_t end);
len_t blob_fill(char *buf, len_t buf_size, len_t start, char *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t blob_select(blob_t *bytes, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, databounds_t bounds);
void blob_dispose(void *impl);

bool data_selection_is_valid(data_selection_t *selection);

bin_reader_t *bin_reader_create(ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
bin_reader_t *bin_reader_from(bin_writer_t *writer);
void bin_reader_init(bin_reader_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_reader_reset(bin_reader_t *self, len_t len);
len_t bin_read(bin_reader_t *self, len_t size, ibuf_t *dest);
len_t bin_read_into(bin_reader_t *self, void *buf, len_t size);
code_t bin_read_byte_into(bin_reader_t *self, void *out);
code_t bin_read_uint32(bin_reader_t *self, int *out);
code_t bin_read_int32(bin_reader_t *self, int *out);
void bin_reader_dispose(void *impl);
code_t bin_read_datatype_into(bin_reader_t *self, datatype_t datatype, void *pvalue);
len_t bin_read_datatype(bin_reader_t *self, datatype_t datatype, ibuf_t *dest);

bin_writer_t *bin_writer_create(ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
bin_writer_t *bin_writer_from(bin_reader_t *reader);
void bin_writer_init(bin_writer_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_writer_reset(bin_writer_t *self, len_t len);
code_t bin_write(bin_writer_t *self, void *pvalue, len_t size);
code_t bin_write_byte(bin_writer_t *self, void *value);
code_t bin_writer_select(bin_writer_t *writer, len_t row_width, uint8_t bytes_per_unit, databounds_t bounds);
void bin_writer_deselect(bin_writer_t *writer);
void bin_writer_dispose(void *impl);
code_t bin_fill(bin_writer_t *self, void *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bin_fill_selection(bin_writer_t *self, void *pattern, len_t pattern_size);

stream_t *bin_stream_create(len_t size, databounds_behavior_t bounds_behavior, bool async);
void bin_stream_init_bytes(stream_t *stream, bytes_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_init_blob(stream_t *stream, blob_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_init(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_init_from_readers(stream_t *stream, bin_reader_t *reader, bin_writer_t *writer, databounds_behavior_t bounds_behavior);
void bin_stream_init_from_rbuf(stream_t *stream, ring_buffer_t *rbuf);
void bin_stream_change_buffers(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_dispose(stream_t *stream, bool keep_stream);

ring_buffer_t *ring_buffer_create(len_t size, ibuf_t *buf);
void ring_buffer_init(ring_buffer_t *self, len_t size, ibuf_t *buf);
bool ring_buffer_can_read(ring_buffer_t *self);
code_t ring_buffer_write(ring_buffer_t *self, void *pvalue, len_t len);
code_t ring_buffer_write_byte(ring_buffer_t *self, void *value);
len_t ring_buffer_read(ring_buffer_t *self, void *pvalue, len_t len);
code_t ring_buffer_read_byte(ring_buffer_t *self, void *pvalue);
