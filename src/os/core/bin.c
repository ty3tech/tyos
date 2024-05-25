#include "t3/bin.h"
#include "t3/log.h"

len_t datatype_get_size(datatype_t datatype, len_t size_hint, void *pvalue) {
    // TODO: pvalue sizes (string, etc.)
    switch (datatype) {
        case DATATYPE_STRING:
        case DATATYPE_BLOB:
        case DATATYPE_MAP:
        case DATATYPE_LIST:
        case DATATYPE_OBJECT:
            return size_hint;
        case DATATYPE_PTR:
            return sizeof(void *);
        case DATATYPE_BOOL:
            return sizeof(bool);
        case DATATYPE_INT8:
            return sizeof(signed char);
        case DATATYPE_INT16:
            return sizeof(signed short);
        case DATATYPE_INT32:
        case DATATYPE_INT:
            return size_hint > 0 ? size_hint : sizeof(signed int);
        case DATATYPE_INT64:
            return sizeof(signed long long);
        case DATATYPE_UINT8:
            return sizeof(unsigned char);
        case DATATYPE_UINT16:
            return sizeof(unsigned short);
        case DATATYPE_UINT32:
        case DATATYPE_UINT:
            return size_hint > 0 ? size_hint : sizeof(unsigned int);
        case DATATYPE_UINT64:
            return sizeof(unsigned long long);
        case DATATYPE_FLOAT:
            return sizeof(float);
        case DATATYPE_DOUBLE:
            return sizeof(double);
        default:
            if (datatype_is_len(datatype)) {
                return (datatype - DATATYPE_LEN) / 8;
            }
            return size_hint;
    }
}

bool datatype_is_len(datatype_t datatype) {
    return datatype >= DATATYPE_LEN && datatype <= DATATYPE_LEN64;
}

len_t datatype_get_len(datatype_t len_datatype, void *plen_value) {
    if (len_datatype == DATATYPE_LEN8) {
        return *(unsigned char *)plen_value;
    } else if (len_datatype == DATATYPE_LEN16) {
        return *(unsigned short *)plen_value;
    } else if (len_datatype == DATATYPE_LEN32) {
        return *(unsigned int *)plen_value;
    } else {
        error(CODE_INVALID_DATATYPE, "datatype_get_len: invalid datatype=%i", len_datatype);
        return 0;
    }
}

len_t datatype_calc_size(datatype_t len_datatype, void *plen_value, len_t member_size) {
    len_t len = datatype_get_len(len_datatype, plen_value);

    if (len == 0) {
        return 0;
    } else {
        return len * member_size;
    }
}

char __strbuf[32] = {0};
// WARNING: this function uses a static buffer to store the string representation of the value
// so it is not thread-safe, and the buffer will be overwritten on the next call
char *datatype_to_string(datatype_t datatype, void *pvalue, len_t size) {
    switch (datatype) {
        case DATATYPE_STRING:
            return (char *)pvalue;
        case DATATYPE_BOOL:
            // TODO: or just return 0/1?
            return *(bool *)pvalue ? "true" : "false";
        case DATATYPE_INT8:
            return (char[]) { *(signed char *)pvalue, '\0' };
        case DATATYPE_INT16:
            sprintf(__strbuf, "%i", *(signed short *)pvalue);
            return __strbuf;
        case DATATYPE_INT32:
        case DATATYPE_INT:
            sprintf(__strbuf, "%i", *(signed int *)pvalue);
            return __strbuf;
        case DATATYPE_INT64:
            sprintf(__strbuf, "%li", *(signed long long *)pvalue);
            return __strbuf;
        case DATATYPE_UINT8:
        case DATATYPE_LEN8:
            return (char[]) { *(unsigned char *)pvalue, '\0' };
        case DATATYPE_UINT16:
        case DATATYPE_LEN16:
            sprintf(__strbuf, "%i", *(unsigned short *)pvalue);
            return __strbuf;
        case DATATYPE_UINT32:
        case DATATYPE_LEN32:
        case DATATYPE_UINT:
            sprintf(__strbuf, "%i", *(unsigned int *)pvalue);
            return __strbuf;
        case DATATYPE_UINT64:
        case DATATYPE_LEN64:
            sprintf(__strbuf, "%li", *(unsigned long long *)pvalue);
            return __strbuf;
        case DATATYPE_FLOAT:
            sprintf(__strbuf, "%f", *(float *)pvalue);
            return __strbuf;
        case DATATYPE_DOUBLE:
            sprintf(__strbuf, "%lf", *(float *)pvalue);
            return __strbuf;
        case DATATYPE_PTR:
            sprintf(__strbuf, "*0x%p", (ptr_t)*(ptr_t)pvalue);
            return __strbuf;
        default:
            // case DATATYPE_BLOB:
            // case DATATYPE_MAP:
            // case DATATYPE_LIST:
            // case DATATYPE_OBJECT:
            sprintf(__strbuf, "%.*s", size, (char *)pvalue);
            return __strbuf;
    }
}

bin_reader_t *bin_reader_create(bytes_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    bin_reader_t *self = talloc(sizeof(bin_reader_t));
    bin_reader_init(self, data, len, bounds_behavior);
    return self;
}


bin_reader_t *bin_reader_from(bin_writer_t *writer) {
    bin_reader_t *self = talloc(sizeof(bin_reader_t));
    bin_reader_init(self, writer->data, writer->len, writer->bounds_behavior);
    return self;
}

bin_writer_t *bin_writer_create(bytes_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    bin_writer_t *self = talloc(sizeof(bin_writer_t));
    bin_writer_init(self, data, len, bounds_behavior);
    return self;
}

bin_writer_t *bin_writer_from(bin_reader_t *reader) {
    bin_writer_t *self = talloc(sizeof(bin_writer_t));
    bin_writer_init(self, reader->data, reader->len, reader->bounds_behavior);
    return self;
}

void bin_reader_init(bin_reader_t *self, bytes_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    if (data == NULL) {
        self->data = bytes_alloc(len);
    } else {
        self->data = data;
    }
    self->bounds_behavior = bounds_behavior;
    self->len = len;
    self->pos = 0;

    if (len > data->size) {
        error(CODE_OVERFLOW, "bin_reader_init: len=%i > data->size=%i", len, data->size);
    }
}

void bin_writer_init(bin_writer_t *self, bytes_t *data, len_t len, databounds_behavior_t bounds_behavior) {
    if (data == NULL) {
        self->data = bytes_alloc(len);
    } else {
        self->data = data;
    }
    self->bounds_behavior = bounds_behavior;
    self->len = len;
    self->pos = 0;

    if (len > data->size) {
        error(CODE_OVERFLOW, "bin_writer_init: len=%i > data->size=%i", len, data->size);
    }
}

void bin_reader_reset(bin_reader_t *self, len_t len) {
    self->pos = 0;
    self->len = len;
}

void bin_writer_reset(bin_writer_t *self, len_t len) {
    self->pos = 0;
    self->len = len;
}

code_t bin_read_datatype_into(bin_reader_t *self, datatype_t datatype, void *pvalue) {
    len_t size = datatype_get_size(datatype, 0, NULL);
    if (size > 0) {
        return bin_read_into(self, pvalue, size);
    } else {
        // TODO: complex types
        return CODE_UNIMPLEMENTED;
    }
}

bytes_t *bin_read_datatype(bin_reader_t *self, datatype_t datatype) {
    len_t size = datatype_get_size(datatype, 0, NULL);
    if (size > 0) {
        return bin_read(self, size);
    } else {
        // TODO: complex types
        return NULL;
    }
}

bytes_t *bin_read(bin_reader_t *self, len_t size) {
    if (((self->pos + size) > self->data->size)) {
        if (self->bounds_behavior == DATABOUNDS_EXPAND) {
            code_t result = bytes_grow(self->data, self->data->size);
            // code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return NULL;
            }
        } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
            bytes_t *slice = bytes_alloc(size);
            len_t rem = self->data->size - self->pos;
            memcpy(slice->buf, self->data->buf + self->pos, rem);
            memcpy(slice->buf + rem, self->data->buf, size - rem);
            self->pos = rem;
            return slice;
        } else {
            return NULL;
        }
    }

    // if ((self->pos + size) > self->len) {
    //     self->len = self->pos + size;
    //     if (self->len > self->data->size) {
    //         // TODO: should we only grow by the amount needed or by a fixed amount?
    //         code_t result = bytes_grow(self->data, self->len - self->data->size);
    //         if (result != CODE_SUCCESS) {
    //             return NULL;
    //         }
    //     }
    // }
    
    // if (self->pos + size <= self->len) {
        bytes_t *slice = bytes_view(self->data, self->pos, self->pos + size);
        self->pos += size;
        return slice;
    // } else {
    //     // TODO: return null here or return a slice of the remaining data?
    //     bytes_t *slice = bytes_view(self->data, self->pos, self->len);
    //     return slice;
    //     // return NULL;
    // }
}

code_t bin_read_into(bin_reader_t *self, void *pvalue, len_t size) {
    if (((self->pos + size) > self->data->size)) {
        if (self->bounds_behavior == DATABOUNDS_EXPAND) {
            code_t result = bytes_grow(self->data, self->data->size);
            // code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return result;
            }
        } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
            len_t rem = self->data->size - self->pos;
            memcpy(pvalue, self->data->buf + self->pos, rem);
            memcpy(pvalue + rem, self->data->buf, size - rem);
            self->pos = rem;
            return CODE_SUCCESS;
        } else {
            return CODE_OVERFLOW;
        }
    }

    // if (((self->pos + size) > self->len) && self->auto_expand) {
    //     self->len = self->pos + size;
    //     if (self->len > self->data->size) {
    //         // TODO: should we only grow by the amount needed or by a fixed amount?
    //         code_t result = bytes_grow(self->data, self->len - self->data->size);
    //         if (result != CODE_SUCCESS) {
    //             return result;
    //         }
    //     }
    // }

    // if (self->pos + size <= self->len) {
        memcpy(pvalue, self->data->buf + self->pos, size);
        self->pos += size;
        return CODE_SUCCESS;
    // } else {
    //     memcpy(pvalue, self->data->buf + self->pos, self->len - self->pos);
    //     // TODO: return null here or return a slice of the remaining data?
    //     return CODE_TRUNCATED;
    // }
}

code_t bin_read_byte_into(bin_reader_t *self, byte_t *out) {
    return bin_read_into(self, out, 1);
}



code_t bin_write(bin_writer_t *self, byte_t *pvalue, len_t size) {
    if (((self->pos + size) > self->data->size)) {
        if (self->bounds_behavior == DATABOUNDS_EXPAND) {
            code_t result = bytes_grow(self->data, self->data->size);
            // code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return result;
            }
        } else if (self->bounds_behavior == DATABOUNDS_WRAP) {
            len_t rem = self->data->size - self->pos;
            memcpy(self->data->buf + self->pos, pvalue, rem);
            memcpy(self->data->buf, pvalue + rem, size - rem);
            self->pos = rem;
            return CODE_SUCCESS;
        } else {
            return CODE_OVERFLOW;
        }
    }

    // if (((self->pos + size) > self->len) && self->auto_expand) {
    //     self->len = self->pos + size;
    //     if (self->len > self->data->size) {
    //         // TODO: should we only grow by the amount needed or by a fixed amount?
    //         code_t result = bytes_grow(self->data, self->data->size);
    //         // code_t result = bytes_grow(self->data, self->len - self->data->size);
    //         if (result != CODE_SUCCESS) {
    //             return result;
    //         }
    //     }
    // }

    // if (self->pos + size <= self->len) {
        memcpy(self->data->buf + self->pos, pvalue, size);
        self->pos += size;
        return CODE_SUCCESS;
    // } else {
    //     memcpy(self->data->buf + self->pos, pvalue, self->data->size - self->pos);
    //     return CODE_OVERFLOW;
    // }
}

code_t bin_write_byte(bin_writer_t *self, byte_t value) {
    return bin_write(self, &value, 1);
}



// BIN_STREAM
static code_t __bin_stream_read_byte(stream_t *stream, byte_t *b) {
    bin_reader_t *reader = stream->input;
    return bin_read_byte_into(reader, b);
}

static code_t __bin_stream_write_byte(stream_t *stream, byte_t *b) {
    bin_writer_t *writer = stream->input;
    return bin_write_byte(writer, *b);
}

static code_t __bin_stream_read(stream_t *stream, void *pdata, len_t size) {
    bin_reader_t *reader = stream->input;
    return bin_read_into(reader, pdata, size);
}

static code_t __bin_stream_write(stream_t *stream, void *pdata, len_t size) {
    bin_writer_t *writer = stream->input;
    return bin_write(writer, pdata, size);
}

static bool __bin_stream_can_read(stream_t *stream) {
    bin_reader_t *reader = stream->input;
    return reader->pos < reader->len || reader->bounds_behavior != DATABOUNDS_ERROR;
}

static bool __bin_stream_can_write(stream_t *stream) {
    bin_writer_t *writer = stream->input;
    return writer->pos < writer->len || writer->bounds_behavior != DATABOUNDS_ERROR;
}

static bool __bin_stream_can_seek(stream_t *stream) {
    return true;
}

stream_t *bin_stream_create(len_t size, databounds_behavior_t bounds_behavior, bool async) {
    stream_t *stream = talloc(sizeof(stream_t));
    bytes_t *read_or_shared_buf = NULL;
    bytes_t *write_or_null_buf = NULL;


    
    stream_init(stream);

    if (async) {
        // async means stream can have read and write operations going at 
        // the same time because they have independent buffers
        read_or_shared_buf = bytes_alloc(size);
        write_or_null_buf = bytes_alloc(size);
    } else {
        // synchronous stream means it can't read and write at the same time
        // because it shares a buffer
        bytes_t *buf = bytes_alloc(size);
        read_or_shared_buf = buf;
        write_or_null_buf = buf;
    }

    bin_stream_init(stream, read_or_shared_buf, write_or_null_buf, bounds_behavior);

    return stream;
}

void *bin_stream_init(stream_t *stream, bytes_t *read_or_shared_buf, bytes_t *write_or_null_buf, databounds_behavior_t bounds_behavior) {
    stream_init(stream);

    if (write_or_null_buf != NULL) {
        // async means stream can have read and write operations going at 
        // the same time because they have independent buffers
        stream->input = bin_reader_create(read_or_shared_buf, 0, bounds_behavior);
        stream->output = bin_writer_create(write_or_null_buf, 0, bounds_behavior);
    } else {
        // synchronous stream means it can't read and write at the same time
        // because it shares a buffer
        stream->input = bin_reader_create(read_or_shared_buf, 0, bounds_behavior);
        stream->output = bin_writer_create(read_or_shared_buf, 0, bounds_behavior);
    }
    
    stream->read_byte = &__bin_stream_read_byte;
    stream->write_byte = &__bin_stream_write_byte;
    stream->read = &__bin_stream_read;
    stream->write = &__bin_stream_write;
    stream->can_read = &__bin_stream_can_read;
    stream->can_write = &__bin_stream_can_write;
}

void *bin_stream_init_from_rbuf(stream_t *stream, ring_buffer_t *rbuf) {
    stream_init(stream);
    stream->input = &rbuf->reader;
    stream->output = &rbuf->writer;
    stream->read_byte = &__bin_stream_read_byte;
    stream->write_byte = &__bin_stream_write_byte;
    stream->read = &__bin_stream_read;
    stream->write = &__bin_stream_write;
    stream->can_read = &__bin_stream_can_read;
    stream->can_write = &__bin_stream_can_write;
    stream->can_seek = &__bin_stream_can_seek;
}

void ring_buffer_init(ring_buffer_t *self, len_t size, bytes_t *buf) {
    if (buf == NULL) {
        buf = bytes_alloc(size);
    }
    bin_reader_init(&self->reader, buf, 0, DATABOUNDS_WRAP);
    bin_writer_init(&self->writer, buf, 0, DATABOUNDS_WRAP);
}

bool ring_buffer_can_read(ring_buffer_t *self) {
    return self->reader.len > 0;
}

code_t ring_buffer_write_byte(ring_buffer_t *self, byte_t value) {
    if (self->writer.pos >= self->writer.data->size) {
        self->writer.pos = 0;
    }
    code_t result = bin_write_byte(&self->writer, value);
    if (result != CODE_SUCCESS) return result;

    if (self->reader.len < self->reader.data->size) {
        self->reader.len++;
        self->writer.len++;
    } else {
        if (self->reader.pos >= self->reader.data->size) {
            self->writer.pos = 0;
        }
        self->reader.pos++;
        error(CODE_OVERFLOW, "ring_buffer_write_byte: unread data is being overwritten: reader.len=%i >= reader.data->size=%i", self->reader.len, self->reader.data->size);
    }
    return result;
}

code_t ring_buffer_read_byte(ring_buffer_t *self, byte_t *pvalue) {
    if (self->reader.len > 0) {
        if (self->reader.pos >= self->reader.data->size) {
            self->writer.pos = 0;
        }
        code_t result = bin_read_byte_into(&self->reader, pvalue);
        if (result != CODE_SUCCESS) {
            return result;
        } else {
            self->reader.len--;
            self->writer.len--;
            return CODE_SUCCESS;
        }
    } else {
        return CODE_NO_DATA;
    }
}