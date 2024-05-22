#include "t3/serialization.h"
#include "t3/lib/binn/binn.h"
#include "t3/log.h"


#define SERIALIZER_DEF_BUF_SIZE 256
#define __SERIALIZER_SIZE_DATATYPE DATATYPE_UINT32



static code_t __validate_code(serializer_t *self, code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "serializer[%i].error: code=%i, state=%i, pos=%i, buf=%s", self->job.id, code, self->state, self->job.pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
    }
    return code;
}

static void __new_job(serializer_t *self) {
    self->job.id = self->job.id++;
    self->job.pos = 0;
    self->job.size = 0;
    self->job.is_finished = false;
    self->job.cur_field_index = -1;
    self->job.cur_field_pos = 0;
    self->job.fields = NULL;
    self->job.__next_len.len_type = DATATYPE_NULL;
    self->job.__next_len.len_data = NULL;

    self->job.job_fields.fields = NULL;
    self->job.job_fields.count = 0;
}

void __capture_next_len(serializer_t *self, datatype_t datatype, void *pvalue, const char *field_name, const char *action) {
    self->job.__next_len.len_type = datatype;
    self->job.__next_len.len_data = pvalue;
    len_t dt_len = datatype_get_len(self->job.__next_len.len_type, self->job.__next_len.len_data);
    debug("serializer[%i].%s: field %s captured next_len=%i", self->job.id, action, field_name, dt_len);
}

void __reset_next_len(serializer_t *self) {
    self->job.__next_len.len_type = DATATYPE_NULL;
    self->job.__next_len.len_data = NULL; // TODO: free?
}

static code_t __add_job_fields(serializer_t *self, serialized_fields_t *fields, bool was_allocated) {
    void *result = trealloc(self->job.job_fields.fields, (self->job.job_fields.count + fields->count) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields, count=%i", self->job.id, fields->count);
    }
    self->job.job_fields.fields = result;
    for (int i = 0; i < fields->count; i++) {
        self->job.job_fields.fields[self->job.job_fields.count++] = &fields->fields[i];
    }
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
}

static code_t __add_job_field(serializer_t *self, serialized_field_t *field, bool was_allocated) {
    void *result = trealloc(self->job.job_fields.fields, (self->job.job_fields.count + 1) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields: %s", self->job.id, field->name);
    }
    self->job.job_fields.fields = result;
    self->job.job_fields.fields[self->job.job_fields.count++] = field;
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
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
    self->job.id = 0;
    self->job.pos = 0;
    self->job.size = 0;
    self->reader = reader;
    self->writer = writer;
    self->job.__next_len.len_type = DATATYPE_NULL;
    self->job.__next_len.len_data = NULL;
    event_init(&self->on_async_read_field);
    
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    self->state = SERIALIZER_STATE_IDLE;
}

//==== WRITE ====
code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->job.id, self->state);
    }
    
    if (size > 0) {
        self->state = SERIALIZER_STATE_WRITE;
        byte_t value[size];
        memcpy(value, pvalue, size);

        debug("serializer[%i].write (%ibytes): pos=%i, field=%s, value=0x%x", self->job.id, size, self->job.pos, field_name, value);
        code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
        if (result == CODE_SUCCESS) {
            self->job.pos += size;
        }
        return result;
    } else {
        info("serializer[%i].write: skipping empty field=%s", self->job.id, field_name);
        return CODE_SUCCESS;
    }
}

code_t serializer_begin_write(serializer_t *self, len_t size) {
    if (self->writer == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_write: ERROR: writer is NULL", self->job.id);
    } else if (self->reader->cfg.caps & STREAM_CAPS_WRITE == 0) {
        return error(CODE_INVALID_ACTION, "serializer[%i].begin_write: ERROR: write operations not supported", self->job.id);
    }

    self->state = SERIALIZER_STATE_BEGIN_WRITE;
    self->job.pos = 0;
    self->job.size = size;
    self->job.id++;
    debug("serializer[%i].begin_write: size=%i", self->job.id, size);
    return __serializer_write(self, "__size__", __SERIALIZER_SIZE_DATATYPE, &self->job.size, sizeof(self->job.size));
}

bytes_t *serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;
    debug("serializer[%i].end_write: pos=%i", self->job.id, self->job.pos);
    return bytes_view(self->data, 0, self->job.pos);
}

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = datatype_get_size(datatype, size);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job.id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->job.__next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data, ensure it agrees with provided len
            len_t dt_len = datatype_get_len(self->job.__next_len.len_type, self->job.__next_len.len_data);
            if (len != dt_len) {
                error(CODE_ERROR, "serializer[%i].write: ERROR: len mismatch: len=%i != dt_len=%i, field=%s, pvalue=0x%x", self->job.id, len, dt_len, field_name, pvalue);
            } else {
                debug("serializer[%i].write: field %s dt_len=%i matches len=%i", self->job.id, field_name, dt_len, len);
            }
            __reset_next_len(self);
        } else if (len > 1) {
            // write the length of the following data
            error(CODE_INVALID_STATE, "serializer[%i].write: ERROR: len=%i > 0 but job.__next_len is not set by previous field. field=%s, pvalue=0x%x", self->job.id, len, field_name, pvalue);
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
static code_t __serializer_read_available(serializer_t *self) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].read_available: invalid state=%i", self->job.id, self->state);
    } else if (self->job.job_fields.fields == NULL || self->job.job_fields.count < 1) {
        return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: fields is NULL", self->job.id);
    } else if (self->job.cur_field_index < 0) {
        self->job.cur_field_index = 0;
        self->job.cur_field_pos = 0;
    } else if (self->job.cur_field_index >= self->job.job_fields.count) {
        return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: job_field_index=%i >= job_fields_count=%i", 
            self->job.id, self->job.cur_field_index, self->job.job_fields.count);
    }

    code_t result;

    if (self->job.size > 0 && self->job.pos == self->job.size) {
        warn("serializer[%i].read_available: already at end of data, pos=%i, size=%i", self->job.id, self->job.pos, self->job.size);
        self->job.is_finished = true;
        return serializer_end_read(self);
    }

    serialized_field_t *cur_field = NULL;
    self->state = SERIALIZER_STATE_READ;

    do {
        if (self->job.pos == sizeof(self->job.size)) {
            // read the size of the data
            memcpy(&self->job.size, self->data->buf, sizeof(self->job.size));
            self->job.size += sizeof(self->job.size);
            if (self->job.size > self->data->size) {
                bytes_grow(self->data, self->job.size - self->data->size);
            }
        }

        result = self->reader->read_byte(self->reader, &self->data->buf[self->job.pos]);
        if (result != CODE_SUCCESS) {
            return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->job.id);
        }

        self->job.pos++;

        if (self->job.pos > sizeof(self->job.size)) {
            if (cur_field == NULL) {
                cur_field = self->job.job_fields.fields[self->job.cur_field_index];
                if (cur_field == NULL) {
                    return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: cur_field is NULL", self->job.id);
                }
                self->job.cur_field_size = cur_field->size;

                if (self->job.__next_len.len_type != DATATYPE_NULL) {
                    // read the length of the following data
                    len_t dt_len = datatype_get_len(self->job.__next_len.len_type, self->job.__next_len.len_data);
                    len_t member_size = cur_field->size;
                    self->job.cur_field_size = datatype_calc_size(self->job.__next_len.len_type, self->job.__next_len.len_data, member_size);
                    __reset_next_len(self);
                    debug("calculated size %i for field %s based on len=%i, member_size=%i", self->job.cur_field_size, cur_field->name, dt_len, member_size);
                }

                debug("serializer[%i].read_available: begin reading field: %s", self->job.id, cur_field->name);
            }
            
            // we've already read the overall job size, now we're reading the data
            debug("serializer[%i].read_available: read byte %i/%i, value=0x%x", self->job.id, self->job.pos, self->job.size, self->data->buf[self->job.pos - 1]);
            self->job.cur_field_pos++;

            // len_t size = self->job.cur_field_size;

            // if (size > 0) {
            //     len_t dt_size = datatype_get_size(cur_field->type, 0);
            //     if (dt_size != size) {
            //         error(CODE_ERROR, "serializer[%i].read: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job.id, dt_size, size, field_name, pvalue);
            //         return CODE_ERROR;
            //     }

            //     if (self->job.__next_len.len_type != DATATYPE_NULL) {
            //         // read the length of the following data
            //         len_t dt_len = datatype_get_len(self->job.__next_len.len_type, self->job.__next_len.len_data);
            //         len_t member_size = size;
            //         size = datatype_calc_size(self->job.__next_len.len_type, self->job.__next_len.len_data, size);
            //         __reset_next_len(self);
            //         debug("calculated size %i for field %s based on len=%i, member_size=%i", size, cur_field->name, dt_len, member_size);
            //     }
                
            //     code_t resut = __serializer_read(self, field_name, datatype, pvalue, size);

            //     if (datatype_is_len(datatype)) {
            //         // write the length of the following data
            //         __capture_next_len(self, datatype, pvalue, field_name, "read");
            //     }
            // } else {
            //     // TODO: non-primitive types
            //     return CODE_UNIMPLEMENTED;
            // }

            if (self->job.cur_field_pos >= self->job.cur_field_size) {
                memcpy(cur_field->pvalue, self->data->buf + (self->job.cur_field_pos - self->job.cur_field_size), self->job.cur_field_size);
                debug("serializer[%i].read_available: read field '%s', value=0x%x", self->job.id, cur_field->name, *(int*)cur_field->pvalue);

                if (datatype_is_len(cur_field->type)) {
                    // write the length of the following data
                    __capture_next_len(self, cur_field->type, cur_field->pvalue, cur_field->name, "read");
                }

                event_emit(&self->on_async_read_field, self, cur_field);

                self->job.cur_field_index++;
                self->job.cur_field_pos = 0;
                self->job.cur_field_size = 0;
                cur_field = NULL;
                // if (self->job.cur_field_index < self->job.fields->count) {
                //     cur_field = &self->job.fields->fields[self->job.cur_field_index];
                // } else {
                //     cur_field = NULL;
                //     break;
                // }
            }
        }
    } while (self->job.pos < self->job.size &&
        self->job.cur_field_index < self->job.fields->count &&
        self->reader->can_read(self->reader));

    if (self->job.size > 0 && self->job.pos == self->job.size) {
            debug("serializer[%i].read_available: reached end of data, pos=%i, size=%i", self->job.id, self->job.pos, self->job.size);
        self->job.is_finished = true;
        return serializer_end_read(self);
    }
    
        //  {
        // result = self->reader->read_byte(self->reader, &self->data->buf[self->job.pos]);
        // if (result != CODE_SUCCESS) {
        //     return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->job.id);
        // }

        // debug("serializer[%i].read_byte: pos=%i, value=0x%x", self->job.id, self->job.pos, self->data->buf[self->job.pos - 1]);
        // self->job.pos++;
        // self->job.cur_field_pos++;

        // if (self->job.cur_field_pos >= cur_field->size) {
        //     memcpy(cur_field->pvalue, self->data->buf + (self->job.cur_field_pos - cur_field->size), cur_field->size);
        //     debug("serializer[%i].read_field: %s, value=0x%x", self->job.id, cur_field->name, *(int*)cur_field->pvalue);

        //     self->job.cur_field_index++;
        //     self->job.cur_field_pos = 0;
        //     if (self->job.cur_field_index < self->job.fields->count) {
        //         cur_field = &self->job.fields->fields[self->job.cur_field_index];
        //     } else {
        //         cur_field = NULL;
        //         break;
        //     }
        // }
    // }
    
    return result;
}

static void __serializer_rx_irq_handler(void *sender, void *arg) {
    serializer_t *self = (serializer_t*)arg;
    __serializer_read_available(self);
}

static code_t __serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->job.id, self->state);
    }

    if (size > 0) {
        self->state = SERIALIZER_STATE_READ;
        byte_t value[size];
        memcpy(value, pvalue, size);

        debug("serializer[%i].read (%ibytes): pos=%i, field=%s, value=0x%x", self->job.id, size, self->job.pos, field_name, value);
        code_t result = __validate_code(self, self->reader->read(self->reader, pvalue, size));
        if (result == CODE_SUCCESS) {
            self->job.pos += size;
        }

        return result;
    } else {
        info("serializer[%i].read: skipping empty field=%s", self->job.id, field_name);
        return CODE_SUCCESS;
    }
}

code_t serializer_begin_read(serializer_t *self) {
    if (self->reader == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_read: ERROR: reader is NULL", self->job.id);
    } else if (self->reader->cfg.caps & STREAM_CAPS_READ == 0) {
        return error(CODE_INVALID_ACTION, "serializer[%i].begin_read: ERROR: read operations not supported", self->job.id);
    }

    self->state = SERIALIZER_STATE_BEGIN_READ;

    __new_job(self);

    if (self->is_async && self->reader->irq_rx != NULL) {
        // debug("serializer[%i].begin_read: configuring as irq_async...", self->job.id);
    } else if (self->is_async) {
        // debug("serializer[%i].begin_read: configuring as manual_async...", self->job.id);
    } else {
        // self->job.id++;
        debug("serializer[%i].begin_read: reading size...", self->job.id);
        __serializer_read(self, "__size__", __SERIALIZER_SIZE_DATATYPE, &self->job.size, sizeof(self->job.size));
        debug("serializer[%i].begin_read: size=%i", self->job.id, self->job.size);
    }
    return CODE_SUCCESS;
}

code_t serializer_continue_read(serializer_t *self) {
    if (self->is_async) {
        return __serializer_read_available(self);
    } else {
        return error(CODE_INVALID_ACTION, "serializer[%i].continue_read: ERROR: not async", self->job.id);
    }
}

code_t serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->is_async) {
        warn("serializer[%i].read: WARNING: serializer_read async mode not supported, will result in memory leak", self->job.id);
        serialized_field_t *field = talloc(sizeof(serialized_field_t));
        *field = (serialized_field_t){
            .name = field_name,
            .type = datatype,
            .size = size,
            .len = 0,
            .pvalue = pvalue
        };
        return __add_job_field(self, field, true);
    }

    self->state = SERIALIZER_STATE_READ;
    len_t dt_size = datatype_get_size(datatype, 0);

    if (size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].read: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job.id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->job.__next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data
            len_t dt_len = datatype_get_len(self->job.__next_len.len_type, self->job.__next_len.len_data);
            len_t member_size = size;
            size = datatype_calc_size(self->job.__next_len.len_type, self->job.__next_len.len_data, size);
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
    if (self->is_async) {
        return __add_job_field(self, field, 1);
    } else {
        return serializer_read(self, field->name, field->type, field->pvalue, field->size);
    }
}

code_t serializer_read_fields(serializer_t *self, serialized_fields_t *fields) {
    if (self->is_async) {
        return __add_job_fields(self, fields, 1);
    } else {
        code_t result;
        self->job.fields = fields;
        for (int i = 0; i < fields->count; i++) {
            result = serializer_read_field(self, &fields->fields[i]);

            if (result != CODE_SUCCESS) {
                break;
            }
        }
        return result;
    }
}

code_t serializer_end_read(serializer_t *self) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->job.id, self->state);
    }

    self->state = SERIALIZER_STATE_IDLE;

    return CODE_SUCCESS;
}

void *serializer_get_obj(serializer_t *self, len_t start_offset) {
    return self->data->buf + (sizeof(self->job.size) + start_offset);
}