#include "t3/serialization.h"
#include "t3/lib/binn/binn.h"
#include "t3/log.h"


#define SERIALIZER_DEF_BUF_SIZE 256



static bool __validate_binn(serializer_t *self, BOOL result) {
    if (!result) {
        error(CODE_ERROR, "serializer error: state=%i, pos=%i, buf=%s", self->state, self->pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
        return false;
    } else {
        return true;
    }
}

static code_t __validate_code(serializer_t *self, code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "serializer error: code=%i, state=%i, pos=%i, buf=%s", code, self->state, self->pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
    }
    return code;
}

code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INAVLID_STATE, "serializer error: invalid state=%i", self->state);
    }
    
    self->state = SERIALIZER_STATE_WRITE;
    code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
    if (result == CODE_SUCCESS) {
        debug("serializer write (%ibytes): pos=%i, %s=%i", size, self->pos, field_name, *(int *)pvalue);
        self->pos += size;
    }
    
    
    return result;
}

code_t __serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INAVLID_STATE, "serializer error: invalid state=%i", self->state);
    }

    self->state = SERIALIZER_STATE_READ;
    code_t result = __validate_code(self, self->reader->read(self->reader, pvalue, size));
    if (result == CODE_SUCCESS) {
        debug("serializer read (%ibytes): pos=%i, %s=%i", size, self->pos, field_name, *(int *)pvalue);
        self->pos += size;
    }

    return result;
}

len_t serialized_fields_size(serialized_fields_t *fields) {
    len_t size = 0;
    for (int i = 0; i < fields->count; i++) {
        if (fields->fields[i].len > 0) {
            size += sizeof(len_t); // array length
            size += fields->fields[i].size * fields->fields[i].len; //array data
        } else {
            size += fields->fields[i].size;
        }
    }
    return size;
}

// TODO: options for separating read/write buffers to allow concurrent read/write operations?
void serializer_init(serializer_t *self, bytes_t *data, stream_t *reader, stream_t *writer) {
    self->pos = 0;
    self->size = 0;
    self->reader = reader;
    self->writer = writer;
    
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    self->state = SERIALIZER_STATE_INITIALIZED;

    // bin_reader_init(&self->reader, NULL, 0, true);
    // bin_writer_init(&self->writer, self->data, 0, true);

    // bytes_init(&self->obj, NULL, 0);
    // binn_load_ex(data->buf, data->size, &self->binn);
}

code_t serializer_begin_write(serializer_t *self, len_t size) {
    // bin_writer_reset(&self->writer, size);
    if (self->writer == NULL) {
        return error(CODE_NULL_REF, "serializer error: writer is NULL");
    } else if (self->reader->cfg.caps & STREAM_CAPS_WRITE == 0) {
        return error(CODE_INAVLID_ACTION, "serializer error: write operations not supported");
    }

    self->state = SERIALIZER_STATE_BEGIN_WRITE;
    self->pos = 0;
    self->size = size;
    // self->writer.pos = 0;
    // self->writer.len = size;
    return __serializer_write(self, "__size__", DATATYPE_UINT32, &self->size, 4);
    // if (__validate_binn(self, binn_create(&self->binn, BINN_OBJECT, size + BINN_HEADER_SIZE, NULL))) {
    //     self->state = SERIALIZER_STATE_BEGIN_WRITE;
    //     self->pos = 0;
    // }
}

bytes_t *serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;
    return bytes_view(self->data, 0, self->pos);
    // bytes_init(&self->obj, binn_ptr(&self->binn), binn_size(&self->binn));
    // return &self->obj;
}

code_t serializer_begin_read(serializer_t *self) {
    if (self->reader == NULL) {
        return error(CODE_NULL_REF, "serializer error: reader is NULL");
    } else if (self->reader->cfg.caps & STREAM_CAPS_READ == 0) {
        return error(CODE_INAVLID_ACTION, "serializer error: read operations not supported");
    }

    self->state = SERIALIZER_STATE_BEGIN_READ;
    // bin_reader_init(&self->reader, data, 0, true);
    __serializer_read(self, "__size__", DATATYPE_UINT16, &self->size, 4);
    // bin_reader_reset(&self->reader, size);

    return CODE_SUCCESS;

    // if (__validate_binn(self, binn_load_ex(data->buf, data->size, &self->binn))) {
    //     self->state = SERIALIZER_STATE_BEGIN_READ;
    //     bytes_init(&self->obj, binn_ptr(&self->binn), binn_size(&self->binn));
    //     self->pos = 0;
    //     return CODE_SUCCESS;
    // }
}

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, unsigned int size) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = get_datatype_size(datatype, size);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer error: datatype size mismatch: %i != %i", dt_size, size);
            return CODE_ERROR;
        }
        return __serializer_write(self, field_name, datatype, pvalue, size);
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }
    // return __serializer_write(self, field_name, datatype, pvalue, size);
    // if (__validate_binn(self, binn_object_set(&self->binn, field_name, datatype, pvalue, size))) {
    //     self->pos += size;
    //     return CODE_SUCCESS;
    // }
}

code_t serializer_write_field(serializer_t *self, serialized_field_t *field) {
    return serializer_write(self, field->name, field->type, field->pvalue, field->size);
}

code_t serializer_write_fields(serializer_t *self, serialized_fields_t *fields) {
    code_t result;
    for (int i = 0; i < fields->count; i++) {
        result = serializer_write_field(self, &fields->fields[i]);
        
        if (result != CODE_SUCCESS) {
            break;
        }
    }
    return result;
}

code_t serializer_read(serializer_t *self, const char *key, datatype_t datatype, void *pvalue) {
    self->state = SERIALIZER_STATE_READ;
    len_t size = get_datatype_size(datatype, 0);

    if (size > 0) {
        return __serializer_read(self, key, datatype, pvalue, size);
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }

    // int read = 0;
    // if (__validate_binn(self, binn_object_get(&self->binn, key, datatype, pvalue, &read))) {
    //     self->pos += read;
    //     return CODE_SUCCESS;
    // }
}

code_t serializer_read_field(serializer_t *self, serialized_field_t *field) {
    return serializer_read(self, field->name, field->type, field->pvalue);
}

code_t serializer_read_fields(serializer_t *self, serialized_fields_t *fields) {
    code_t result;
    for (int i = 0; i < fields->count; i++) {
        result = serializer_read_field(self, &fields->fields[i]);

        if (result != CODE_SUCCESS) {
            break;
        }
    }
    return result;
}

code_t serializer_end_read(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;

    return CODE_SUCCESS;
}