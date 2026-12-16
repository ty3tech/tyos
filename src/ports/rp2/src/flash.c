#include "t3/rp2/core.h"
#include "t3/io/storage.h"
#include "t3/sys/core.h"
#include "t3/sys/kernel.h"


#if OS_CAPS(IO_STORAGE)
#if HAL_CAPS(FLASH)

#ifndef BOARD_STORAGE_DEVICE_COUNT
#pragma error "BOARD_STORAGE_DEVICE_COUNT must be specified to initialize flash storage"
#endif

#ifndef BOARD_FLASH_STORAGE_SIZE
#pragma error "BOARD_FLASH_STORAGE_SIZE must be specified to initialize flash storage"
#endif


#define FLASH_MULTICORE_TIMEOUT_MS 100

#include "hardware/flash.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "t3/io/storage.h"



// TODO: make more of this user configurable
#define FLASH_TOTAL_SIZE BOARD_FLASH_STORAGE_SIZE
#define FLASH_SWAP_SIZE FLASH_BLOCK_SIZE
#define FLASH_PERSISTENT_SIZE (1024 * 32)
#define FLASH_ROM_SIZE (FLASH_TOTAL_SIZE - FLASH_PERSISTENT_SIZE - FLASH_SWAP_SIZE)
#define FLASH_START ((storage_ptr_t)(XIP_BASE))
#define FLASH_END ((storage_ptr_t)(XIP_BASE + FLASH_TOTAL_SIZE))
#ifdef XIP_END
#if (XIP_BASE + FLASH_TOTAL_SIZE) != XIP_END
#pragma error "XIP_END must match FLASH_END"
#endif
#else
#define XIP_END (size_t)FLASH_END
#endif
#define FLASH_PERSISTENT_START (storage_ptr_t)(FLASH_END - FLASH_PERSISTENT_SIZE)
#define FLASH_PERSISTENT_END FLASH_END
#define FLASH_BLOCK_COUNT (FLASH_TOTAL_SIZE / FLASH_BLOCK_SIZE)

// TODO: make this user configurable
// #define FLASH_PARTITION_COUNT 2
// permissions masks are defined MSB == first partition, LSB == last partition
// i.e. 0b10 means the first partition has the permission, the second does not
#define FLASH_PARTITION_READ_MASK 0b110
#define FLASH_PARTITION_WRITE_MASK 0b010
#define FLASH_PARTITION_EXECUTE_MASK 0b100
#define FLASH_PARTITION_SYNC_MASK 0b010
#define FLASH_PARTITION_SIZES {FLASH_ROM_SIZE, FLASH_PERSISTENT_SIZE, FLASH_SWAP_SIZE}
#define FLASH_PARTITION_NAMES {"ROM", "STOR", "FSWAP"}
#define FLASH_PARTITION_FLAGS {STORAGE_PARTITION_FLAG_NONE, STORAGE_PARTITION_FLAG_NONE, STORAGE_PARTITION_FLAG_FSWAP}

// extern uint32_t __flash_persistent_start;
// extern uint32_t __flash_persistent_end;
// extern uint32_t __flash_persistent_size;
// #define FLASH_PERSISTENT_START __flash_persistent_start

typedef enum {
    RP2_FLASH_STATUS_UNINITIALIZED = 0,
    RP2_FLASH_STATUS_INITIALIZED = 1,
    RP2_FLASH_STATUS_MOUNTED = 2,
    RP2_FLASH_STATUS_UNMOUNTED = 3,
} rp2_flash_status_t;

typedef struct {
    storage_interface_t base;
    // TODO: should this be a queue?
    storage_op_t current_op;
    rp2_flash_status_t status;
    // TODO: treat the flash as a single block? since the QSPI interface effectively hides the
    // block size from the user. or should we keep a literal block representation?
    storage_partition_t partitions[BOARD_STORAGE_PARTITION_COUNT];
} rp2_flash_storage_interface_t;

static rp2_flash_storage_interface_t __flash_interface = {
    .status = RP2_FLASH_STATUS_UNINITIALIZED,
};

static void __reset_op(rp2_flash_storage_interface_t *self) {
    self->current_op.device = self->base.device;
    self->current_op.dest_addr = STORAGE_ADDR_NULL;
    self->current_op.src_addr = STORAGE_ADDR_NULL;
    self->current_op.len = 0;
    self->current_op.offset = 0;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_NOP;
    self->current_op.device_action = STORAGE_DEVICE_ACTION_NOP;
    self->current_op.partition = NULL;
    self->current_op.result = NULL;
    self->current_op.status = STORAGE_OP_STATUS_NONE;
    self->current_op.code = CODE_UNHANDLED;
}

static code_t __begin_op(rp2_flash_storage_interface_t *self) {
    if (self->current_op.status > STORAGE_OP_STATUS_NONE && self->current_op.status < STORAGE_OP_STATUS_COMPLETE) {
        return error(CODE_RESOURCE_UNAVAILABLE, "__validate_op: operation is already in progress with status %d", self->current_op.status);
    }
    __reset_op(self);
    self->current_op.status = STORAGE_OP_STATUS_PENDING;
    return CODE_SUCCESS;
}

static code_t __handle_op(rp2_flash_storage_interface_t *self) {
    if (self->current_op.status != STORAGE_OP_STATUS_PENDING) {
        return error(CODE_RESOURCE_UNAVAILABLE, "__validate_op: operation is not pending with status %d", self->current_op.status);
    }
    self->current_op.status = STORAGE_OP_STATUS_IN_PROGRESS;
    return CODE_SUCCESS;
}

static code_t __end_op(rp2_flash_storage_interface_t *self) {
    if (self->current_op.status < STORAGE_OP_STATUS_PENDING) {
        return error(CODE_INVALID_STATE, "__end_op: operation is not in progress with status %d", self->current_op.status);
    } else if (self->current_op.status > STORAGE_OP_STATUS_IN_PROGRESS) {
        return error(CODE_INVALID_STATE, "__end_op: operation is already completed with status %d", self->current_op.status);
    }
    self->current_op.status = STORAGE_OP_STATUS_COMPLETE;
    return CODE_SUCCESS;
}

static void __call_flash_write(void *param) {
    rp2_flash_storage_interface_t *self = param;
    if_not_try(__handle_op(self)) {
        return;
    }

    storage_ptr_t write_addr = storage_addr_to_abs(&self->current_op.dest_addr) + self->current_op.offset;
    // self->current_op.result = mem->cpy(write_addr, self->current_op.src_addr.ptr, self->current_op.len);

    index_t offset = storage_device_get_offset_at(self->base.device, &self->current_op.dest_addr);
    if (offset < 0 || (offset + self->current_op.offset) >= FLASH_TOTAL_SIZE) {
        self->current_op.code = error(CODE_OUT_OF_BOUNDS, "__call_flash_write: offset %li for addr %p is outside of flash bounds", offset, self->current_op.dest_addr.ptr);
        self->current_op.result = NULL;
        try(__end_op(self));
        return;
    }
    
    flash_range_program((uint32_t)offset + self->current_op.offset, (const uint8_t *)self->current_op.src_addr.ptr, self->current_op.len);
    self->current_op.result = write_addr;
    
    if (self->current_op.result == NULL) {
        self->current_op.code = error(CODE_INVALID_STATE, "__call_flash_write: failed to write %d bytes from %p to %p", self->current_op.len, self->current_op.src_addr.ptr, write_addr);
    } else {
        self->current_op.code = CODE_SUCCESS;
    }
    try(__end_op(self));
}

static void __call_flash_read(void *param) {
    rp2_flash_storage_interface_t *self = param;
    if_not_try(__handle_op(self)) {
        return;
    }

    storage_ptr_t read_addr = storage_addr_to_abs(&self->current_op.src_addr) + self->current_op.offset;
    self->current_op.result = mem->cpy(self->current_op.dest_addr.ptr, read_addr, self->current_op.len);

    if (self->current_op.result == NULL) {
        self->current_op.code = error(CODE_INVALID_STATE, "__call_flash_read: failed to read %d bytes from %p to %p", self->current_op.len, self->current_op.dest_addr.ptr, read_addr);
    } else {
        self->current_op.code = CODE_SUCCESS;
    }
    try(__end_op(self));
}

static void __call_flash_erase(void *param) {
    rp2_flash_storage_interface_t *self = param;
    if_not_try(__handle_op(self)) {
        return;
    }

    storage_ptr_t erase_addr = storage_addr_to_abs(&self->current_op.dest_addr) + self->current_op.offset;

    if ((uint32_t)(erase_addr + self->current_op.len) > XIP_END) {
        error(CODE_OUT_OF_BOUNDS, "__call_flash_erase: addr range %p - %p is out of bounds of flash storage", erase_addr, erase_addr + self->current_op.len);
    }

    index_t offset = storage_device_get_offset_at(self->base.device, &self->current_op.dest_addr);
    if (offset < 0 || (offset + self->current_op.offset) >= FLASH_TOTAL_SIZE) {
        self->current_op.code = error(CODE_OUT_OF_BOUNDS, "__call_flash_erase: offset %li for addr %p is outside of flash bounds", offset, self->current_op.dest_addr.ptr);
        self->current_op.result = NULL;
        try(__end_op(self));
        return;
    }

    // self->current_op.result = memset(erase_addr, 1, self->current_op.len);
    flash_range_erase((uint32_t)offset + self->current_op.offset, self->current_op.len);
    self->current_op.result = erase_addr;

    if (self->current_op.result == NULL) {
        self->current_op.code = error(CODE_INVALID_STATE, "__call_flash_erase: failed to erase %d bytes between %p to %p", self->current_op.len, erase_addr, erase_addr + self->current_op.len);
    } else {
        self->current_op.code = CODE_SUCCESS;
    }
    try(__end_op(self));
}

static void __call_flash_sync(void *param) {
    rp2_flash_storage_interface_t *self = param;
    if_not_try(__handle_op(self)) {
        return;
    }

    // TODO: implement flash sync, if caching is enable need to ensure all data is flushed to memory
    // seems no way to know what effect the cache flush had, so we assume it succeeded
    flash_flush_cache();
    self->current_op.code = CODE_SUCCESS;
    try(__end_op(self));
}

static vlen_t __rp2_flash_storage_read(storage_interface_t *iface, storage_ptr_t dest_addr, storage_addr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    try_fail(__begin_op(self));

    storage_bounds_t op_bounds;
    storage_bounds_init(&op_bounds, self->base.device, src_addr.partition, src_addr.addressing, src_addr.ptr, storage_addr_offset(&src_addr, len).ptr);

    if (!storage_bounds_contains(&self->base.device->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_write: addr bounds %p - %p is out of bounds of device %s", op_bounds.start, op_bounds.end);
    }

    if (src_addr.partition == NULL) {
        storage_device_get_partition_at(self->base.device, src_addr, &self->current_op.partition);
    } else {
        self->current_op.partition = src_addr.partition;
    }

    if (self->current_op.partition == NULL) {
        __reset_op(self);
        return error(CODE_INVALID_STATE, "__rp2_flash_storage_write: failed to find partition for addr %p", src_addr.ptr);
    }

    if (!storage_bounds_contains(&self->current_op.partition->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_write: erase bounds are out of bounds of partition %s", src_addr.ptr, self->current_op.partition->name);
    }

    self->current_op.dest_addr = storage_device_addr(self->base.device, STORAGE_ADDRESSING_ABSOLUTE, dest_addr);
    self->current_op.src_addr = src_addr;
    self->current_op.len = len;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_READ;

    code_t result = CODE_UNHANDLED;
    int rp2_code = PICO_OK;

    if (multicore_lockout_victim_is_initialized(get_core_num()^1)) {
        rp2_code = flash_safe_execute(__call_flash_read, self, FLASH_MULTICORE_TIMEOUT_MS);
        result = hal_sys_translate_native_code(rp2_code);
    } else {
        // if the other core is not initialized, we can just call the function directly
        __call_flash_read(self);
        result = self->current_op.code;
    }

    if (FAILURE) {
        return error(result, "__rp2_flash_storage_read: operation failed with native code: %d", rp2_code);
    }

    if (self->current_op.result != NULL) {
        // everything looks like success, return the requested read len. 
        return len;
    } else {
        return error(CODE_INVALID_STATE, "__rp2_flash_storage_read: operation reported success but no result was set.");
    }
}

static vlen_t __rp2_flash_storage_write(storage_interface_t *iface, storage_addr_t dst_addr, storage_ptr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    try_fail(__begin_op(self));

    storage_bounds_t op_bounds;
    storage_bounds_init(&op_bounds, self->base.device, dst_addr.partition, dst_addr.addressing, dst_addr.ptr, storage_addr_offset(&dst_addr, len).ptr);

    if (!storage_bounds_contains(&self->base.device->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_write: addr bounds %p - %p is out of bounds of device %s", op_bounds.start, op_bounds.end);
    }

    storage_device_get_partition_at(self->base.device, dst_addr, &self->current_op.partition);
    if (self->current_op.partition == NULL) {
        __reset_op(self);
        return error(CODE_INVALID_STATE, "__rp2_flash_storage_write: failed to find partition for addr %p", dst_addr.ptr);
    }

    if (!storage_bounds_contains(&self->current_op.partition->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_write: erase bounds are out of bounds of partition %s", dst_addr.ptr, self->current_op.partition->name);
    }

    self->current_op.dest_addr = dst_addr;
    self->current_op.src_addr = storage_device_addr(self->base.device, STORAGE_ADDRESSING_ABSOLUTE, src_addr);
    self->current_op.len = len;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_WRITE;

    code_t result = CODE_UNHANDLED;
    int rp2_code = PICO_OK;

    if (multicore_lockout_victim_is_initialized(get_core_num()^1)) {
        rp2_code = flash_safe_execute(__call_flash_write, self, FLASH_MULTICORE_TIMEOUT_MS);
        result = hal_sys_translate_native_code(rp2_code);
    } else {
        // if the other core is not initialized, we can just call the function directly
        __call_flash_write(self);
        result = self->current_op.code;
    }

    if (FAILURE) {
        return error(result, "__rp2_flash_storage_write: operation failed with native code: %d", rp2_code);
    }

    if (self->current_op.result != NULL) {
        // everything looks like success, return the requested read len. 
        return len;
    } else {
        return error(CODE_INVALID_STATE, "__rp2_flash_storage_write: operation reported success but no result was set.");
    }
}

static code_t __rp2_flash_storage_sync(storage_interface_t *iface) {
    rp2_flash_storage_interface_t *self = iface->impl;
    __reset_op(self);
    self->current_op.device_action = STORAGE_DEVICE_ACTION_SYNC;

    // TODO: implement flash sync, if caching is enable need to ensure all data is flushed to memory

    return CODE_SUCCESS;
}

static vlen_t __rp2_flash_storage_erase(storage_interface_t *iface, storage_addr_t start_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    
    try_fail(__begin_op(self));

    storage_bounds_t op_bounds;
    storage_bounds_init(&op_bounds, self->base.device, start_addr.partition, start_addr.addressing, start_addr.ptr, storage_addr_offset(&start_addr, len).ptr);

    if (!storage_bounds_contains(&self->base.device->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_erase: addr %p is out of bounds of device %s", start_addr, self->base.device->name);
    }

    storage_device_get_partition_at(self->base.device, start_addr, &self->current_op.partition);
    if (self->current_op.partition == NULL) {
        __reset_op(self);
        return error(CODE_INVALID_STATE, "__rp2_flash_storage_erase: failed to find partition for addr %p", start_addr);
    }

    if (!storage_bounds_contains(&self->current_op.partition->bounds, &op_bounds)) {
        __reset_op(self);
        return error(CODE_OUT_OF_BOUNDS, "__rp2_flash_storage_erase: erase bounds are out of bounds of partition %s", start_addr, self->current_op.partition->name);
    }
    
    self->current_op.dest_addr = start_addr;
    self->current_op.len = len;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_ERASE;
    self->current_op.device_action = STORAGE_DEVICE_ACTION_NOP;
    self->current_op.src_addr = STORAGE_ADDR_NULL;
    self->current_op.offset = 0;

    code_t result = CODE_UNHANDLED;
    int rp2_code = PICO_OK;

    if (multicore_lockout_victim_is_initialized(get_core_num()^1)) {
        rp2_code = flash_safe_execute(__call_flash_erase, self, FLASH_MULTICORE_TIMEOUT_MS);
        result = hal_sys_translate_native_code(rp2_code);
    } else {
        // if the other core is not initialized, we can just call the function directly
        __call_flash_erase(self);
        result = self->current_op.code;
    }
    
    if (FAILURE) {
        return error(result, "__rp2_flash_storage_erase: operation failed with native code: %d", rp2_code);
    }

    return len;
}

static void __rp2_flash_storage_reset(rp2_flash_storage_interface_t *self) {
    self->base.impl = NULL;
    self->base.device = NULL;
    self->base.protocol = STORAGE_INTERFACE_PROTOCOL_UNKNOWN;
    self->base.read = NULL;
    self->base.write = NULL;
    self->base.erase = NULL;
    self->base.sync = NULL;
    self->base.dispose = NULL;
    __reset_op(self);
}

static void __rp2_flash_storage_dispose(storage_interface_t *iface) {
    rp2_flash_storage_interface_t *self = iface->impl;
    // TODO: what else?
    __rp2_flash_storage_reset(self);
    self->current_op.device = NULL;
}

code_t rp2_flash_storage_interface_init(rp2_flash_storage_interface_t *self, storage_device_t *device) {
    __rp2_flash_storage_reset(self);

    self->base.impl = self;
    self->base.device = device;
    self->base.protocol = STORAGE_INTERFACE_PROTOCOL_QSPI;
    self->base.read = __rp2_flash_storage_read;
    self->base.write = __rp2_flash_storage_write;
    self->base.erase = __rp2_flash_storage_erase;
    self->base.sync = __rp2_flash_storage_sync;
    self->base.dispose = __rp2_flash_storage_dispose;
    __reset_op(self);

    return CODE_SUCCESS;
}

code_t rp2_flash_storage_device_init(storage_device_t *self, inst_num_t inst_num) {
    if (__flash_interface.status != RP2_FLASH_STATUS_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "rp2_flash_storage_persistent_init: flash storage is already initialized");
    }

    const len_t partition_sizes[BOARD_STORAGE_PARTITION_COUNT] = FLASH_PARTITION_SIZES;
    const char *partition_names[BOARD_STORAGE_PARTITION_COUNT] = FLASH_PARTITION_NAMES;
    const storage_partition_flags_t partition_flags[BOARD_STORAGE_PARTITION_COUNT] = FLASH_PARTITION_FLAGS;
    storage_ptr_t partition_start = FLASH_START;
    for (int i = 0; i < BOARD_STORAGE_PARTITION_COUNT; i++) {
        int permission_mask_index = (BOARD_STORAGE_PARTITION_COUNT - 1) - i;
        storage_partition_action_t permissions = STORAGE_PARTITION_ACTION_NOP;
        permissions |= (FLASH_PARTITION_READ_MASK & 1 << permission_mask_index) ? STORAGE_PARTITION_ACTION_READ : 0;
        permissions |= (FLASH_PARTITION_WRITE_MASK & 1 << permission_mask_index) ? (STORAGE_PARTITION_ACTION_WRITE | STORAGE_PARTITION_ACTION_ERASE) : 0;
        permissions |= (FLASH_PARTITION_EXECUTE_MASK & 1 << permission_mask_index) ? STORAGE_PARTITION_ACTION_EXECUTE : 0;
        permissions |= (FLASH_PARTITION_SYNC_MASK & 1 << permission_mask_index) ? STORAGE_PARTITION_ACTION_SYNC : 0;
        try_fail(storage_partition_init(&__flash_interface.partitions[i], partition_names[i], i,
            partition_start, partition_sizes[i], self, permissions, partition_flags[i]));

        partition_start += partition_sizes[i];
    }

    rp2_flash_storage_interface_init(&__flash_interface, self);

    storage_segment_size_t segment_sizes[STORAGE_SEGMENT_TYPE_COUNT] = {
        [STORAGE_SEGMENT_TYPE_DEVICE] = {STORAGE_SEGMENT_TYPE_DEVICE, FLASH_TOTAL_SIZE},
        [STORAGE_SEGMENT_TYPE_BLOCK] = {STORAGE_SEGMENT_TYPE_BLOCK, FLASH_BLOCK_SIZE},
        [STORAGE_SEGMENT_TYPE_SECTOR] = {STORAGE_SEGMENT_TYPE_SECTOR, FLASH_SECTOR_SIZE},
        [STORAGE_SEGMENT_TYPE_PAGE] = {STORAGE_SEGMENT_TYPE_PAGE, FLASH_PAGE_SIZE},
        [STORAGE_SEGMENT_TYPE_BYTE] = {STORAGE_SEGMENT_TYPE_BYTE, 1},
    };
    
    uint64_t flash_id;
    flash_get_unique_id((int8_t *)&flash_id);

    storage_device_init(self, "FLASH", flash_id, inst_num, FLASH_START, &__flash_interface.base, STORAGE_DEVICE_TYPE_FLASH_NOR, 
        __flash_interface.partitions, BOARD_STORAGE_PARTITION_COUNT, 
        segment_sizes, STORAGE_SEGMENT_TYPE_SECTOR, 
        STORAGE_DEVICE_ACTION_FORMAT | STORAGE_DEVICE_ACTION_MOUNT | STORAGE_DEVICE_ACTION_SEEK);

    __flash_interface.status = RP2_FLASH_STATUS_INITIALIZED;
    
    return CODE_SUCCESS;
}


code_t hal_storage_device_init(storage_device_t *storage, inst_num_t inst_num) {
    validate(inst_num < BOARD_STORAGE_DEVICE_COUNT);
    storage->id = inst_num;

    return rp2_flash_storage_device_init(storage, inst_num);
}

#else
    #error "Flash storage not supported on this platform"
#endif
#endif
