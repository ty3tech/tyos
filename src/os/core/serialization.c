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

code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INAVLID_STATE, "serializer[%i].error: invalid state=%i", self->job_id, self->state);
    }
    
    self->state = SERIALIZER_STATE_WRITE;
    code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
    if (result == CODE_SUCCESS) {
        debug("serializer[%i].write (%ibytes): pos=%i, %s=0x%x", self->job_id, size, self->pos, field_name, *(int *)pvalue);
        self->pos += size;
    }
    
    
    return result;
}

code_t __serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INAVLID_STATE, "serializer[%i].error: invalid state=%i", self->job_id, self->state);
    }

    self->state = SERIALIZER_STATE_READ;
    code_t result = __validate_code(self, self->reader->read(self->reader, pvalue, size));
    if (result == CODE_SUCCESS) {
        debug("serializer[%i].read (%ibytes): pos=%i, %s=%i", self->job_id, size, self->pos, field_name, *(int *)pvalue);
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
    self->job_id = 0;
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

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = get_datatype_size(datatype, size);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i", self->job_id, dt_size, size);
            return CODE_ERROR;
        }
        return __serializer_write(self, field_name, datatype, pvalue, size);
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }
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

code_t serializer_read(serializer_t *self, const char *key, datatype_t datatype, void *pvalue, len_t size) {
    self->state = SERIALIZER_STATE_READ;
    len_t dt_size = get_datatype_size(datatype, 0);

    if (size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i", self->job_id, dt_size, size);
            return CODE_ERROR;
        } else {
            return __serializer_read(self, key, datatype, pvalue, size);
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