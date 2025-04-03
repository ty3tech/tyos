#pragma once


#include "t3/core.h"
#include "t3/core/stream.h"
#include "t3/hal/storage.h"


#if OS_CAPS(IO_STORAGE)

typedef enum {
    STORAGE_FILE_TYPE_BINARY,
    STORAGE_FILE_TYPE_TEXT,
    STORAGE_FILE_TYPE_DIR,
    STORAGE_FILE_TYPE_LINK,
} storage_file_type_t;


typedef struct {
    storage_file_type_t file_type;
    char *file_name;
    storage_partition_t block;
} storage_file_t;

typedef struct {
    storage_file_t base;
    storage_file_t *children;
    len_t child_count;
} storage_dir_t;

typedef struct {
    stream_t base;
    storage_device_t *device;
    ptr_t current_addr;
    len_t stream_len;
} storage_stream_t;


code_t storage_partition_init(storage_partition_t *self, const char *name, ptr_t block_start, size_t block_size, storage_device_t *device);
len_t storage_partition_read(storage_partition_t *self, ptr_t dst_addr, len_t block_offset, len_t read_len);
len_t storage_partition_read_from(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t read_len);
len_t storage_partition_write(storage_partition_t *self, len_t block_offset, ptr_t src_addr, len_t write_len);
len_t storage_partition_write_at(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len);
len_t storage_partition_write_pattern(storage_partition_t *self, len_t block_offset, ptr_t src_addr, len_t write_len, len_t pattern_len);
len_t storage_partition_write_pattern_at(storage_partition_t *self, ptr_t dst_addr, ptr_t src_addr, len_t write_len, len_t pattern_len);
len_t storage_partition_set(storage_partition_t *self, ptr_t dst_addr, len_t write_len, char c);
len_t storage_partition_erase(storage_partition_t *self);

code_t storage_device_init(storage_device_t *self, storage_device_type_t device_type, storage_partition_t *partitions, slen_t partition_count,
    mlen_t block_count, len_t block_size, mlen_t sector_size, mlen_t page_size, slen_t word_size, storage_action_t available_actions);
void *storage_device_get_start_addr(storage_device_t *self);
len_t storage_device_get_size(storage_device_t *self);
code_t storage_device_get_block(storage_device_t *self, ptr_t block_addr, len_t block_offset, storage_partition_t **out_block);
code_t storage_device_get_block_at(storage_device_t *self, ptr_t addr, storage_partition_t **out_block);
code_t storage_device_get_block_from(storage_device_t *self, len_t offset, storage_partition_t **out_block, ptr_t *out_block_addr);

    
#endif