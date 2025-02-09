#include "t3/serialization.h"
#include "t3/core/log.h"
#include "t3/core/time.h"


#if OS_CAPS(CORE_SERIALIZATION)


#define MAX_JOB_SIZE_BYTES (1024 * 4)
#define SERIALIZER_DEF_BUF_SIZE 256
#define __SERIALIZER_SIZE_DATATYPE DATATYPE_UINT32
#define SERIALIZER_HEADER_SIZE 4

// static const char NULL_TERM = '\0';
static idgen_t __idgen = {0};

static code_t __validate_code(serializer_t *self, code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "serializer[%i].error: code=%i, state=%i, pos=%i, buf=%s", self->rx_job.id, code, self->state, self->rx_job.pos, self->data->buf);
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
    job_fields->cur_field_is_array = false;
    job_fields->cur_field_index = 0;
    job_fields->cur_field_pos = 0;
    job_fields->cur_field_size = 0;
    job_fields->next_len.len_data = NULL;
    job_fields->next_len.len_type = DATATYPE_NULL;
}

static serializer_job_fields_t *__new_job_fields(serializer_t *self) {
    serializer_job_fields_t *job_fields = mem->alloc(sizeof(serializer_job_fields_t));
    __reset_job_fields(job_fields);
    return job_fields;
}

static serializer_job_fields_t * __dispose_job_fields(serializer_job_fields_t *job_fields) {
    if (job_fields != NULL) {
        if (job_fields->fields != NULL) {
            mem->free(job_fields->fields);
            job_fields->fields = NULL; 
        }

        if (job_fields->parent != NULL) {
            serializer_job_fields_t *parent = job_fields->parent;
            mem->free(job_fields);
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

static void __reset_job(serializer_t *self, serializer_job_t *job) {
    job->pos = 0;
    job->size = 0;
    job->is_finished = false; 
    job->runtime_obj = NULL;
#if OS_CAPS(CORE_TIME)
    job->start_ticks = 0;
    job->updated_ticks = 0;
#endif

    // reset any hierarchical fields left over from previous rx_job (should already be cleaned up)
    do {
        job->job_fields = __dispose_job_fields(job->job_fields);
    } while (job->job_fields->parent != NULL);

    // // finally reset the top level fields
    __reset_job_fields(job->job_fields);

    // TODO: memset necessary? what's the overhead?
    // self->data->buf = memset(self->data->buf, 0, self->data->size);
}

static void __new_job(serializer_t *self, serializer_job_t *job) {
    __reset_job(self, job);
    job->id = idgen_next(&__idgen);
#if OS_CAPS(CORE_TIME)
    job->start_ticks = hal_get_ticks();
    job->updated_ticks = job->start_ticks;
#endif
}

void __capture_next_len(serializer_t *self, serializer_job_t *job, datatype_t datatype, void *pvalue, const char *field_name, const char *action) {
    job->job_fields->next_len.len_type = datatype;
    job->job_fields->next_len.len_data = pvalue;
    len_t dt_len = datatype_get_len(job->job_fields->next_len.len_type, job->job_fields->next_len.len_data);
    debug("serializer[%i].%s: field %s captured next_len=%i", job->id, action, field_name, dt_len);
}

void __reset_next_len(serializer_t *self, serializer_job_t *job) {
    job->job_fields->next_len.len_type = DATATYPE_NULL;
    job->job_fields->next_len.len_data = NULL; // TODO: free?
}

static code_t __add_job_fields(serializer_t *self, serializer_job_t *job, serialized_fields_t *fields) {
    serializer_job_fields_t *job_fields = job->job_fields;
    void *result = mem->realloc(job_fields->fields, (job_fields->count + fields->count) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields, count=%i", job->id, fields->count);
    }
    job_fields->fields = result;
    for (int i = 0; i < fields->count; i++) {
        job_fields->fields[job_fields->count++] = &fields->fields[i];
    }
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
}

static code_t __add_job_field(serializer_t *self, serializer_job_t *job, serialized_field_t *field) {
    serializer_job_fields_t *job_fields = job->job_fields;
    void *result = mem->realloc(job_fields->fields, (job_fields->count + 1) * sizeof(serialized_field_t*));
    if (result == NULL) {
        return error(CODE_ALLOC_FAIL, "serializer[%i].read: ERROR: failed to allocate memory for fields: %s", job->id, field->name);
    }
    job_fields->fields = result;
    job_fields->fields[job_fields->count++] = field;
    // TODO: keep track of allocated fields and free when done?
    return CODE_SUCCESS;
}

len_t runtime_obj_size(runtime_obj_t *runtime_obj) {
    return serialized_fields_size(runtime_obj->runtime->serializable.get_fields(runtime_obj->impl));
}

len_t serialized_fields_size(serialized_fields_t *fields) {
    len_t size = 0;
    datatype_len_t next_len = { .len_type = DATATYPE_NULL, .len_data = NULL };

    for (int i = 0; i < fields->count; i++) {
        // len_t len = fields->fields[i].len;
        bool is_array = false;
        
        if (next_len.len_type != DATATYPE_NULL) {
            datatype_get_len(next_len.len_type, next_len.len_data);
            next_len.len_type = DATATYPE_NULL;
            next_len.len_data = NULL;
            is_array = true;
        }
        
        if (fields->fields[i].type == DATATYPE_OBJECT 
            &&fields->fields[i].runtime_obj != NULL 
            && fields->fields[i].runtime_obj->runtime->serializable.get_fields != NULL) {
            void *cur_obj;
            if (is_array) {
                cur_obj = *(ptr_t*)fields->fields[i].pvalue;
            } else {
                cur_obj = fields->fields[i].pvalue;
            }
            for (int iobj = 0; iobj < fields->fields[i].len; iobj++) {
                size += serialized_fields_size(fields->fields[i].runtime_obj->runtime->serializable.get_fields(cur_obj));
                cur_obj += fields->fields[i].size;
            }
        } else {
            size += fields->fields[i].size * fields->fields[i].len; //array data

            if (datatype_is_len(fields->fields[i].type)) {
                // write the length of the following data
                next_len.len_type = fields->fields[i].type;
                next_len.len_data = fields->fields[i].pvalue;
            }

            if (fields->fields[i].type == DATATYPE_STRING) {
                size++; // null-terminator
            }
        }
    }
    return size;
}

// TODO: options for separating read/write buffers to allow concurrent read/write operations?
void serializer_init(serializer_t *self, bytes_t *data, stream_t *reader, stream_t *writer) {
    self->post_process_jobs = false;
    self->reader = reader;
    self->writer = writer;
    self->rx_job.job_fields = __new_job_fields(self);
    self->tx_job.job_fields = __new_job_fields(self);
#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_async_read_field);
    event_init(&self->on_job_finished);
    event_init(&self->on_job_canceled);
#endif
    if (data == NULL) {
        self->data = bytes_alloc(SERIALIZER_DEF_BUF_SIZE);
    } else {
        self->data = data;
    }

    serializer_reset_job(self, &self->rx_job);
    serializer_reset_job(self, &self->tx_job);
}



//======== WRITE =================================================
//================================================================
code_t __serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_WRITE && self->state != SERIALIZER_STATE_BEGIN_WRITE) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->tx_job.id, self->state);
    }

    self->state = SERIALIZER_STATE_WRITE;

    if (datatype == DATATYPE_STRING) {
        // force string length to max 255
        if (size > 255) {
            return error(CODE_OVERFLOW, "serializer[%i].write: ERROR: string length=%i > 255", self->tx_job.id, size);
        }
        byte_t len = (byte_t)size;
        self->writer->write_byte(self->writer, &len);
        debug("  >> byte %i/%i, strlen=%i", 1 + self->tx_job.pos, self->tx_job.size, len);
        self->tx_job.pos++;

        char *str = (char*)pvalue;

        size_t str_len = strlen(str);

        if (str_len != size) {
            error(CODE_INVALID_DATA, "serializer[%i].write: ERROR: string length=%i != size=%i", self->tx_job.id, str_len, size);
        }
        
        pvalue = str;
    }
    
    if (size > 0) {
        code_t result = __validate_code(self, self->writer->write(self->writer, pvalue, size));
        
        if (result == CODE_SUCCESS) {
            debug("serializer[%i].write_field: %s | pos=%i, size=%i, value=%s", self->tx_job.id, field_name, self->tx_job.pos, size, datatype_to_string(datatype, pvalue, size));
            for (int i = 0; i < size; i++) {
                debug("  >> byte %i/%i, value=0x%x", 1 + self->tx_job.pos + i, self->tx_job.size, *(byte_t*)(pvalue + i));
            }
            
            self->tx_job.pos += size;
        } else {
            return error(result, "serializer[%i].write: ERROR: write failed", self->tx_job.id);
        }
        
        return result;
    } else {
        info("serializer[%i].write: skipping empty field=%s", self->tx_job.id, field_name);
        return CODE_SUCCESS;
    }
}

code_t serializer_begin_write_obj(serializer_t *self, runtime_obj_t *runtime_obj) {
    serialized_fields_t *fields = runtime_obj->runtime->serializable.get_fields(runtime_obj->impl);
    if (fields == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_write_obj: ERROR: fields is NULL", self->tx_job.id);
    } else if (fields->count < 1) {
        return error(CODE_INVALID_DATA, "serializer[%i].begin_write_obj: ERROR: fields count=%i < 1", self->tx_job.id, fields->count);
    } else if (serializer_begin_write(self, serialized_fields_size(fields)) != CODE_SUCCESS) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_write_obj: ERROR: failed to begin write", self->tx_job.id);
    }

    self->tx_job.runtime_obj = runtime_obj;

    return serializer_write_fields(self, fields);
}

code_t serializer_begin_write(serializer_t *self, len_t size) {
    if (self->writer == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_write: ERROR: writer is NULL", self->tx_job.id);
    // } else if (self->reader->cfg.caps & STREAM_CAPS_WRITE == 0) {
    } else if (!has_flags(self->reader->cfg.caps, STREAM_CAPS_WRITE)) {
        return error(CODE_INVALID_ACTION, "serializer[%i].begin_write: ERROR: write operations not supported", self->tx_job.id);
    } else if (!__can_begin_operation(self)) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_write: invalid state=%i", self->tx_job.id, self->state);
    }

    self->state = SERIALIZER_STATE_BEGIN_WRITE;
    __new_job(self, &self->tx_job);
    self->tx_job.pos = 0;
    self->tx_job.size = size + sizeof(self->tx_job.size);
    self->tx_job.id++;
    debug("serializer[%i].begin_write: size=%i(+%i)", self->tx_job.id, size, sizeof(self->tx_job.size));
    return __serializer_write(self, "__size__", __SERIALIZER_SIZE_DATATYPE, &self->tx_job.size, sizeof(self->tx_job.size));
}

bool serializer_is_writing(serializer_t *self) {
    return self->state == SERIALIZER_STATE_WRITE || self->state == SERIALIZER_STATE_BEGIN_WRITE;
}

code_t serializer_write(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size, len_t len) {
    self->state = SERIALIZER_STATE_WRITE;
    len_t dt_size = datatype_get_size(datatype, size, pvalue);
    if (dt_size > 0) {
        if (dt_size != size) {
            error(CODE_ERROR, "serializer[%i].write: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->tx_job.id, dt_size, size, field_name, pvalue);
            return CODE_ERROR;
        }

        if (self->tx_job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data, ensure it agrees with provided len
            len_t dt_len = datatype_get_len(self->tx_job.job_fields->next_len.len_type, self->tx_job.job_fields->next_len.len_data);
            __reset_next_len(self, &self->tx_job);
            if (len != dt_len) {
                return error(CODE_ERROR, "serializer[%i].write: ERROR: len mismatch: len=%i != dt_len=%i, field=%s, pvalue=0x%x", self->tx_job.id, len, dt_len, field_name, pvalue);
            } else {
                debug("serializer[%i].write: field %s dt_len=%i matches len=%i", self->tx_job.id, field_name, dt_len, len);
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

            //     return error(CODE_INVALID_DATA, "serializer[%i].write: ERROR: string is not null-terminated, field=%s", self->tx_job.id, field_name, pvalue);
            // }
        } else if (len > 1) {
            // write the length of the following data
            return error(CODE_INVALID_STATE, "serializer[%i].write: ERROR: len=%i > 0 but tx_job.__next_len is not set by previous field. field=%s, pvalue=0x%x", self->tx_job.id, len, field_name, pvalue);
        }

        code_t result = __serializer_write(self, field_name, datatype, pvalue, size * len);

        if (datatype_is_len(datatype)) {
            // write the length of the following data
            __capture_next_len(self, &self->tx_job, datatype, pvalue, field_name, "write");
        }

        return result;
    } else {
        // TODO: non-primitive types
        return error(CODE_UNIMPLEMENTED, "serializer[%i].write: got 0 size datatype: %i which is not implemented", self->tx_job.id, datatype);
    }
}

code_t serializer_write_field(serializer_t *self, serialized_field_t *field) {
    if (field->type == DATATYPE_OBJECT) {
        code_t result = CODE_SUCCESS;
        len_t len = 1;
        bool is_array = false;
        if (self->tx_job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // if it is an array of objects, ensure it is non-zero
            len = datatype_get_len(self->tx_job.job_fields->next_len.len_type, self->tx_job.job_fields->next_len.len_data);
            is_array = true;
            __reset_next_len(self, &self->tx_job);
        }
        
        if (len > 0) { 
            // make sure and check len first even if value is null,
            // because we need to ensure next_len gets reset properly
            self->tx_job.job_fields->cur_obj = field->pvalue;

            if (is_array) {
                self->tx_job.job_fields->cur_obj = *(ptr_t*)field->pvalue;
            } else {
                self->tx_job.job_fields->cur_obj = field->pvalue;
            }

            if (field->runtime_obj != NULL) {
                for (int i = 0; i < len; i++) {
                // if (((ptr_t)field->pvalue == NULL)) {
                //     info("serializer[%i].write_field: skipping NULL object field=%s", self->tx_job.id, field->name);
                // } else 
                    serialized_fields_t *fields = field->runtime_obj->runtime->serializable.get_fields(self->tx_job.job_fields->cur_obj);
                    if (fields != NULL) {
                        debug("BEGIN writing object field[%i] %s", i, field->name);
                        result = serializer_write_fields(self, fields);
                        debug("END writing object field[%i] %s", i, field->name);

                        if (result != CODE_SUCCESS) {
                            error(result, "serializer[%i].write_field: ERROR: failed to write object field[%i] %s", self->tx_job.id, i, field->name);
                            break;
                        }
                        // field->runtime_obj->runtime->disposable.dispose(field->runtime_obj->impl);
                    } else {
                        error(CODE_NULL_REF, "serializer[%i].write_field: ERROR: field %s is OBJECT type but fields is NULL", self->tx_job.id, field->name);
                    }

                    self->tx_job.job_fields->cur_obj = (self->tx_job.job_fields->cur_obj + field->size);
                }
            } else {
                error(CODE_NULL_REF, "serializer[%i].write_field: ERROR: field %s is OBJECT type but serializable is NULL", self->tx_job.id, field->name);
            }

            self->tx_job.job_fields->cur_obj = NULL;
        } else {
            debug("serializer[%i].write_field: skipping empty object array field=%s", self->tx_job.id, field->name);
        }
        return result;
    } else {
        return serializer_write(self, field->name, field->type, field->pvalue, field->size, field->len);
    }
}

code_t serializer_write_fields(serializer_t *self, serialized_fields_t *fields) {
    code_t result = CODE_SUCCESS;
    for (int i = 0; i < fields->count; i++) {
        result = serializer_write_field(self, &fields->fields[i]);
        
        if (result != CODE_SUCCESS) {
            break;
        }
    }
    return result;
}

code_t serializer_write_obj(serializer_t *self, runtime_obj_t *runtime_obj) {
    return serializer_write_fields(self, runtime_obj->runtime->serializable.get_fields(runtime_obj->impl));
}

code_t serializer_end_write(serializer_t *self) {
    self->state = SERIALIZER_STATE_IDLE;

    if (self->post_process_jobs) {
        // TODO: runtime->on_serialized() ?
    }
    
    debug("serializer[%i].end_write: pos=%i, size=%i", self->tx_job.id, self->tx_job.pos, self->tx_job.size);

    if (self->auto_reset_jobs) {
        serializer_reset_job(self, &self->tx_job);
    }

    return CODE_SUCCESS;
}



//======== READ ==================================================
//================================================================
static code_t __serializer_read_available(serializer_t *self) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].read_available: invalid state=%i", self->rx_job.id, self->state);
    } else if (self->rx_job.job_fields->fields == NULL || self->rx_job.job_fields->count < 1) {
        return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: fields is NULL", self->rx_job.id);
    } else if (self->rx_job.job_fields->cur_field_index < 0) {
        self->rx_job.job_fields->cur_field_index = 0;
        self->rx_job.job_fields->cur_field_pos = 0;
    } else if (self->rx_job.job_fields->cur_field_index >= self->rx_job.job_fields->count) {
        return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: job_field_index=%i >= job_fields_count=%i", 
            self->rx_job.id, self->rx_job.job_fields->cur_field_index, self->rx_job.job_fields->count);
    } else if (self->rx_job.pos >= self->data->size) {
        error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: pos=%i >= data_size=%i, forced to expand data buffer", self->rx_job.id, self->rx_job.pos, self->data->size);
        if (!try(bytes_grow(self->data, SERIALIZER_DEF_BUF_SIZE))) {
            return error(CODE_ALLOC_FAIL, "serializer[%i].read_available: ERROR: failed to expand data buffer", self->rx_job.id);
        }
    }

    code_t result = CODE_SUCCESS;

    if (self->rx_job.size > 0 && self->rx_job.pos >= self->rx_job.size) {
        warn("serializer[%i].read_available: already at end of data, pos=%i, size=%i", self->rx_job.id, self->rx_job.pos, self->rx_job.size);
        goto finish;
    }

    serialized_field_t *cur_field = NULL;
    self->state = SERIALIZER_STATE_READ;

    do {
        if (self->rx_job.pos >= sizeof(self->rx_job.size)) {
            // we've already read the overall rx_job size, now we're reading the data
            if (cur_field == NULL) {
// begin_field:
                cur_field = self->rx_job.job_fields->fields[self->rx_job.job_fields->cur_field_index];
                if (cur_field == NULL) {
                    return error(CODE_NULL_REF, "serializer[%i].read_available: ERROR: cur_field is NULL", self->rx_job.id);
                }

                // check if we are continuing a field or starting a new one
                if (self->rx_job.job_fields->cur_field_pos == 0) {
                    self->rx_job.job_fields->cur_field_size = cur_field->size;

                    if (self->rx_job.job_fields->next_len.len_type != DATATYPE_NULL) {
                        // read the length of the following data
                        len_t dt_len = datatype_get_len(self->rx_job.job_fields->next_len.len_type, self->rx_job.job_fields->next_len.len_data);

                        if (cur_field->size * dt_len > MAX_JOB_SIZE_BYTES) {
                            return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: field %s size=%i * len=%i > MAX_JOB_SIZE_BYTES=%i", 
                                self->rx_job.id, cur_field->size, dt_len, MAX_JOB_SIZE_BYTES);
                        }

                        self->rx_job.job_fields->cur_field_size = cur_field->size;
                        // len_t member_size = cur_field->size;
                        // self->rx_job.job_fields->cur_field_size = datatype_calc_size(self->rx_job.job_fields->next_len.len_type, self->rx_job.job_fields->next_len.len_data, member_size);
                        self->rx_job.job_fields->cur_array_remain = dt_len;
                        __reset_next_len(self, &self->rx_job);
                        self->rx_job.job_fields->cur_field_is_array = true;
                        // debug("calculated size %i for field %s based on len=%i, member_size=%i", self->rx_job.cur_field_size, cur_field->name, dt_len, member_size);
                    } else {
                        self->rx_job.job_fields->cur_array_remain = 1;
                        self->rx_job.job_fields->cur_field_is_array = false;
                    }

                    if (self->rx_job.job_fields->cur_array_remain == 0) {
                        // skip any empty fields
                        goto next_field;
                    }

                    if (cur_field->type == DATATYPE_STRING) {
// begin_string:
                        // read the length of the string
                        byte_t len;
                        result = self->reader->read_byte(self->reader, &len);
                        if (result != CODE_SUCCESS) {
                            return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->rx_job.id);
                        }
                        cur_field->len = len;
                        self->rx_job.job_fields->cur_field_size = len; // will be null terminated by using alloc0
                        // self->rx_job.job_fields->cur_field_size = len + 1; // +1 for size byte or null terminator
                        // self->rx_job.job_fields->cur_array_remain = len;
                        self->rx_job.pos++;
                        debug("  << byte %i/%i, strlen=%i", self->rx_job.pos, self->rx_job.size, len);

                        if (len < 1) {
                            // skip any empty strings
                            debug("skipping empty string field %s", cur_field->name);
                            goto next_field;
                        } else {
                            // self->rx_job.job_fields->cur_field_pos++;
                            debug("serializer[%i].begin_field: %s", self->rx_job.id, cur_field->name);
                            // allocate memory for the string
                            if (len == 0xff) {
                                warn("received max string length 0xff, truncating to 0xfe");
                                len = 0xfe;
                            }
                            // zero-out field and add null terminator
                            // *(char**)cur_field->pvalue = mem->alloc0(len + 1);
                            // char *str = mem->alloc0(len + 1);
                            // pvalue is a char** so we need to dereference it to get the char*
                            cur_field->pvalue = mem->alloc0(len + 1);
                            // *((char**)cur_field->pvalue) = mem->alloc0(len + 1);
                            // cur_field->pvalue = *((char**)cur_field->pvalue);
                            // cur_field->pvalue = *(char**)cur_field->pvalue;
                            
                            // go to end of loop to ensure we check for available data before reading again
                            goto end_loop;
                        }
                    } else if (cur_field->type == DATATYPE_OBJECT) {
begin_obj:
                        debug("begin reading object field %s", cur_field->name);
                        // determine if we're at the beginning of an object or an array of objects
                        if (self->rx_job.job_fields->cur_obj == NULL) {
                            // set the current object pointer to the beginning of the object (first field)
                            if (self->rx_job.job_fields->cur_field_is_array) {
                                void *allocd = mem->alloc(cur_field->size * self->rx_job.job_fields->cur_array_remain);
                                *(ptr_t*)cur_field->pvalue = allocd;
                                self->rx_job.job_fields->cur_obj = *(ptr_t*)cur_field->pvalue;
                                // self->rx_job.job_fields->cur_obj = cur_field->pvalue;// *(ptr_t*)cur_field->pvalue;
                            } else {
                                self->rx_job.job_fields->cur_obj = cur_field->pvalue;
                            }
                        } else {
                            // else we're in an array of objects, move the pointer forward  
                            self->rx_job.job_fields->cur_obj += self->rx_job.job_fields->cur_field_size;
                        } 

                        // create new job_fields level for the object
                        serializer_job_fields_t *job_fields = __new_job_fields(self);
                        job_fields->parent = self->rx_job.job_fields;
                        job_fields->cur_obj = self->rx_job.job_fields->cur_obj;
                        self->rx_job.job_fields = job_fields;
                        
                        if (cur_field->runtime_obj->runtime->reset != NULL) {
                            cur_field->runtime_obj->runtime->reset(self->rx_job.job_fields->cur_obj);
                        }
                        serialized_fields_t *obj_fields = cur_field->runtime_obj->runtime->serializable
                            .get_fields(self->rx_job.job_fields->cur_obj);
                        __add_job_fields(self, &self->rx_job, obj_fields);

                        self->rx_job.job_fields->cur_field_index = 0;
                        self->rx_job.job_fields->cur_field_pos = 0;
                        self->rx_job.job_fields->cur_field_size = 0;
                        cur_field = NULL;

                        goto end_loop;
                    } else {
                        debug("serializer[%i].begin_field: %s", self->rx_job.id, cur_field->name);
                    }
                }
            }

            result = self->reader->read_byte(self->reader, cur_field->pvalue + self->rx_job.job_fields->cur_field_pos);
            if (result != CODE_SUCCESS) {
                return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->rx_job.id);
            }

            debug("  << byte %i/%i, value=0x%x", self->rx_job.pos + 1, self->rx_job.size, *(byte_t*)(cur_field->pvalue + self->rx_job.job_fields->cur_field_pos));
            self->rx_job.pos++;
            self->rx_job.job_fields->cur_field_pos++;

            if (self->rx_job.job_fields->cur_field_pos >= self->rx_job.job_fields->cur_field_size) {
                // debug("serializer[%i].end_field: %s=%s, bytes %i-%i", self->rx_job.id, cur_field->name, 
                //     datatype_to_string(cur_field->type, cur_field->pvalue, cur_field->size),
                //     self->rx_job.pos - self->rx_job.cur_field_size, (self->rx_job.pos - self->rx_job.cur_field_size) + (self->rx_job.cur_field_size - 1));

                if (datatype_is_len(cur_field->type)) {
                    // write the length of the following data
                    __capture_next_len(self, &self->rx_job, cur_field->type, cur_field->pvalue, cur_field->name, "read");
                } else if (cur_field->type == DATATYPE_STRING) {
                    debug("  << finished str field(%s): '%s'", cur_field->name, cur_field->pvalue);
                }

#if OS_CAPS(CORE_EVENTS)
                event_emit(&self->on_async_read_field, self, cur_field);
#endif

                if (self->state == SERIALIZER_STATE_CANCELED) {
                    // rx_job was canceled, bail
                    warn("rx_job canceled, bailing...");
                    return CODE_ERROR;
                }

next_field:
                if (self->rx_job.job_fields->cur_array_remain > 0) {
                    self->rx_job.job_fields->cur_array_remain--;
                }

                if (self->rx_job.job_fields->cur_array_remain == 0) {
                    // finished reading field/array
                    self->rx_job.job_fields->cur_field_index++;
                }

                if (self->rx_job.job_fields->cur_obj != NULL 
                    && self->rx_job.job_fields->cur_field_index >= self->rx_job.job_fields->count 
                    && self->rx_job.job_fields->cur_array_remain == 0) {
                    // finished reading object
                    if (self->rx_job.job_fields->parent == NULL) {
                        return error(CODE_INVALID_STATE, "serializer[%i].read_available: ERROR: finished obj but job_fields->parent is NULL", self->rx_job.id);
                    } else {
                        // move back up to parent object and continue where we left off
                        self->rx_job.job_fields = __dispose_job_fields(self->rx_job.job_fields);

                        if (self->rx_job.job_fields->cur_array_remain > 0) {
                            self->rx_job.job_fields->cur_array_remain--;
                            if (self->rx_job.job_fields->cur_array_remain > 0) {
                                // we're iterating over an array of objects, move the pointer forward
                                cur_field = self->rx_job.job_fields->fields[self->rx_job.job_fields->cur_field_index];
                                if (cur_field->runtime_obj->runtime->serializable.on_deserialized != NULL) {
                                    cur_field->runtime_obj->runtime->serializable.on_deserialized(self->rx_job.job_fields->cur_obj);
                                }
                                goto begin_obj;
                            } else {
                                self->rx_job.job_fields->cur_obj = NULL;
                                debug("finished reading object field %s", cur_field->name);
                                self->rx_job.job_fields->cur_field_index++;
                            }
                        }
                    }
                }

                if (self->rx_job.job_fields->cur_array_remain == 0) {
                    // finished reading field/array
                    self->rx_job.job_fields->cur_field_pos = 0;
                    self->rx_job.job_fields->cur_field_size = 0;
                    cur_field = NULL;
                }
            }
        } else {
            // still reading initial size data
            if (self->rx_job.pos == 0) {
                // debug("serializer[%i].begin_field: __size__", self->rx_job.id);
            }
            
            result = self->reader->read_byte(self->reader, ((byte_t*)&self->rx_job.size + self->rx_job.pos));
            if (result != CODE_SUCCESS) {
                return error(result, "serializer[%i].read_available: ERROR: read_byte failed", self->rx_job.id);
            }

            debug("  << byte %i/?, value=0x%x", self->rx_job.pos + 1, *((byte_t*)&self->rx_job.size + self->rx_job.pos));
            self->rx_job.pos++;

            if (self->rx_job.pos == sizeof(self->rx_job.size)) {
                // read the size of the data
                // size is being sent with the sizeof(size) already included in it
                debug("serializer[%i].end_field: __size__=%i(+%i)", self->rx_job.id, self->rx_job.size - sizeof(self->rx_job.size), sizeof(self->rx_job.size));

                if (self->rx_job.size == 0) {
                    serializer_cancel_job(self, &self->rx_job);
                    return error(CODE_INVALID_DATA, "serializer[%i].read_available: ERROR: received data size is 0", self->rx_job.id);
                } else if (self->rx_job.size > self->data->size) {
                    if (self->rx_job.size > MAX_JOB_SIZE_BYTES) {
                        serializer_cancel_job(self, &self->tx_job);
                        return error(CODE_OVERFLOW, "serializer[%i].read_available: ERROR: receieved data too large, size=%i", self->rx_job.id, self->rx_job.size);
                    } else {
                        warn("serializer[%i].read_available: WARNING: data buffer too small, resizing to %i", self->rx_job.id, self->rx_job.size);
                        bytes_grow(self->data, self->rx_job.size - self->data->size);
                    }
                }
            }
        }
end_loop:
    } while (self->rx_job.pos < self->rx_job.size &&
        self->rx_job.job_fields->cur_field_index < self->rx_job.job_fields->count &&
        self->reader->can_read(self->reader));

    if (self->rx_job.is_finished || self->rx_job.pos >= (self->rx_job.size - 1)) {
finish:
        if ((self->rx_job.pos + 1) < self->rx_job.size) {
            warn("serializer[%i].read_available: WARNING: job finished before reaching end of data, pos=%i, size=%i", self->rx_job.id, self->rx_job.pos, self->rx_job.size);
        } else {
            debug("serializer[%i].read_available: job finished successfully at end of data, pos=%i, size=%i", self->rx_job.id, self->rx_job.pos, self->rx_job.size);
        }

        self->rx_job.is_finished = true;
        result = serializer_end_read(self);
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_job_finished, self, self->data->buf);
#endif
    }

#if OS_CAPS(CORE_TIME)
    self->rx_job.updated_ticks = hal_get_ticks();
#endif
    
    return result;
}

// static void __serializer_rx_irq_handler(void *sender, void *arg) {
//     serializer_t *self = (serializer_t*)arg;
//     __serializer_read_available(self);
// }

static code_t __serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->rx_job.id, self->state);
    }

    if (size > 0) {
        self->state = SERIALIZER_STATE_READ;
        byte_t value[size];
        memcpy(value, pvalue, size);

        debug("serializer[%i].read (%ibytes): pos=%i, field=%s, value=0x%x", self->rx_job.id, size, self->rx_job.pos, field_name, value);
        code_t result = __validate_code(self, self->reader->read(self->reader, pvalue, size));
        if (result == CODE_SUCCESS) {
            self->rx_job.pos += size;
        }

        return result;
    } else {
        info("serializer[%i].read: skipping empty field=%s", self->rx_job.id, field_name);
        return CODE_SUCCESS;
    }
}

code_t serializer_begin_read_obj(serializer_t *self, runtime_obj_t *runtime_obj) {
    serialized_fields_t *fields = runtime_obj->runtime->serializable.get_fields(runtime_obj->impl);
    if (fields == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_read_obj: ERROR: fields is NULL", self->tx_job.id);
    } else if (fields->count < 1) {
        return error(CODE_INVALID_DATA, "serializer[%i].begin_read_obj: ERROR: fields count=%i < 1", self->tx_job.id, fields->count);
    } else if (serializer_begin_read(self) != CODE_SUCCESS) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_read_obj: ERROR: failed to begin read", self->tx_job.id);
    }

    self->rx_job.runtime_obj = runtime_obj;
    return serializer_read_fields(self, fields);
}

code_t serializer_begin_read(serializer_t *self) {
    if (self->reader == NULL) {
        return error(CODE_NULL_REF, "serializer[%i].begin_read: ERROR: reader is NULL", self->rx_job.id);
    } else if (!has_flags(self->reader->cfg.caps, STREAM_CAPS_READ)) {
    // } else if (self->reader->cfg.caps & STREAM_CAPS_READ == 0) {
        return error(CODE_INVALID_ACTION, "serializer[%i].begin_read: ERROR: read operations not supported", self->rx_job.id);
    } else if (!__can_begin_operation(self)) {
        return error(CODE_INVALID_STATE, "serializer[%i].begin_read: invalid state=%i", self->rx_job.id, self->state);
    }

    self->state = SERIALIZER_STATE_BEGIN_READ;

    __new_job(self, &self->rx_job);

        // debug("serializer[%i].begin_read: configuring as irq_async...", self->rx_job.id);
#if OS_CAPS(CORE_EVENTS)
    if (self->is_async) {
        // debug("serializer[%i].begin_read: configuring as manual_async...", self->rx_job.id);
    } else {
#endif
        // self->rx_job.id++;
        debug("serializer[%i].begin_read: reading size...", self->rx_job.id);
        __serializer_read(self, "__size__", __SERIALIZER_SIZE_DATATYPE, &self->rx_job.size, sizeof(self->rx_job.size));
        debug("serializer[%i].begin_read: size=%i", self->rx_job.id, self->rx_job.size);
#if OS_CAPS(CORE_EVENTS)
    }
#endif
    return CODE_SUCCESS;
}

bool serializer_is_reading(serializer_t *self) {
    return self->state == SERIALIZER_STATE_READ || self->state == SERIALIZER_STATE_BEGIN_READ;
}

code_t serializer_continue_read(serializer_t *self) {
#if OS_CAPS(CORE_EVENTS)
    if (self->is_async) {
        return __serializer_read_available(self);
    } else {
#endif
        return error(CODE_INVALID_ACTION, "serializer[%i].continue_read: ERROR: not async", self->rx_job.id);
#if OS_CAPS(CORE_EVENTS)
    }
#endif
}

code_t serializer_read(serializer_t *self, const char *field_name, datatype_t datatype, void *pvalue, len_t size) {
    code_t result = CODE_SUCCESS;

#if OS_CAPS(CORE_EVENTS)
    if (self->is_async) {
        warn("serializer[%i].read: WARNING: serializer_read async mode not supported, will result in memory leak", self->rx_job.id);
        serialized_field_t *field = mem->alloc(sizeof(serialized_field_t));
        *field = (serialized_field_t){
            .name = field_name,
            .type = datatype,
            .size = size,
            .len = 0,
            .pvalue = pvalue
        };
        return __add_job_field(self, &self->rx_job, field);
    }
#endif

    self->state = SERIALIZER_STATE_READ;
    len_t dt_size = datatype_get_size(datatype, 0, pvalue);

    if (size > 0) {
        if (dt_size != size) {
            return error(CODE_ERROR, "serializer[%i].read: ERROR: datatype size mismatch: %i != %i, field=%s, pvalue=0x%x", self->rx_job.id, dt_size, size, field_name, pvalue);
        }

        if (self->rx_job.job_fields->next_len.len_type != DATATYPE_NULL) {
            // read the length of the following data
            len_t dt_len = datatype_get_len(self->rx_job.job_fields->next_len.len_type, self->rx_job.job_fields->next_len.len_data);
            len_t member_size = size;
            size = datatype_calc_size(self->rx_job.job_fields->next_len.len_type, self->rx_job.job_fields->next_len.len_data, size);
            __reset_next_len(self, &self->rx_job);
            debug("calculated size %i for field %s based on len=%i, member_size=%i", size, field_name, dt_len, member_size);
        }
        
        result = __serializer_read(self, field_name, datatype, pvalue, size);

        if (datatype_is_len(datatype)) {
            // write the length of the following data
            __capture_next_len(self, &self->rx_job, datatype, pvalue, field_name, "read");
        }
    } else {
        // TODO: non-primitive types
        return CODE_UNIMPLEMENTED;
    }
    return result;
}

code_t serializer_read_field(serializer_t *self, serialized_field_t *field) {
#if OS_CAPS(CORE_EVENTS)
    if (self->is_async) {
        return __add_job_field(self, &self->rx_job, field);
    } else {
#endif
        // TODO: verify this object logic is correct in non-async mode...
        if (field->type == DATATYPE_OBJECT) {
            len_t len = 1;
            if (self->rx_job.job_fields->next_len.len_type != DATATYPE_NULL) {
                // if it is an array of objects, ensure it is non-zero
                len = datatype_get_len(self->rx_job.job_fields->next_len.len_type, self->rx_job.job_fields->next_len.len_data);
                __reset_next_len(self, &self->rx_job);
            }

            if (len > 0 && (ptr_t)field->pvalue != NULL) {
                if (field->runtime_obj != NULL) {
                    serialized_fields_t *fields = field->runtime_obj->runtime->serializable.get_fields(field->runtime_obj->impl);
                    if (fields != NULL) {
                        debug("begin reading object field %s", field->name);
                        code_t result = 0;

                        result = serializer_read_fields(self, fields);

                        if (result != CODE_SUCCESS) {
                            return error(result, "serializer[%i].read_field: ERROR: failed to read object field %s", self->rx_job.id, field->name);
                        }

                        return result;
                    } else {
                        return error(CODE_NULL_REF, "serializer[%i].read_field: ERROR: field %s is OBJECT type but fields is NULL", self->rx_job.id, field->name);
                    }
                } else {
                    return error(CODE_NULL_REF, "serializer[%i].read_field: ERROR: field %s is OBJECT type but serializable is NULL", self->rx_job.id, field->name);
                }
            } else {
                info("serializer[%i].read_field: skipping NULL object field=%s", self->rx_job.id, field->name);
            }
        } else {
            return serializer_read(self, field->name, field->type, field->pvalue, field->size);
        }
#if OS_CAPS(CORE_EVENTS)
    }
#endif
    return CODE_SUCCESS;
}

code_t serializer_read_fields(serializer_t *self, serialized_fields_t *fields) {
    code_t result = CODE_SUCCESS;
    len_t start = self->rx_job.job_fields->count;
    
#if OS_CAPS(CORE_EVENTS)
    if (self->is_async) {
        result = __add_job_fields(self, &self->rx_job, fields);
    } else {
#endif
        for (int i = 0; i < fields->count; i++) {
            result = serializer_read_field(self, &fields->fields[i]);

            if (result != CODE_SUCCESS) {
                break;
            }
        }
#if OS_CAPS(CORE_EVENTS)
    }
#endif

    if (result < CODE_SUCCESS) {
        return error(result, "serializer[%i].read_fields: ERROR: failed to read fields", self->rx_job.id);
    }

    for (int i = 0; i < fields->count; i++) {
        if (self->rx_job.job_fields->fields[i + start] != &fields->fields[i]) {
            return error(CODE_INVALID_DATA, "serializer[%i].read_fields: ERROR: field[%i] %s does not match expected field", self->rx_job.id, i, fields->fields[i].name);
        }
    }
    
    return result;
}

code_t serializer_read_obj(serializer_t *self, runtime_obj_t *runtime_obj) {
    return serializer_read_fields(self, runtime_obj->runtime->serializable.get_fields(runtime_obj->impl));
}

code_t serializer_end_read(serializer_t *self) {
    if (self->state != SERIALIZER_STATE_READ && self->state != SERIALIZER_STATE_BEGIN_READ) {
        return error(CODE_INVALID_STATE, "serializer[%i].error: invalid state=%i", self->rx_job.id, self->state);
    }

    self->state = SERIALIZER_STATE_IDLE;

    if (self->post_process_jobs) {
        if (self->rx_job.runtime_obj != NULL && self->rx_job.runtime_obj->runtime->serializable.on_deserialized != NULL) {
            self->rx_job.runtime_obj->runtime->serializable.on_deserialized(self->rx_job.runtime_obj->impl);
        }
    }

    debug("serializer[%i].end_read: pos=%i, size=%i", self->tx_job.id, self->tx_job.pos, self->tx_job.size);

    if (self->auto_reset_jobs) {
        __reset_job(self, &self->rx_job);
    }

    return CODE_SUCCESS;
}

void *serializer_get_obj(serializer_t *self, len_t start_offset) {
    return self->data->buf + start_offset;
}

void serializer_cancel_job(serializer_t *self, serializer_job_t *job) {
    warn("serializer[%i].cancel_job: rx_job cancelled", job->id);
    self->state = SERIALIZER_STATE_CANCELED;
#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_job_canceled, self, job);
#endif
    serializer_reset_job(self, job);
}

void serializer_reset_job(serializer_t *self, serializer_job_t *job) {
    __reset_job(self, job);
    self->state = SERIALIZER_STATE_IDLE;
}

void serializer_finish_job(serializer_t *self, serializer_job_t *job) {
    job->is_finished = true;
}

#endif