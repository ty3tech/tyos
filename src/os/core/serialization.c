#include "t3/serialization.h"
#include "t3/log.h"
#include "t3/time.h"


#define MAX_JOB_SIZE_BYTES (1024 * 4)
#define SERIALIZER_DEF_BUF_SIZE 256
#define __SERIALIZER_SIZE_DATATYPE DATATYPE_UINT32
#define SERIALIZER_HEADER_SIZE 4

static const char NULL_TERM = '\0';

static code_t __validate_code(serializer_t *self, code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "serializer[%i].error: code=%i, state=%i, pos=%i, buf=%s", self->job.id, code, self->state, self->job.pos, self->data->buf);
        self->state = SERIALIZER_STATE_ERROR;
    }
    return code;
}

static bool __can_begin_operation(serializer_t *self) {
    return self->state == SERIALIZER_STATE_IDLE || self->state == SERIALIZER_STATE_ERROR ||
        self->state == SERIALIZER_STATE_CANCELED;
}

static void __reset_job_fields(serializer_job_fields_t *job_fields) {
    job_fields->count = 0;
    job_fields->cur_array_remain = 0;
    job_fields->fields = NULL;
    job_fields->parent = NULL;
    job_fields->cur_obj = NULL;
    job_fields->cur_field_index = 0;
    job_fields->cur_field_pos = 0;
    job_fields->cur_field_size = 0;
    job_fields->next_len.len_data = NULL;
    job_fields->next_len.len_type = DATATYPE_NULL;
}

static serializer_job_fields_t *__new_job_fields(serializer_t *self) {
    serializer_job_fields_t *job_fields = talloc(sizeof(serializer_job_fields_t));
    __reset_job_fields(job_fields);
    return job_fields;
}

static serializer_job_fields_t * __dispose_job_fields(serializer_job_fields_t *job_fields) {
    if (job_fields != NULL) {
        if (job_fields->fields != NULL) {
            tfree(job_fields->fields, sizeof(serialized_field_t*) * job_fields->count);
            job_fields->fields = NULL; 
        }

        if (job_fields->parent != NULL) {
            serializer_job_fields_t *parent = job_fields->parent;
            tfree(job_fields, sizeof(serializer_job_fields_t));
            return parent; 
        } else {
            // if parent was already null then we've reached the top of the hierarchy
            return job_fields;
        }
    } else {
        error(CODE_NULL_REF, "serializer.dispose_job_fields: ERROR: job_fields is NULL");
        return NULL;
    }
}

static void __reset_job(serializer_t *self) {
    self->job.pos = 0;
    self->job.size = 0;
    self->job.is_finished = false;
    self->job.start_ticks = 0;

    // reset any hierarchical fields left over from previous job (should already be cleaned up)
    while (self->job.job_fields->parent != NULL) {
        self->job.job_fields = __dispose_job_fields(self->job.job_fields);
    }

    // // finally reset the top level fields
    __reset_job_fields(self->job.job_fields);

    // TODO: memset necessary? what's the overhead?
    self->data->buf = memset(self->data->buf, 0, self->data->size);
}

static void __new_job(serializer_t *self) {
    __reset_job(self);
    self->job.id = self->job.id++;
    self->job.start_ticks = get_ticks();
}

void __capture_next_len(serializer_t *self, datatype_t datatype, void *pvalue, const char *field_name, const char *action) {
    self->job.job_fields->next_len.len_type = datatype;
    self->job.job_fields->next_len.len_data = pvalue;
    len_t dt_len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
    debug("serializer[%i].%s: field %s captured next_len=%i", self->job.id, action, field_name, dt_len);
}

void __reset_next_len(serializer_t *self) {
    self->job.job_fields->next_len.len_type = DATATYPE_NULL;
    self->job.job_fields->next_len.len_data = NULL; // TODO: free?
}

static code_t __add_job_fields(serializer_t *self, serializer_job_fields_t *job_fields, serialized_fields_t *fields, bool was_allocated) {
    void *result = trealloc(job_fields->fields, (job_fields->count + fields->count) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields, count=%i", self->job.id, fields->count);
    }
    job_fields->fields = result;
    for (int i = 0; i < fields->count; i++) {
        job_fields->fields[job_fields->count++] = &fields->fields[i];
    }
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
}

static code_t __add_job_field(serializer_t *self, serializer_job_fields_t *job_fields, serialized_field_t *field, bool was_allocated) {
    void *result = trealloc(job_fields->fields, (job_fields->count + 1) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields: %s", self->job.id, field->name);
    }
    job_fields->fields = result;
    job_fields->fields[job_fields->count++] = field;
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
}

len_t serialized_fields_size(serialized_fields_t *fields) {
    len_t size = 0;
    for (int i = 0; i < fields->count; i++) {
        size += fields->fields[i].size * fields->fields[i].len; //array data
        if (fields->fields[i].type == DATATYPE_STRING) {
            size++; // null-terminator
        }
    }
    return size;
}

// TODO: options for separating read/write buffers to allow concurrent read/write operations?
void serializer_init(serializer_t *self, bytes_t *data, stream_t *reader, stream_t *writer) {
    self->reader = reader;
    self->writer = writer;
    self->job.job_fields = __new_job_fields(self);
    event_init(&self->on_async_read_field);
    event_init(&self->on_job_finished);
    
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    serializer_reset(self);
}

//==== WRITE ====
code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->job.id, self->state);
    }

    self->state = SERIALIZER_STATE_WRITE;

    if (datatype == DATATYPE_STRING) {
        // force string length to max 255
        if (size > 255) {
            return error(CODE_OVERFLOW, "serializer[%i].write: ERROR: string length=%i > 255", self->job.id, size);
        }
        byte_t len = (byte_t)size;
        self->writer->write_byte(self->writer, &len);
        self->job.pos++;
        debug("  >> byte %i/%i, strlen=%i", 1 + self->job.pos, self->job.size, len);

        char *str = *(char**)pvalue;
        pvalue = str;
    }
    
    if (size > 0) {
        // if (datatype == DATATYPE_PTR) {
        //     ptr_t ptr = *((ptr_t*)pvalue);
        //     debug("extracted ptr=0x%p from pvalue=0x%p", ptr, pvalue);
        //     pvalue = ptr;
        // }
        code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
        
        if (result == CODE_SUCCESS) {
            debug("serializer[%i].write_field: %s | pos=%i, size=%i, value=%s", self->job.id, field_name, self->job.pos, size, datatype_to_string(datatype, pvalue, size));
            for (int i = 0; i < size; i++) {
                debug("  >> byte %i/%i, value=0x%x", 1 + self->job.pos + i, self->job.size, *(byte_t*)(pvalue + i));
            }
            
            self->job.pos += size;
        } else {
            return error(result, "serializer[%i].write: ERROR: write failed", self->job.id);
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
    } else if (!__can_begin_operation(self)) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_write: invalid state=%i", self->job.id, self->state);
    }

    self->state = SERIALIZER_STATE_BEGIN_WRITE;
    self->job.pos = 0;
    self->job.size = size + sizeof(self->job.size);
    self->job.id++;
    debug("serializer[%i].begin_write: size=%i(+%i)", self->job.id, size, sizeof(self->job.size));
    return __serializer_write(self, "__size__", __SERIALIZER_SIZE_DATATYPE, &self->job.size, sizeof(self->job.size));
}

bool serializer_is_writing(serializer_t *self) {
    return self->state == SERIALIZER_STATE_WRITE || self->state == SERIALIZER_STATE_BEGIN_WRITE;
}

code_t serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;
    debug("serializer[%i].end_write: pos=%i, size=%i", self->job.id, self->job.pos, self->job.size);
    // return bytes_view(self->data, 0, self->job.pos);
    return CODE_SUCCESS;
}

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = datatype_get_size(datatype, size, pvalue);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job.id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data, ensure it agrees with provided len
            len_t dt_len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
            __reset_next_len(self);
            if (len != dt_len) {
                return error(CODE_ERROR, "serializer[%i].write: ERROR: len mismatch: len=%i != dt_len=%i, field=%s, pvalue=0x%x", self->job.id, len, dt_len, field_name, pvalue);
            } else {
                debug("serializer[%i].write: field %s dt_len=%i matches len=%i", self->job.id, field_name, dt_len, len);
            }
        } else if (datatype == DATATYPE_STRING) {
            // char *str = *(char**)pvalue;
            // pvalue = str;

            // if it is a string, ensure it is null-terminated?
            // if (len > 0 && ((char*)pvalue)[len - 1] != '\0') {
            //     // char *str = char[len + 1] = {0};
            //     // memcpy(str, pvalue, len);
            //     // strcat(str, '\0'); // ensure null-terminated (just in case
            //     // str[len - 1] = '\0';
            //     // pvalue = &str;

            //     return error(CODE_INVALID_DATA, "serializer[%i].write: ERROR: string is not null-terminated, field=%s", self->job.id, field_name, pvalue);
            // }
        } else if (len > 1) {
            // write the length of the following data
            return error(CODE_INVALID_STATE, "serializer[%i].write: ERROR: len=%i > 0 but job.__next_len is not set by previous field. field=%s, pvalue=0x%x", self->job.id, len, field_name, pvalue);
        }

        code_t result = __serializer_write(self, field_name, datatype, pvalue, size * len);

        if (datatype_is_len(datatype)) {
            // write the length of the following data
            __capture_next_len(self, datatype, pvalue, field_name, "write");
        }

        return result;
    } else {
        // TODO: non-primitive types
        return error(CODE_UNIMPLEMENTED, "serializer[%i].write: got 0 size datatype: %i which is not implemented", self->job.id, datatype);
    }
}

code_t serializer_write_field(serializer_t *self, serialized_field_t *field) {
    if (field->type == DATATYPE_OBJECT) {
        code_t result = CODE_SUCCESS;
        len_t len = 1;
        if (self->job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // if it is an array of objects, ensure it is non-zero
            len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
            __reset_next_len(self);
        }
        
        if (len > 0) { 
            // make sure and check len first even if value is null,
            // because we need to ensure next_len gets reset properly
            self->job.job_fields->cur_obj = field->pvalue;

            if (field->runtime_obj != NULL) {
                for (int i = 0; i < len; i++) {
                // if (((ptr_t)field->pvalue == NULL)) {
                //     info("serializer[%i].write_field: skipping NULL object field=%s", self->job.id, field->name);
                // } else 
                    serialized_fields_t *fields = field->runtime_obj->runtime->serializable.get_fields(self->job.job_fields->cur_obj);
                    if (fields != NULL) {
                        debug("BEGIN writing object field[%i] %s", i, field->name);
                        result = serializer_write_fields(self, fields);
                        debug("END writing object field[%i] %s", i, field->name);

                        if (result != CODE_SUCCESS) {
                            error(result, "serializer[%i].write_field: ERROR: failed to write object field[%i] %s", self->job.id, i, field->name);
                            break;
                        }
                        // field->runtime_obj->runtime->disposable.dispose(field->runtime_obj->impl);
                    } else {
                        error(CODE_NULL_REF, "serializer[%i].write_field: ERROR: field %s is OBJECT type but fields is NULL", self->job.id, field->name);
                    }

                    self->job.job_fields->cur_obj = (self->job.job_fields->cur_obj + field->size);
                }
            } else {
                error(CODE_NULL_REF, "serializer[%i].write_field: ERROR: field %s is OBJECT type but serializable is NULL", self->job.id, field->name);
            }

            self->job.job_fields->cur_obj = NULL;
        } else {
            debug("serializer[%i].write_field: skipping empty object array field=%s", self->job.id, field->name);
        }
        return result;
    } else {
        return serializer_write(self, field->name, field->type, field->pvalue, field->size, field->len);
    }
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
    } else if (self->job.job_fields->fields == NULL || self->job.job_fields->count < 1) {
        return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: fields is NULL", self->job.id);
    } else if (self->job.job_fields->cur_field_index < 0) {
        self->job.job_fields->cur_field_index = 0;
        self->job.job_fields->cur_field_pos = 0;
    } else if (self->job.job_fields->cur_field_index >= self->job.job_fields->count) {
        return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: job_field_index=%i >= job_fields_count=%i", 
            self->job.id, self->job.job_fields->cur_field_index, self->job.job_fields->count);
    } else if (self->job.pos >= self->data->size) {
        error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: pos=%i >= data_size=%i, forced to expand data buffer", self->job.id, self->job.pos, self->data->size);
        if (!try(bytes_grow(self->data, SERIALIZER_DEF_BUF_SIZE))) {
            return error(CODE_ALLOC_FAIL, "serializer[%i].read_available: ERROR: failed to expand data buffer", self->job.id);
        }
    }

    code_t result;

    if (self->job.size > 0 && self->job.pos >= self->job.size) {
        warn("serializer[%i].read_available: already at end of data, pos=%i, size=%i", self->job.id, self->job.pos, self->job.size);
        goto finish;
    }

    serialized_field_t *cur_field = NULL;
    self->state = SERIALIZER_STATE_READ;

    do {
        if (self->job.pos >= sizeof(self->job.size)) {
            // we've already read the overall job size, now we're reading the data
            if (cur_field == NULL) {
begin_field:
                cur_field = self->job.job_fields->fields[self->job.job_fields->cur_field_index];
                if (cur_field == NULL) {
                    return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: cur_field is NULL", self->job.id);
                }
                self->job.job_fields->cur_field_size = cur_field->size;

                if (self->job.job_fields->next_len.len_type != DATATYPE_NULL) {
                    // read the length of the following data
                    len_t dt_len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
                    self->job.job_fields->cur_field_size = cur_field->size;
                    // len_t member_size = cur_field->size;
                    // self->job.job_fields->cur_field_size = datatype_calc_size(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data, member_size);
                    self->job.job_fields->cur_array_remain = dt_len;
                    __reset_next_len(self);
                    // debug("calculated size %i for field %s based on len=%i, member_size=%i", self->job.cur_field_size, cur_field->name, dt_len, member_size);
                } else {
                    self->job.job_fields->cur_array_remain = 1;
                }

                if (self->job.job_fields->cur_array_remain == 0) {
                    // skip any empty fields
                    goto next_field;
                }

                if (self->job.job_fields->cur_field_pos == 0) {
                    if (cur_field->type == DATATYPE_STRING) {
                        // read the length of the string
                        byte_t len;
                        result = self->reader->read_byte(self->reader, &len);
                        if (result != CODE_SUCCESS) {
                            return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->job.id);
                        }
                        cur_field->len = len;
                        self->job.job_fields->cur_array_remain = len;
                        self->job.pos++;
                        debug("  << byte %i/%i, strlen=%i", self->job.pos, self->job.size, len);

                        if (len < 1) {
                            // skip any empty strings
                            goto next_field;
                        }
                    } else if (cur_field->type == DATATYPE_OBJECT) {
begin_obj:
                        debug("begin reading object field %s", cur_field->name);
                        // create new job_fields level for the object
                        serializer_job_fields_t *job_fields = __new_job_fields(self);
                        job_fields->parent = self->job.job_fields;
                        job_fields->cur_obj = self->job.job_fields->cur_obj;
                        
                        self->job.job_fields = job_fields;
                        if (self->job.job_fields->cur_obj == NULL) {
                            // set the current object pointer to the beginning of the object (first field)
                            self->job.job_fields->cur_obj = cur_field->runtime_obj->impl;
                            // self->job.job_fields->cur_obj = self->data->buf + self->job.pos;
                        } else {
                            // else we're in an array of objects, move the pointer forward  
                            self->job.job_fields->cur_obj += self->job.job_fields->cur_field_size;
                        } 

                        if (cur_field->runtime_obj->runtime->reset != NULL) {
                            cur_field->runtime_obj->runtime->reset(self->job.job_fields->cur_obj);
                        }
                        serialized_fields_t *obj_fields = cur_field->runtime_obj->runtime->serializable.
                            get_fields(self->job.job_fields->cur_obj);
                        __add_job_fields(self, job_fields, obj_fields, true);

                        self->job.job_fields->cur_field_index = 0;
                        self->job.job_fields->cur_field_pos = 0;
                        self->job.job_fields->cur_field_size = 0;
                        cur_field = NULL;

                        goto begin_field;
                    } else {
                        debug("serializer[%i].begin_field: %s", self->job.id, cur_field->name);
                    }
                }
            }

            result = self->reader->read_byte(self->reader, cur_field->pvalue + self->job.job_fields->cur_field_pos);
            if (result != CODE_SUCCESS) {
                return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->job.id);
            }

            // debug("  << byte %i/%i, value=0x%x", self->job.pos, self->job.size, *(byte_t*)(cur_field->pvalue + self->job.cur_field_pos));
            self->job.pos++;
            self->job.job_fields->cur_field_pos++;

            if (self->job.job_fields->cur_field_pos >= self->job.job_fields->cur_field_size) {
                // debug("serializer[%i].end_field: %s=%s, bytes %i-%i", self->job.id, cur_field->name, 
                //     datatype_to_string(cur_field->type, cur_field->pvalue, cur_field->size),
                //     self->job.pos - self->job.cur_field_size, (self->job.pos - self->job.cur_field_size) + (self->job.cur_field_size - 1));

                if (datatype_is_len(cur_field->type)) {
                    // write the length of the following data
                    __capture_next_len(self, cur_field->type, cur_field->pvalue, cur_field->name, "read");
                }

                event_emit(&self->on_async_read_field, self, cur_field);

                if (self->state == SERIALIZER_STATE_CANCELED) {
                    // job was canceled, bail
                    warn("job canceled, bailing...");
                    return CODE_ERROR;
                }

next_field:
                if (self->job.job_fields->cur_array_remain > 0) {
                    self->job.job_fields->cur_array_remain--;
                }

                if (self->job.job_fields->cur_obj != NULL && self->job.job_fields->cur_field_index >= self->job.job_fields->count &&
                    self->job.job_fields->cur_array_remain == 0) {
                    // finished reading object
                    if (self->job.job_fields->parent == NULL) {
                        return error(CODE_INVALID_STATE, "serializer[%i].read_available: ERROR: finished obj but job_fields->parent is NULL", self->job.id);
                    } else {
                        // move back up to parent object and continue where we left off
                        serializer_job_fields_t *obj_fields = self->job.job_fields;
                        self->job.job_fields = self->job.job_fields->parent;
                        tfree(obj_fields->fields, sizeof(serialized_field_t*) * obj_fields->count);
                        tfree(obj_fields, sizeof(serializer_job_fields_t));

                        if (self->job.job_fields->cur_array_remain > 0) {
                            self->job.job_fields->cur_array_remain--;
                            if (self->job.job_fields->cur_array_remain > 0) {
                                // we're iterating over an array of objects, move the pointer forward
                                goto begin_obj;
                            } else {
                                self->job.job_fields->cur_obj = NULL;
                                debug("finished reading object field %s", cur_field->name);
                            }
                        }
                    }
                }

                self->job.job_fields->cur_field_index++;
                self->job.job_fields->cur_field_pos = 0;
                self->job.job_fields->cur_field_size = 0;

                cur_field = NULL;
            }
        } else {
            // still reading initial size data
            if (self->job.pos == 0) {
                // debug("serializer[%i].begin_field: __size__", self->job.id);
            }
            
            result = self->reader->read_byte(self->reader, ((byte_t*)&self->job.size + self->job.pos));
            if (result != CODE_SUCCESS) {
                return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->job.id);
            }

            // debug("  << byte %i/?, value=0x%x", self->job.pos, *((byte_t*)&self->job.size + self->job.pos));
            self->job.pos++;

            if (self->job.pos == sizeof(self->job.size)) {
                // read the size of the data
                // debug("serializer[%i].end_field: __size__=%i(+%i)", self->job.id, self->job.size - sizeof(self->job.size), sizeof(self->job.size));
                // size is being sent with the sizeof(size) included in it
                // self->job.size += sizeof(self->job.size);
                if (self->job.size == 0) {
                    serializer_cancel_job(self);
                    return error(CODE_INVALID_DATA, "serializer[%i].read_available: ERROR: received data size is 0", self->job.id);
                } else if (self->job.size > self->data->size) {
                    if (self->job.size > MAX_JOB_SIZE_BYTES) {
                        serializer_cancel_job(self);
                        return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: receieved data too large, size=%i", self->job.id, self->job.size);
                    } else {
                        warn("serializer[%i].read_available: WARNING: data buffer too small, resizing to %i", self->job.id, self->job.size);
                        bytes_grow(self->data, self->job.size - self->data->size);
                    }
                }
            }
        }
    } while (self->job.pos < self->job.size &&
        self->job.job_fields->cur_field_index < self->job.job_fields->count &&
        self->reader->can_read(self->reader));

    if (self->job.size > 0 && self->job.pos >= self->job.size) {
finish:
        debug("serializer[%i].read_available: reached end of data, pos=%i, size=%i", self->job.id, self->job.pos, self->job.size);
        self->job.is_finished = true;
        result = serializer_end_read(self);
        event_emit(&self->on_job_finished, self, self->data->buf);
    }
    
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
    } else if (!__can_begin_operation(self)) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_read: invalid state=%i", self->job.id, self->state);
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

bool serializer_is_reading(serializer_t *self) {
    return self->state == SERIALIZER_STATE_READ || self->state == SERIALIZER_STATE_BEGIN_READ;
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
        return __add_job_field(self, self->job.job_fields, field, true);
    }

    self->state = SERIALIZER_STATE_READ;
    len_t dt_size = datatype_get_size(datatype, 0, pvalue);

    if (size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].read: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->job.id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data
            len_t dt_len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
            len_t member_size = size;
            size = datatype_calc_size(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data, size);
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
    // if (field->type == DATATYPE_OBJECT) {
    //         len_t len = 1;
    //         if (self->job.job_fields->next_len.len_type != DATATYPE_NULL) {
    //             // if it is an array of objects, ensure it is non-zero
    //             len = datatype_get_len(self->job.job_fields->next_len.len_type, self->job.job_fields->next_len.len_data);
    //             __reset_next_len(self);
    //         }

    //         if (len > 0 && (ptr_t)field->pvalue != NULL) {
    //             if (field->runtime_obj != NULL) {
    //                 serialized_fields_t *fields = field->runtime_obj->runtime->serializable.get_fields(field->runtime_obj->impl);
    //                 if (fields != NULL) {
    //                     debug("begin reading object field %s", field->name);
    //                     code_t result = 0;

    //                     result = serializer_read_fields(self, fields);

    //                     if (result != CODE_SUCCESS) {
    //                         return error(result, "serializer[%i].read_field: ERROR: failed to read object field %s", self->job.id, field->name);
    //                     }

    //                     return result;
    //                 } else {
    //                     error(CODE_NULL_REF, "serializer[%i].read_field: ERROR: field %s is OBJECT type but fields is NULL", self->job.id, field->name);
    //                 }
    //             } else {
    //                 error(CODE_NULL_REF, "serializer[%i].read_field: ERROR: field %s is OBJECT type but serializable is NULL", self->job.id, field->name);
    //             }
    //         } else {
    //             info("serializer[%i].read_field: skipping NULL object field=%s", self->job.id, field->name);
    //         }
    // } else {
        if (self->is_async) {
            return __add_job_field(self, self->job.job_fields, field, 1);
        } else {
            return serializer_read(self, field->name, field->type, field->pvalue, field->size);
        }
    // }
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
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->job.id, self->state);
    }

    self->state = SERIALIZER_STATE_IDLE;

    return CODE_SUCCESS;
}

void *serializer_get_obj(serializer_t *self, len_t start_offset) {
    return self->data->buf + start_offset;
}

void serializer_cancel_job(serializer_t *self) {
    self->state = SERIALIZER_STATE_CANCELED;
    // __reset_job(self);
    warn("serializer[%i].cancel_job: job cancelled", self->job.id);
}

void serializer_reset(serializer_t *self) {
    __reset_job(self);
    self->state = SERIALIZER_STATE_IDLE;
}

