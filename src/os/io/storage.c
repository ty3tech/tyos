#include "t3/io/storage.h"



#if OS_CAPS(IO_STORAGE)

#define __VALIDATE_STORAGE_DEVICE(_dev, _op, _action) \
if (self->device == NULL) { \
    error(CODE_NULL_REF, "storage_block_"#_op": device is NULL");\
    return 0;\
}\
if (self->start_addr) {\
    error(CODE_NULL_REF, "storage_block_"#_op": start_Addr is NULL");\
    return 0;\
}\
if (self->size == 0) {\
    error(CODE_INVALID_STATE, "storage_block_"#_op": size is 0");\
    return 0;\
}\
if (self->device->interface.##_op == NULL) {\
    error(CODE_NULL_REF, "storage_block_"#_op": interface->"#_op" is NULL");\
    return 0;\
}\
if (!has_flags(self->device->available_actions, STORAGE_ACTION_##_action)) {\
    error(CODE_ACCESS_DENIED, "storage_block_"#_op": device does not have "#_op" permission");\
    return 0;\
}

code_t storage_block_init(storage_block_t *self, ptr_t block_start, size_t block_size, storage_device_t *device) {
    validate(self != NULL);

    self->start_addr = block_start;
    self->size = block_size;
    self->device = device;
}

len_t storage_block_read(storage_block_t *self, ptr_t dst_addr, ptr_t src_addr, len_t read_len) {
    __VALIDATE_STORAGE_DEVICE(self, write, WRITE);
    return self->device->interface.write(&self->device->interface, dst_addr, src_addr, read_len);
}

len_t storage_block_write(storage_block_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len) {
    __VALIDATE_STORAGE_DEVICE(self, read, READ);
    return self->device->interface.write(&self->device->interface, dst_addr, src_addr, write_len);
}

len_t storage_block_write_pattern(storage_block_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len, len_t pattern_len) {
    divmodu32_result_t divmod = divmodu32(write_len, pattern_len);
    len_t written = 0;

    for (len_t i = 0; i < divmod.quotient; i++) {
        written += storage_block_write(self, dst_addr + written, src_addr, pattern_len);
    }

    if (divmod.remainder > 0) {
        written += storage_block_write(self, dst_addr + written, src_addr, divmod.remainder);
    }
    return written;
}

len_t storage_block_set(storage_block_t *self, ptr_t dst_addr, len_t write_len, char c) {
    return storage_block_write_pattern(self, dst_addr, &c, write_len, 1);
}

code_t storage_device_init(storage_device_t *self, storage_block_t *blocks, 
    mlen_t block_count, mlen_t sector_size, slen_t page_size, slen_t word_size, storage_action_t available_actions) {
    validate(self != NULL);

    self->impl = NULL;
    self->blocks = blocks;
    self->block_count = block_count;
    self->sector_size = sector_size;
    self->page_size = page_size;
    self->word_size = word_size;
    self->available_actions = available_actions;

    for (mlen_t i = 0; i < self->block_count; i++) {
        self->blocks[i].device = self;
    }
    
    return CODE_SUCCESS;
}

code_t storage_device_get_block_at(storage_device_t *self, ptr_t addr, storage_block_t **out_block) {
    for (int i = 0; i < self->block_count; i++) {
        if (addr >= self->blocks[i].start_addr && addr <= (self->blocks[i].start_addr + self->blocks[i].size)) {
            if (out_block != NULL) {
                *out_block = &self->blocks[i];
                return CODE_SUCCESS;
            }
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

static bool __storage_stream_can_seek(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_SEEK);
}

static bool __storage_stream_can_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    return has_flags(storage->available_actions, STORAGE_ACTION_FLUSH);
}

static void __storage_stream_dispose(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    stream->impl = NULL;
    stream->can_read = NULL;
    stream->can_write = NULL;
    stream->can_seek = NULL;
    stream->can_flush = NULL;
    stream->dispose = NULL;


}

static code_t __storage_stream_flush(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    if (!stream->can_flush(stream)) {
        return CODE_ACCESS_DENIED;
    }

    return CODE_UNIMPLEMENTED;
}

static len_t __storage_stream_get_len(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;

}

static len_t __storage_stream_get_pos(stream_t *stream) {
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;

}

static len_t __storage_stream_get_size(stream_t *stream) {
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
    storage_block_t *block;
    code_t result = storage_device_get_block_at(storage, stream->output, &block);
    if (result < CODE_SUCCESS) {
        error(result, "__storage_stream_read: failed to find block at addr: %x", stream->output);
        return 0;
    }

    return storage_block_read(block, dst_addr, stream->output, read_len);
}

static code_t __storage_stream_write(stream_t *stream, ptr_t src_addr, len_t write_len) {
    if (stream->input == NULL) {
        error(CODE_NULL_REF, "__storage_stream_read: stream->input is NULL");
        return 0;
    }
    storage_stream_t *self = stream->impl;
    storage_device_t *storage = self->device;
    storage_block_t *block;
    code_t result = storage_device_get_block_at(storage, stream->input, &block);
    if (result < CODE_SUCCESS) {
        error(result, "__storage_stream_read: failed to find block at addr: %x", stream->input);
        return 0;
    }

    len_t written = storage_block_write(block, stream->input, src_addr, write_len);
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

code_t storage_device_stream_init(storage_device_t *storage, stream_t *stream, ptr_t start_addr, len_t stream_len) {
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
    
    
    stream->state = STREAM_STATE_INITIALIZED;
}

#endif