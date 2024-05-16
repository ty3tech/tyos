#include "t3/bin.h"
#include "t3/log.h"

len_t datatype_get_size(datatype_t datatype, len_t size_hint) {
    switch (datatype) {
        case DATATYPE_STRING:
        case DATATYPE_BLOB:
        case DATATYPE_MAP:
        case DATATYPE_LIST:
        case DATATYPE_OBJECT:
            return size_hint;
        case DATATYPE_BOOL:
            return 1;
        case DATATYPE_INT8:
            return 1;
        case DATATYPE_INT16:
            return 2;
        case DATATYPE_INT32:
            return size_hint > 0 ? size_hint : 4;
        case DATATYPE_INT:
            return 4;
        case DATATYPE_INT64:
            return 8;
        case DATATYPE_UINT8:
            return 1;
        case DATATYPE_UINT16:
            return 2;
        case DATATYPE_UINT32:
            return size_hint > 0 ? size_hint : 4;
        case DATATYPE_UINT:
            return 4;
        case DATATYPE_UINT64:
            return 8;
        case DATATYPE_FLOAT:
            return 4;
        case DATATYPE_DOUBLE:
            return 8;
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
        error(CODE_INAVLID_DATATYPE, "datatype_get_len: invalid datatype=%i", len_datatype);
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

bin_reader_t *bin_reader_create(bytes_t *data, len_t len, bool auto_expand) {
    bin_reader_t *self = talloc(sizeof(bin_reader_t));
    bin_reader_init(self, data, len, auto_expand);
    return self;
}

bin_writer_t *bin_writer_create(bytes_t *data, len_t len, bool auto_expand) {
    bin_writer_t *self = talloc(sizeof(bin_writer_t));
    bin_writer_init(self, data, len, auto_expand);
    return self;
}

void bin_reader_init(bin_reader_t *self, bytes_t *data, len_t len, bool auto_expand) {
    if (data == NULL) {
        self->data = bytes_alloc(len);
    } else {
        self->data = data;
    }
    self->auto_expand = auto_expand;
    self->len = len;
    self->pos = 0;

    if (len > data->size) {
        error(CODE_OVERFLOW, "bin_reader_init: len=%i > data->size=%i", len, data->size);
    }
}

void bin_writer_init(bin_writer_t *self, bytes_t *data, len_t len, bool auto_expand) {
    if (data == NULL) {
        self->data = bytes_alloc(len);
    } else {
        self->data = data;
    }
    self->auto_expand = auto_expand;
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
    len_t size = datatype_get_size(datatype, 0);
    if (size > 0) {
        return bin_read_into(self, pvalue, size);
    } else {
        // TODO: complex types
        return CODE_UNIMPLEMENTED;
    }
}

bytes_t *bin_read_datatype(bin_reader_t *self, datatype_t datatype) {
    len_t size = datatype_get_size(datatype, 0);
    if (size > 0) {
        return bin_read(self, size);
    } else {
        // TODO: complex types
        return NULL;
    }
}

bytes_t *bin_read(bin_reader_t *self, len_t size) {
    if ((self->pos + size) > self->len && self->auto_expand) {
        self->len = self->pos + size;
        if (self->len > self->data->size) {
            // TODO: should we only grow by the amount needed or by a fixed amount?
            code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return NULL;
            }
        }
    }
    
    if (self->pos + size <= self->len) {
        bytes_t *slice = bytes_view(self->data, self->pos, self->pos + size);
        self->pos += size;
        return slice;
    } else {
        // TODO: return null here or return a slice of the remaining data?
        bytes_t *slice = bytes_view(self->data, self->pos, self->len);
        return slice;
        // return NULL;
    }
}

code_t bin_read_into(bin_reader_t *self, void *buf, len_t size) {
    if ((self->pos + size) > self->len && self->auto_expand) {
        self->len = self->pos + size;
        if (self->len > self->data->size) {
            // TODO: should we only grow by the amount needed or by a fixed amount?
            code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return result;
            }
        }
    }

    if (self->pos + size <= self->len) {
        memcpy(buf, self->data->buf + self->pos, size);
        self->pos += size;
        return CODE_SUCCESS;
    } else {
        memcpy(buf, self->data->buf + self->pos, self->len - self->pos);
        // TODO: return null here or return a slice of the remaining data?
        return CODE_TRUNCATED;
    }
}

code_t bin_read_byte_into(bin_reader_t *self, byte_t *out) {
    if (self->pos < self->len) {
        *out = self->data->buf[self->pos++];
        return CODE_SUCCESS;
    } else {
        return CODE_NO_DATA;
    }
}

code_t bin_read_int32(bin_reader_t *self, int *out);

code_t bin_write(bin_writer_t *self, byte_t *pvalue, len_t size) {
    if ((self->pos + size) > self->len && self->auto_expand) {
        self->len = self->pos + size;
        if (self->len > self->data->size) {
            // TODO: should we only grow by the amount needed or by a fixed amount?
            code_t result = bytes_grow(self->data, self->len - self->data->size);
            if (result != CODE_SUCCESS) {
                return result;
            }
        }
    }

    if (self->pos + size <= self->len) {
        memcpy(self->data->buf + self->pos, pvalue, size);
        self->pos += size;
        return CODE_SUCCESS;
    } else {
        memcpy(self->data->buf + self->pos, pvalue, self->data->size - self->pos);
        return CODE_OVERFLOW;
    }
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
    return reader->pos < reader->len || reader->auto_expand;
}

static bool __bin_stream_can_write(stream_t *stream) {
    bin_writer_t *writer = stream->input;
    return writer->pos < writer->len || writer->auto_expand;
}

static bool __bin_stream_can_seek(stream_t *stream) {
    return true;
}

stream_t *bin_stream_create(len_t size, bool auto_expand, bool async) {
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

    bin_stream_init(stream, read_or_shared_buf, write_or_null_buf, auto_expand);

    return stream;
}

void *bin_stream_init(stream_t *stream, bytes_t *read_or_shared_buf, bytes_t *write_or_null_buf, bool auto_expand) {
    stream_init(stream);

    if (write_or_null_buf != NULL) {
        // async means stream can have read and write operations going at 
        // the same time because they have independent buffers
        stream->input = bin_reader_create(read_or_shared_buf, 0, auto_expand);
        stream->output = bin_writer_create(write_or_null_buf, 0, auto_expand);
    } else {
        // synchronous stream means it can't read and write at the same time
        // because it shares a buffer
        stream->input = bin_reader_create(read_or_shared_buf, 0, auto_expand);
        stream->output = bin_writer_create(read_or_shared_buf, 0, auto_expand);
    }
    
    stream->read_byte = &__bin_stream_read_byte;
    stream->write_byte = &__bin_stream_write_byte;
    stream->read = &__bin_stream_read;
    stream->write = &__bin_stream_write;
    stream->can_read = &__bin_stream_can_read;
    stream->can_write = &__bin_stream_can_write;
}