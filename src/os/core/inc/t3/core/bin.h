#pragma once

#include "t3/core.h"
#include "t3/bin.h"
#include "t3/core/stream.h"



#define PRINTB_BUF_SIZE 256



typedef struct __ibin ibin_t;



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
    // the number of bytes to skip before applying the selection
    // can be used to preserve fixed data at the start of the buffer or other purposes
    len_t offset;
} data_selection_t;

// interface for binary data manipulation (ibin). actual implementation may be a reader, writer, etc.
typedef struct __ibin {
    ibuf_t *data;
    len_t len;
    len_t pos; // TODO: should pos be signed so it can be negative? i.e. before reading/writing starts, after reset, etc.
    data_selection_t selection;
    databounds_behavior_t bounds_behavior;
    data_direction_t direction;
    ibin_t *follow_target;
} ibin_t;

typedef struct {
    ibuf_t *data;
    // the number of bytes that can be read from this reader's buffer. this is not the same as the underlying buffer size.
    len_t len;
    // the current read position within the reader's buffer.
    len_t pos; // TODO: should pos be signed so it can be negative? i.e. before reading/writing starts, after reset, etc.
    data_selection_t selection;
    databounds_behavior_t bounds_behavior;
    data_direction_t direction;
    ibin_t *follow_target;
} bin_reader_t;

typedef struct {
    ibuf_t *data;
    // the number of bytes that have been written to this writer's buffer. this is not the same as the underlying buffer size.
    len_t len;
    // the current write position within the writer's buffer.
    len_t pos;
    data_selection_t selection;
    databounds_behavior_t bounds_behavior;
    data_direction_t direction;
    ibin_t *follow_target;
} bin_writer_t;

typedef enum {
    RING_BUFFER_DIR_READ,
    RING_BUFFER_DIR_WRITE,
} ring_buffer_dir_t;

typedef struct {
    bin_writer_t writer;
    bin_reader_t reader;
} ring_buffer_t;

typedef enum {
    BIN_INIT_NONE,
    BIN_INIT_ALLOC_SIZE,
    BIN_INIT_ALLOC_LEN,
    BIN_INIT_ALLOC_DATA,
    BIN_INIT_PTR,
    BIN_INIT_BUF,
    BIN_INIT_DATA,
} bin_init_type_t;

typedef struct {
    bin_init_type_t type;
    union {
        len_t alloc_size;
        struct {
            len_t size;
            len_t count;
        } alloc_len;
        struct {
            datatype_t datatype;
            len_t len;
            len_t size_hint;
        } alloc_data;
        struct {
            void *pdata;
            len_t size;
        } ptr;
        ibuf_t *buf;
        struct {
            void *pdata;
            datatype_t datatype;
            len_t len;
        } data;
    };
} bin_init_t;



typedef struct {
    byte_order_t src_byte_order;
    bit_order_t src_bit_order;
    byte_order_t print_byte_order;
    bit_order_t print_bit_order;
    numeral_system_t num_sys;
    bool print_byte_numbers;
    bool print_radix;
    bool show_bit_order;
    bool show_byte_order;
    slen_t byte_spacing;
    char space_char;
    int byte_group_size;
    int bit_group_size;
    char byte_group_chars[2];
    char bit_group_chars[2];
    ibuf_t *buf;
} printb_config_t;
#define PRINTB_DEF_SPACE_CHAR '|'
#define PRINTB_CONFIG_DEFAULT \
    .src_byte_order = CFG_SYS_BYTE_ORDER, \
    .src_bit_order = CFG_SYS_BIT_ORDER, \
    .print_byte_order = CFG_SYS_BYTE_ORDER, \
    .print_bit_order = CFG_SYS_BIT_ORDER, \
    .num_sys = NUMERAL_SYSTEM_BIN_BASE2, \
    .show_bit_order = true, \
    .show_byte_order = true, \
    .buf = NULL, \
    .print_byte_numbers = true, \
    .print_radix = true, \
    .byte_spacing = 0, \
    .byte_group_size = 0, \
    .bit_group_size = -1, \
    .byte_group_chars = {'{', '}'}, \
    .bit_group_chars = {'[', ']'}, \
    .space_char = ' '
#define PRINTB_CONFIG(...) CONFIG(printb_config_t, PRINTB_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


// prints the provided data as a binary string, with the specified number of bits. 
// config can be NULL, in which case the default config will be used.
char *printb(ptr_t b, len_t bits, printb_config_t *config);

#define PRINTB(_b, _bits, ...) printb((ptr_t)(_b), (_bits), &PRINTB_CONFIG(__VA_ARGS__))


uint32_t mask_bit_index(uint32_t mask);
unsigned char reverse_bits8(unsigned char b);

extern ibuf_t *ibuf_alloc(len_t len, datatype_t datatype);
ibuf_t *ibuf_wrap(void *buf, len_t len, datatype_t datatype, bool allocd);
ibuf_t *ibuf_from_memblock(memblock_t block, datatype_t datatype, bool allocd);
ibuf_t *ibuf_from_sized_array(sized_array_t array, datatype_t datatype, bool allocd);
ibuf_t *ibuf_from_typed_array(typed_array_t array, bool allocd);
code_t ibuf_init(ibuf_t *ibuf, void *buf, len_t len, datatype_t datatype, bool allocd);
len_t ibuf_get_len(ibuf_t *buf);
code_t ibuf_write(ibuf_t *ibuf, len_t insert_at, len_t len, void *buf);
extern code_t ibuf_resize(ibuf_t *self, len_t new_len);
extern code_t ibuf_grow(ibuf_t *self, len_t add_len);
extern code_t ibuf_shrink(ibuf_t *self, len_t sub_len);
len_t ibuf_copy(ibuf_t *dest, ibuf_t *src, len_t start, len_t end);
len_t ibuf_fill(byte_t *buf, len_t buf_size, len_t start, void *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t ibuf_select(ibuf_t *buf, data_selection_t *selection, len_t row_width, uint8_t ibuf_per_unit, len_t offset, databounds_t bounds);
void ibuf_dispose(void *impl);

extern bytes_t *bytes_alloc(len_t len);
bytes_t *bytes_wrap(byte_t *buf, len_t len, bool allocd);
code_t bytes_init(bytes_t *self, byte_t *buf, len_t len, bool allocd);
code_t bytes_write(bytes_t *self, len_t insert_at, len_t len, byte_t *buf);
extern code_t bytes_resize(bytes_t *self, len_t new_len);
extern code_t bytes_grow(bytes_t *self, len_t add_len);
extern code_t bytes_shrink(bytes_t *self, len_t sub_len);
len_t bytes_copy(bytes_t *dest, bytes_t *src, len_t start, len_t end);
len_t bytes_fill(byte_t *buf, len_t buf_size, len_t start, byte_t *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bytes_select(bytes_t *bytes, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds);
void bytes_dispose(void *impl);

extern blob_t *blob_alloc(len_t len);
blob_t *blob_wrap(char *buf, len_t len, bool allocd);
code_t blob_init(blob_t *self, char *buf, len_t len, bool allocd);
code_t blob_write(blob_t *self, len_t insert_at, len_t len, char *buf);
extern code_t blob_resize(blob_t *self, len_t new_len);
extern code_t blob_grow(blob_t *self, len_t add_len);
extern code_t blob_shrink(blob_t *self, len_t sub_len);
len_t blob_copy(blob_t *dest, blob_t *src, len_t start, len_t end);
len_t blob_fill(char *buf, len_t buf_size, len_t start, char *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t blob_select(blob_t *blob, data_selection_t *selection, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds);
void blob_dispose(void *impl);

void data_selection_reset(data_selection_t *selection);
bool data_selection_is_valid(data_selection_t *selection);
void data_selection_mirror(data_selection_t *selection_dest, data_selection_t *selection_src);
code_t bin_follow(ibin_t *dest, ibin_t *src);
code_t bin_unfollow(ibin_t *self);

bin_reader_t *bin_reader_create(ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
bin_reader_t *bin_reader_from(bin_writer_t *writer);
code_t bin_reader_init(bin_reader_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_reader_reset(bin_reader_t *self, len_t len);
code_t bin_reader_change_buffer(bin_reader_t *self, ibuf_t *data, len_t len, bool reset);
code_t bin_reader_select(bin_reader_t *self, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds);
void bin_reader_deselect(bin_reader_t *self);
len_t bin_read_selection(bin_reader_t *self, len_t offset, len_t size, void *dest);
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
code_t bin_writer_init(bin_writer_t *self, ibuf_t *data, len_t len, databounds_behavior_t bounds_behavior);
void bin_writer_reset(bin_writer_t *self, len_t len);
code_t bin_writer_change_buffer(bin_writer_t *self, ibuf_t *data, len_t len, bool reset);
code_t bin_write(bin_writer_t *self, void *pvalue, len_t size);
code_t bin_write_byte(bin_writer_t *self, void *value);
code_t bin_writer_select(bin_writer_t *writer, len_t row_width, uint8_t bytes_per_unit, len_t offset, databounds_t bounds);
void bin_writer_deselect(bin_writer_t *writer);
void bin_writer_dispose(void *impl);
code_t bin_fill(bin_writer_t *self, void *pattern, len_t pattern_size, len_t total_size_to_fill);
code_t bin_fill_selection(bin_writer_t *self, void *pattern, len_t pattern_size);

stream_t *bin_stream_create(len_t size, databounds_behavior_t bounds_behavior, bool async);
code_t bin_stream_init_bytes(stream_t *stream, bytes_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
code_t bin_stream_init_blob(stream_t *stream, blob_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
code_t bin_stream_init(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
code_t bin_stream_init_from_readers(stream_t *stream, bin_reader_t *reader, bin_writer_t *writer, databounds_behavior_t bounds_behavior);
code_t bin_stream_init_from_rbuf(stream_t *stream, ring_buffer_t *rbuf);
code_t bin_stream_change_buffers(stream_t *stream, ibuf_t *read_or_shared_buf, ibuf_t *write_or_null_buf, databounds_behavior_t bounds_behavior);
void bin_stream_dispose(stream_t *stream, bool keep_stream);

ring_buffer_t *ring_buffer_create(bin_init_t *init);
code_t ring_buffer_init(ring_buffer_t *self, bin_init_t *init);
bool ring_buffer_can_read(ring_buffer_t *self);
code_t ring_buffer_write(ring_buffer_t *self, void *pvalue, len_t len);
code_t ring_buffer_write_byte(ring_buffer_t *self, void *value);
len_t ring_buffer_read(ring_buffer_t *self, void *pvalue, len_t len);
code_t ring_buffer_read_byte(ring_buffer_t *self, void *pvalue);
len_t ring_buffer_get_len(ring_buffer_t *self, ring_buffer_dir_t dir);

