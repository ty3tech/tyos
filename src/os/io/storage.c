#include "t3/io/storage.h"



#if OS_CAPS(IO_STORAGE)

#define __VALIDATE_STORAGE_DEVICE(_dev, _op, _action) \
if (self->device == NULL) { \
    error(CODE_NULL_REF, "storage_partition_"#_op": device is NULL");\
    return 0;\
}\
if (self->start_addr) {\
    error(CODE_NULL_REF, "storage_partition_"#_op": start_Addr is NULL");\
    return 0;\
}\
if (self->size == 0) {\
    error(CODE_INVALID_STATE, "storage_partition_"#_op": size is 0");\
    return 0;\
}\
if (self->device->interface._op == NULL) {\
    error(CODE_NULL_REF, "storage_partition_"#_op": interface->"#_op" is NULL");\
    return 0;\
}\
if (!has_flags(self->device->available_actions, STORAGE_ACTION_##_action)) {\
    error(CODE_ACCESS_DENIED, "storage_partition_"#_op": device does not have "#_op" permission");\
    return 0;\
}

code_t storage_partition_init(storage_partition_t *self, const char *name, ptr_t block_start, size_t block_size, storage_device_t *device) {
    validate(self != NULL);
    validate(block_start != NULL);
    validate(block_size > 0);
    validate(device != NULL);

    self->name = name ? name : "NON";
    self->start_addr = block_start;
    self->size = block_size;
    self->device = device;

    return CODE_SUCCESS;
}

void *storage_device_get_start_addr(storage_device_t *self) {
    if_not_validate_seq(
        self != NULL,
        self->partitions != NULL,
        self->block_count > 0,
        self->partitions[0].start_addr != NULL) {
        error(CODE_UNINITIALIZED, "storage_device_get_start_addr: device is not initialized");
        return NULL;
    }

    return self->partitions[0].start_addr;
}

len_t storage_partition_read_from(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t read_len) {
    __VALIDATE_STORAGE_DEVICE(self, read, READ)
    return self->device->interface.write(&self->device->interface, dst_addr, src_addr, read_len);
}

len_t storage_partition_read(storage_partition_t *self, ptr_t dst_addr, len_t block_offset, len_t read_len) {
    return storage_partition_read_from(self, dst_addr, self->start_addr + block_offset, read_len);
}

len_t storage_partition_write_at(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len) {
    __VALIDATE_STORAGE_DEVICE(self, write, WRITE)
    return self->device->interface.write(&self->device->interface, dst_addr, src_addr, write_len);
}

len_t storage_partition_write(storage_partition_t *self, len_t block_offset, ptr_t src_addr, len_t write_len) {
    return storage_partition_write_at(self, self->start_addr + block_offset, src_addr, write_len);
}

len_t storage_partition_write_pattern_at(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len, len_t pattern_len) {
    __VALIDATE_STORAGE_DEVICE(self, write, WRITE)
    divmodu32_result_t divmod = divmodu32(write_len, pattern_len);
    len_t written = 0;

    for (len_t i = 0; i < divmod.quotient; i++) {
        written += storage_partition_write_at(self, dst_addr + written, src_addr, pattern_len);
    }

    if (divmod.remainder > 0) {
        written += storage_partition_write_at(self, dst_addr + written, src_addr, divmod.remainder);
    }
    return written;
}

len_t storage_partition_write_pattern(storage_partition_t *self, len_t block_offset, ptr_t src_addr, len_t write_len, len_t pattern_len) {
    return storage_partition_write_pattern_at(self, self->start_addr + block_offset, src_addr, write_len, pattern_len);
}

len_t storage_partition_set(storage_partition_t *self, ptr_t dst_addr, len_t write_len, char c) {
    __VALIDATE_STORAGE_DEVICE(self, write, WRITE)
    return storage_partition_write_pattern_at(self, dst_addr, &c, write_len, 1);
}

len_t storage_partition_erase(storage_partition_t *self) {
    return self->device->interface.erase(&self->device->interface, self->start_addr, self->size);
}

code_t storage_device_init(storage_device_t *self, storage_device_type_t device_type, storage_partition_t *partitions, slen_t partition_count,
    mlen_t block_count, len_t block_size, mlen_t sector_size, mlen_t page_size, slen_t word_size, storage_action_t available_actions) {
    validate(self != NULL);

    self->impl = NULL;
    self->partition_count = partition_count;
    self->device_type = device_type;
    self->partitions = partitions;
    self->block_count = block_count;
    self->block_size = block_size;
    self->sector_size = sector_size;
    self->page_size = page_size;
    self->word_size = word_size;
    self->available_actions = available_actions;

    for (mlen_t i = 0; i < self->partition_count; i++) {
        self->partitions[i].device = self;
    }
    
    return CODE_SUCCESS;
}

len_t storage_device_get_size(storage_device_t *self) {
    len_t size1 = 0;
    for (int i = 0; i < self->block_count; i++) {
        size1 += self->partitions[i].size;
    }
    len_t size2 = self->block_count * self->block_size;
    if (size1 != size2) {
        error(CODE_INVALID_STATE, "storage_device_get_size: calculated size %i does not match expected size %i", size1, size2);
    }
    return size1;
}

code_t storage_device_get_block(storage_device_t *self, ptr_t block_addr, len_t block_offset, storage_partition_t **out_block) {
    for (int i = 0; i < self->block_count; i++) {
        if (block_addr == self->partitions[i].start_addr) {
            if (self->partitions[i].size < block_offset) {
                if (out_block != NULL) {
                    *out_block = &self->partitions[i];
                    return CODE_SUCCESS;
                }
            } else {
                return error(CODE_OUT_OF_BOUNDS, "storage_device_get_block: block offset %i is out of bounds for block %i starting at addr %p", block_offset, i, block_addr);
            }
        }
    }
}

code_t storage_device_get_block_at(storage_device_t *self, ptr_t addr, storage_partition_t **out_block) {
    for (int i = 0; i < self->block_count; i++) {
        if (addr >= self->partitions[i].start_addr && addr <= (self->partitions[i].start_addr + self->partitions[i].size)) {
            if (out_block != NULL) {
                *out_block = &self->partitions[i];
                return CODE_SUCCESS;
            }
        }
    }
    return CODE_OUT_OF_BOUNDS;
}

code_t storage_device_get_block_from(storage_device_t *self, len_t offset, storage_partition_t **out_block, ptr_t *out_block_addr) {
    for (int i = 0; i < self->block_count; i++) {
        storage_partition_t *block = &self->partitions[i];
        if (block->size >= offset) {
            if (out_block != NULL) {
                *out_block = block;
            }
            if (out_block_addr != NULL) {
                *out_block_addr = block->start_addr + offset;
            }
            return CODE_SUCCESS;
        } else {
            offset -= block->size;
        }
    }
    return CODE_OUT_OF_BOUNDS;
}





/********* STORAGE_STREAM *********/
static bool __storage_stream_can_read(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_READ);
}

static bool __storage_stream_can_write(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_WRITE);
}

static bool __storage_stream_can_seek(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_SEEK);
}

static bool __storage_stream_can_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_FLUSH);
}

static code_t __storage_stream_dispose(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    stream->impl = NULL;
    stream->can_read = NULL;
    stream->can_write = NULL;
    stream->can_seek = NULL;
    stream->can_flush = NULL;
    stream->dispose = NULL;

    return CODE_SUCCESS;
}

static code_t __storage_stream_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    if (!stream->can_flush(stream)) {
        return CODE_ACCESS_DENIED;
    }

    return CODE_UNIMPLEMENTED;
}

static len_t __storage_stream_get_len(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;

    if (ch == STREAM_CHANNEL_NONE) {
        error(CODE_INVALID_ARGS, "__storage_stream_get_len: invalid channel %i", ch);
        return 0;
    }
    return storage_device_get_size(storage);
}

static index_t __storage_stream_get_pos(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    storage_partition_t *block;
    ptr_t block_addr = NULL;

    if (ch == STREAM_CHANNEL_WRITE) {
        block_addr = stream->input;
    } else if (ch == STREAM_CHANNEL_READ) {
        block_addr = stream->output;
    } else if (ch == STREAM_CHANNEL_ALL) {
        if (stream->input == stream->output) {
            block_addr = stream->input;
        } else {
            error(CODE_INVALID_STATE, "__storage_stream_get_pos: request for STREAM_CHANNEL_ALL but input and output are not the same");
            return -1;
        }
    } else if (ch == STREAM_CHANNEL_ANY) {
        if (stream->input != NULL) {
            block_addr = stream->input;
        } else if (stream->output != NULL) {
            block_addr = stream->output;
        }
    } else {
        error(CODE_INVALID_ARGS, "__storage_stream_get_pos: invalid channel %i", ch);
        return -1;
    }

    if (block_addr == NULL) {
        // TODO: should this be an error, or a valid state?
        warn("__storage_stream_read: request for stream_channel %i but block_addr is NULL", ch);
        // return 0;
        return -1;
    }
    code_t result = storage_device_get_block_at(storage, block_addr, &block);
    if (result < CODE_SUCCESS) {
        error(result, "__storage_stream_read: failed to find block at addr: %x", block_addr);
        return -1;
    }
    return block_addr - block->start_addr;
}

static len_t __storage_stream_get_size(stream_t *stream, stream_channel_t ch) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return storage->block_size * storage->block_count;
}

static len_t __storage_stream_read(stream_t *stream, ptr_t dst_addr, len_t read_len) {
    if (stream->output == NULL) {
        error(CODE_NULL_REF, "__storage_stream_read: stream->output is NULL");
        return 0;
    }
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    storage_partition_t *block;
    code_t result = storage_device_get_block_at(storage, stream->output, &block);
    if (result < CODE_SUCCESS) {
        error(result, "__storage_stream_read: failed to find block at addr: %x", stream->output);
        return 0;
    }

    return storage_partition_read_from(block, dst_addr, stream->output, read_len);
}

static code_t __storage_stream_write(stream_t *stream, ptr_t src_addr, len_t write_len) {
    if (stream->input == NULL) {
        error(CODE_NULL_REF, "__storage_stream_read: stream->input is NULL");
        return 0;
    }
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    storage_partition_t *block;
    code_t result = storage_device_get_block_at(storage, stream->input, &block);
    if (result < CODE_SUCCESS) {
        error(result, "__storage_stream_read: failed to find block at addr: %x", stream->input);
        return 0;
    }

    len_t written = storage_partition_write_at(block, stream->input, src_addr, write_len);
    if (written == write_len) {
        stream->input += written;
        return CODE_SUCCESS;
    } else {
        error(CODE_IO_ERROR, "__storage_stream_write: requested write_len %i, got result %i", write_len, written);
        return written;
    }
}

static code_t __storage_stream_write_byte(stream_t *stream, ptr_t src_addr) {
    return __storage_stream_write(stream, src_addr, 1);
}

static code_t __storage_stream_seek(stream_t *stream, stream_channel_t ch, len_t pos, void **out_ptr) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    if (!stream->can_seek(stream, ch)) {
        return CODE_ACCESS_DENIED;
    }

    storage_partition_t *block;
    ptr_t block_addr;
    try_fail(storage_device_get_block_from(storage, pos, &block, &block_addr));

    if (ch == STREAM_CHANNEL_WRITE) {
        stream->input = block_addr;
    } else if (ch == STREAM_CHANNEL_READ) {
        stream->output = block_addr;
    } else if (ch == STREAM_CHANNEL_ALL) {
        stream->input = block_addr;
        stream->output = block_addr;
    } else if (ch == STREAM_CHANNEL_ANY) {
        if (stream->input == NULL) {
            stream->input = block_addr;
        } else if (stream->output == NULL) {
            stream->output = block_addr;
        } else {
            return CODE_INVALID_STATE;
        }
    } else {
        return CODE_INVALID_ARGS;
    }

    if (out_ptr != NULL) {
        *out_ptr = block_addr;
    }
    
    return CODE_SUCCESS;
}

code_t storage_device_stream_init(storage_device_t *storage, storage_stream_t *store_stream, ptr_t start_addr, len_t stream_len) {
    store_stream->device = storage;
    store_stream->current_addr = start_addr;
    store_stream->stream_len = stream_len;
    
    stream_t *stream = &store_stream->base;
    stream_init(stream, NULL);
    stream->impl = storage;
    stream->can_read = __storage_stream_can_read;
    stream->can_write = __storage_stream_can_write;
    stream->can_seek = __storage_stream_can_seek;
    stream->can_flush = __storage_stream_can_flush;
    stream->dispose = __storage_stream_dispose;
    stream->flush = __storage_stream_flush;
    stream->get_len = __storage_stream_get_len;
    stream->get_pos = __storage_stream_get_pos;
    stream->get_size = __storage_stream_get_size;
    // input will be the WRITE address (input TO the storage device)
    stream->input = start_addr;
    // output will be the READ address (output FROM the storage device)
    stream->output = start_addr;
    stream->read = __storage_stream_read;
    stream->write = __storage_stream_write;
    stream->write_byte = __storage_stream_write_byte;
    stream->seek = __storage_stream_seek;
    // use default stream behavior for the rest
    stream->read_to_end = NULL;
    stream->set_pos = NULL;
    
    
    stream->state = STREAM_STATE_INITIALIZED;
}

#endif