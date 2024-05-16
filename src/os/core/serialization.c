#include "t3/serialization.h"
#include "t3/lib/binn/binn.h"
#include "t3/log.h"


#define SERIALIZER_DEF_BUF_SIZE 256


static code_t __validate_code(serializer_t *self, code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "serializer[%i].error: code=%i, state=%i, pos=%i, buf=%s", self->job_id, code, self->state, self->pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
    }
    return code;
}

void __capture_next_len(serializer_t *self, datatype_t datatype, void *pvalue, const char *field_name, const char *action) {
    self->__next_len.len_type = datatype;
    self->__next_len.len_data = pvalue;
    len_t dt_len = datatype_get_len(self->__next_len.len_type, self->__next_len.len_data);
    debug("serializer[%i].%s: field %s captured next_len=%i", self->job_id, action, field_name, dt_len);
}

void __reset_next_len(serializer_t *self) {
    self->__next_len.len_type = DATATYPE_NULL;
    self->__next_len.len_data = NULL; // TODO: free?
}

code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INAVLID_STATE, "serializer[%i].error: invalid state=%i", self->job_id, self->state);
    }
    
    if (size > 0) {
        self->state = SERIALIZER_STATE_WRITE;
        byte_t value[size];
        memcpy(value, pvalue, size);

        debug("serializer[%i].write (%ibytes): pos=%i, field=%s, value=0x%x", self->job_id, size, self->pos, field_name, value);
        code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
        if (result == CODE_SUCCESS) {
            self->pos += size;
        }
        return result;
    } else {
        info("serializer[%i].write: skipping empty field=%s", self->job_id, field_name);
        return CODE_SUCCESS;
    }
}

code_t __serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INAVLID_STATE, "serializer[%i].error: invalid state=%i", self->job_id, self->state);
    }

    if (size > 0) {
        self->state = SERIALIZER_STATE_READ;
        byte_t value[size];
        memcpy(value, pvalue, size);

        debug("serializer[%i].read (%ibytes): pos=%i, field=%s, value=0x%x", self->job_id, size, self->pos, field_name, value);
        code_t result = __validate_code(self, self->reader->read(self->reader, pvalue, size));
        if (result == CODE_SUCCESS) {
            self->pos += size;
        }

        return result;
    } else {
        info("serializer[%i].read: skipping empty field=%s", self->job_id, field_name);
        return CODE_SUCCESS;
    }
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
    self->job_id = 0;
    self->pos = 0;
    self->size = 0;
    self->reader = reader;
    self->writer = writer;
    self->__next_len.len_type = DATATYPE_NULL;
    self->__next_len.len_data = NULL;
    
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    self->state = SERIALIZER_STATE_INITIALIZED;
}

//==== WRITE ====
code_t serializer_begin_write(serializer_t *self, len_t size) {
    if (self->writer == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_write: ERROR: writer is NULL", self->job_id);
    } else if (self->reader->cfg.caps & STREAM_CAPS_WRITE == 0) {
        return error(CODE_INAVLID_ACTION, "serializer[%i].begin_write: ERROR: write operations not supported", self->job_id);
    }

    self->state = SERIALIZER_STATE_BEGIN_WRITE;
    self->pos = 0;
    self->size = size;
    self->job_id++;
    debug("serializer[%i].begin_write: size=%i", self->job_id, size);
    return __serializer_write(self, "__size__", DATATYPE_UINT16, &self->size, 2);
}

bytes_t *serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;
    debug("serializer[%i].end_write: pos=%i", self->job_id, self->pos);
    return bytes_view(self->data, 0, self->pos);
}

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = datatype_get_size(datatype, size);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job_id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->__next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data, ensure it agrees with provided len
            len_t dt_len = datatype_get_len(self->__next_len.len_type, self->__next_len.len_data);
            if (len != dt_len) {
                error(CODE_ERROR, "serializer[%i].write: ERROR: len mismatch: len=%i != dt_len=%i, field=%s, pvalue=0x%x", self->job_id, len, dt_len, field_name, pvalue);
            } else {
                debug("serializer[%i].write: field %s dt_len=%i matches len=%i", self->job_id, field_name, dt_len, len);
            }
            __reset_next_len(self);
        } else if (len > 1) {
            // write the length of the following data
            error(CODE_INAVLID_STATE, "serializer[%i].write: ERROR: len=%i > 0 but __next_len is not set by previous field. field=%s, pvalue=0x%x", self->job_id, len, field_name, pvalue);
        }

        code_t result = __serializer_write(self, field_name, datatype, pvalue, size * len);

        if (datatype_is_len(datatype)) {
            // write the length of the following data
            __capture_next_len(self, datatype, pvalue, field_name, "write");
        }

        return result;
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }
}

code_t serializer_write_field(serializer_t *self, serialized_field_t *field) {
    return serializer_write(self, field->name, field->type, field->pvalue, field->size, field->len);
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

//==== READ ====
code_t serializer_begin_read(serializer_t *self) {
    if (self->reader == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_read: ERROR: reader is NULL", self->job_id);
    } else if (self->reader->cfg.caps & STREAM_CAPS_READ == 0) {
        return error(CODE_INAVLID_ACTION, "serializer[%i].begin_read: ERROR: read operations not supported", self->job_id);
    }

    self->state = SERIALIZER_STATE_BEGIN_READ;
    self->job_id++;
    debug("serializer[%i].begin_read: reading size...", self->job_id);
    __serializer_read(self, "__size__", DATATYPE_UINT16, &self->size, 2);
    debug("serializer[%i].begin_read: size=%i", self->job_id, self->size);

    return CODE_SUCCESS;
}

code_t serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    self->state = SERIALIZER_STATE_READ;
    len_t dt_size = datatype_get_size(datatype, 0);

    if (size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].read: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job_id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->__next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data
            len_t dt_len = datatype_get_len(self->__next_len.len_type, self->__next_len.len_data);
            len_t member_size = size;
            size = datatype_calc_size(self->__next_len.len_type, self->__next_len.len_data, size);
            __reset_next_len(self);
            debug("calculated size %i for field %s based on len=%i, member_size=%i", size, field_name, dt_len, member_size);
        }
        
        code_t result = __serializer_read(self, field_name, datatype, pvalue, size);

        if (datatype_is_len(datatype)) {
            // write the length of the following data
            __capture_next_len(self, datatype, pvalue, field_name, "read");
        }
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }
}

code_t serializer_read_field(serializer_t *self, serialized_field_t *field) {
    return serializer_read(self, field->name, field->type, field->pvalue, field->size);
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