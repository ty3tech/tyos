#pragma once


#include "t3/core.h"
#include "t3/core/stream.h"
#include "t3/hal/storage.h"


#if OS_CAPS(IO_STORAGE)


#define STORAGE_DEVICE_NAME_MAX_LEN 16
// storage partition name is actually the same as device, but since it's full name
// includes the device prefix, we need to allocate enough space for both the device and partition names 
// plus a separator between them, e.g., "/".
#define STORAGE_PARTITION_NAME_MAX_LEN (STORAGE_DEVICE_NAME_MAX_LEN * 2 + 1)


typedef enum {
    STORAGE_FILE_TYPE_BINARY,
    STORAGE_FILE_TYPE_TEXT,
    STORAGE_FILE_TYPE_DIR,
    STORAGE_FILE_TYPE_LINK,
} storage_file_type_t;



// TODO: need a name that represents a block of storage but doesn't comflict with standard
// storage terminology like block, sector, page, etc.
typedef struct {
    storage_device_t *device;
    storage_addressing_t addressing;
    storage_ptr_t start;
    len_t len;
} storage_segment_t;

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
    storage_partition_t *partition;
    storage_device_t *device;
    storage_addr_t current_addr;
    storage_bounds_t bounds;
    // len_t stream_len;
} storage_stream_t;

typedef enum {
    STORAGE_OP_STATUS_NONE,
    STORAGE_OP_STATUS_PENDING,
    STORAGE_OP_STATUS_IN_PROGRESS,
    STORAGE_OP_STATUS_COMPLETE,
} storage_op_status_t;

typedef struct {
    storage_device_t *device;
    storage_partition_t *partition;
    storage_partition_action_t partition_action;
    storage_device_action_t device_action;
    storage_addr_t src_addr;
    storage_addr_t dest_addr;
    len_t offset;
    len_t len;
    storage_op_status_t status;
    code_t code;
    void *result;
} storage_op_t;


extern const storage_addr_t STORAGE_ADDR_NULL;
extern const storage_bounds_t STORAGE_BOUNDS_NULL;

#define STORAGE_ADDR_START() ((storage_addr_t){ .addressing = STORAGE_ADDRESSING_RELATIVE, .ptr = (ptr_t)0x00 })
#define STORAGE_PTR_NULL ((storage_ptr_t)0x00)


storage_addr_t storage_addr(storage_device_t *device, storage_partition_t *partition, storage_addressing_t addressing, storage_ptr_t ptr);
storage_addr_t storage_addr_rel(storage_device_t *device, storage_partition_t *partition, storage_ptr_t ptr);
storage_addr_t storage_addr_abs(storage_device_t *device, storage_partition_t *partition, storage_ptr_t ptr);
storage_addr_t storage_partition_addr(storage_partition_t *partition, storage_addressing_t addressing, storage_ptr_t ptr);
storage_addr_t storage_partition_addr_rel(storage_partition_t *partition, storage_ptr_t ptr);
storage_addr_t storage_partition_addr_abs(storage_partition_t *partition, storage_ptr_t ptr);
storage_addr_t storage_device_addr(storage_device_t *device, storage_addressing_t addressing, storage_ptr_t ptr);
storage_addr_t storage_device_addr_rel(storage_device_t *device, storage_ptr_t ptr);
storage_addr_t storage_device_addr_abs(storage_device_t *device, storage_ptr_t ptr);
storage_addr_t storage_addr_offset(storage_addr_t *addr, len_t offset);
storage_ptr_t storage_addr_to(storage_addr_t *addr, storage_addressing_t addressing);
storage_ptr_t storage_addr_to_abs(storage_addr_t *addr);
storage_ptr_t storage_addr_to_rel(storage_addr_t *addr);
/**
 * Compare two storage addresses.
 * Returns a comparison_t indicating the relative offset of addr2 from addr1.
 * Positive if addr2 is after addr1, negative if addr2 is before addr1.
 */
comparison_t storage_addr_compare(storage_addr_t *addr1, storage_addr_t *addr2);

code_t storage_bounds_init(storage_bounds_t *self, storage_device_t *device, storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
code_t storage_device_bounds_init(storage_bounds_t *self, storage_device_t *device, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
code_t storage_partition_bounds_init(storage_bounds_t *self, storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
storage_bounds_t storage_bounds(storage_device_t *device, storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
storage_bounds_t storage_device_bounds(storage_device_t *device, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
storage_bounds_t storage_partition_bounds(storage_partition_t *partition, storage_addressing_t addressing, 
    storage_ptr_t start, storage_ptr_t end);
bool storage_bounds_contains_addr(storage_bounds_t *self, storage_addr_t addr);
bool storage_bounds_contains(storage_bounds_t *self, storage_bounds_t *other);
vlen_t storage_bounds_get_offset_at(storage_bounds_t *self, storage_addr_t *addr);
storage_addr_t storage_bounds_get_addr_at(storage_bounds_t *self, storage_ptr_t rel_addr);
storage_addr_t storage_bounds_get_addr_from(storage_bounds_t *self, len_t offset);
bool storage_bounds_overlap(storage_bounds_t *self, storage_bounds_t *other);
len_t storage_bounds_get_len(storage_bounds_t *self);
code_t storage_bounds_validate(storage_bounds_t *self, bool allow_cross_partition);
storage_addr_t storage_bounds_start_addr(storage_bounds_t *self);
storage_addr_t storage_bounds_end_addr(storage_bounds_t *self);

void storage_op_reset(storage_op_t *self);
code_t storage_op_validate(storage_op_t *self);
code_t storage_op_init(storage_device_t *device, storage_op_t *self, storage_partition_action_t partition_action, 
    storage_device_action_t device_action, storage_addr_t src_addr, storage_addr_t dest_addr, 
    len_t offset, len_t len);

code_t storage_partition_init(storage_partition_t *self, const char *name, slen_t index, 
    storage_ptr_t base_addr, size_t partition_size, storage_device_t *device, 
    storage_partition_action_t permissions, storage_partition_flags_t  flags);
mlen_t storage_partition_get_count(storage_partition_t *self, storage_segment_unit_t segment_unit);
index_t storage_partition_get_index(storage_partition_t *self, storage_segment_unit_t segment_unit, ptr_t addr);
code_t storage_partition_validate_addr(storage_partition_t *self, storage_addr_t *addr, uint32_t offset, len_t len);
storage_addr_t storage_partition_get_start_addr(storage_partition_t *self);
storage_addr_t storage_partition_get_end_addr(storage_partition_t *self);
storage_addr_t storage_partition_get_addr(storage_partition_t *self, storage_addressing_t out_addressing, 
    storage_addr_t in_addr);
ptr_t storage_partition_get_rel_addr(storage_partition_t *self, storage_ptr_t abs_addr);
ptr_t storage_partition_get_abs_addr(storage_partition_t *self, storage_ptr_t rel_addr);
mlen_t storage_partition_get_count(storage_partition_t *self, storage_segment_unit_t segment_unit);
index_t storage_partition_get_index(storage_partition_t *self, storage_segment_unit_t segment_unit, 
    ptr_t addr);
storage_addr_t storage_partition_find_addr(storage_partition_t *self, storage_ptr_t addr);
bool storage_partition_has_permission(storage_partition_t *self, storage_partition_action_t permission);
vlen_t storage_partition_read(storage_partition_t *self, ptr_t dst_addr, len_t offset, len_t len);
vlen_t storage_partition_read_from(storage_partition_t *self, ptr_t dst_addr, storage_addr_t src_addr, len_t read_len);
/**
 * Raw program: hand `len` bytes to the device as they are. Nothing is erased first.
 * On flash this can only clear bits, so the target should have been erased with
 * storage_partition_erase. The device offset of `dst_addr` and `len` must be multiples of
 * the device's minimum write unit (storage_interface_min_write_unit, one page on flash).
 * This is the call a file system should use: it keeps its own track of what is erased.
 * @return `len`, or a negative code_t
 */
vlen_t storage_partition_program(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t len);
/**
 * Write `len` bytes at any offset of the partition, at any length.
 * On flash this is a read-modify-erase-write: each erase unit that the range touches is
 * read into a ram buffer (one erase unit, from the heap), changed, erased only if a bit
 * has to go from 0 to 1, and programmed back. Units that already hold the data are left
 * alone.
 * NOT safe against power loss: if power is lost between the erase and the program, the
 * whole erase unit is lost, including bytes that were not part of the write. Data that
 * must survive that belongs in a file system, or needs a journal (see TODO.md section 15).
 * Do not use it under a file system: use storage_partition_program and
 * storage_partition_erase there.
 * @return `len`, or a negative code_t
 */
vlen_t storage_partition_write_at(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t len);
/** storage_partition_write_at with an offset from the start of the partition. */
vlen_t storage_partition_write(storage_partition_t *self, len_t offset, ptr_t src_addr, len_t len);
vlen_t storage_partition_write_pattern(storage_partition_t *self, len_t offset, ptr_t src_addr, len_t write_len, len_t pattern_len);
vlen_t storage_partition_write_pattern_at(storage_partition_t *self, storage_addr_t dst_addr, ptr_t src_addr, len_t write_len, len_t pattern_len);
vlen_t storage_partition_set(storage_partition_t *self, storage_addr_t dst_addr, len_t write_len, char c);
/**
 * Erase a range. The device offset of `start` and `len` must be multiples of the device's
 * minimum erase unit (storage_interface_min_erase_unit, one sector on flash).
 * @return `len`, or a negative code_t
 */
vlen_t storage_partition_erase(storage_partition_t *self, storage_addr_t start, len_t len);
/**
 * Synchronize any pending writes to the storage partition.
 * This is particularly relevant for flash memory where writes may be buffered. If no flush is performed, some writes may not be committed to the storage device.
 * @param self The storage partition to synchronize.
 * @return CODE_SUCCESS if the synchronization was successful, 
 *         CODE_NO_CHANGE if the operation had no effect, 
 *         CODE_UNHANDLED if the operation is not supported by the underlying storage interface,
 *         or an appropriate error code otherwise.
 */
code_t storage_partition_sync(storage_partition_t *self);
code_t storage_partition_stream_init(storage_stream_t *store_stream, storage_partition_t *partition,
    len_t offset, len_t stream_len);

code_t storage_device_init(storage_device_t *self, const char *name, uint64_t id, inst_num_t inst_num, 
    storage_ptr_t base_addr, storage_interface_t *iface, storage_device_type_t device_type, 
    storage_partition_t *partitions, slen_t partition_count, storage_segment_size_t segment_sizes[STORAGE_SEGMENT_TYPE_COUNT], 
    storage_segment_unit_t primary_segment_unit, storage_device_action_t permissions);
code_t storage_device_validate_addr(storage_device_t *device, storage_addr_t *addr);
storage_ptr_t storage_device_get_rel_addr(storage_device_t *self, storage_ptr_t abs_addr);
storage_ptr_t storage_device_get_abs_addr(storage_device_t *self, storage_ptr_t rel_addr);
index_t storage_device_get_offset_at(storage_device_t *self, storage_addr_t *addr);
storage_addr_t storage_device_get_addr(storage_device_t *self, storage_addressing_t out_addressing, storage_addr_t in_addr);
storage_ptr_t storage_device_get_start_addr(storage_device_t *self);
len_t storage_device_get_size(storage_device_t *self);
code_t storage_device_get_partition(storage_device_t *self, storage_addr_t addr, len_t offset, 
    storage_partition_t **out_partition);
code_t storage_device_get_partition_from(storage_device_t *self, len_t offset, storage_partition_t **out_partition, storage_addr_t *out_partition_addr);
code_t storage_device_get_partition_at(storage_device_t *self, storage_addr_t addr, 
    storage_partition_t **out_partition);
bool storage_device_is_flash(storage_device_t *device);
bool storage_device_type_is_flash(storage_device_type_t device_type);

storage_segment_size_t storage_interface_min_write_unit(storage_interface_t *self);
storage_segment_size_t storage_interface_min_erase_unit(storage_interface_t *self);
storage_segment_size_t storage_interface_max_erase_unit(storage_interface_t *self);


#endif