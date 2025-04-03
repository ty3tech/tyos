#include "t3/io/storage.h"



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
#include "pico/flash.h"
#include "t3/io/storage.h"



#define FLASH_TOTAL_SIZE (uint32_t)BOARD_FLASH_STORAGE_SIZE
#define FLASH_PERSISTENT_SIZE (1024 * 16)
#define FLASH_ROM_SIZE FLASH_TOTAL_SIZE - FLASH_PERSISTENT_SIZE
#define FLASH_START (ptr_t)(XIP_BASE)
#define FLASH_END (ptr_t)(XIP_BASE + FLASH_TOTAL_SIZE)
#define FLASH_PERSISTENT_START (ptr_t)(FLASH_END - FLASH_PERSISTENT_SIZE)
#define FLASH_PERSISTENT_END FLASH_END
#define FLASH_BLOCK_COUNT (FLASH_TOTAL_SIZE / FLASH_BLOCK_SIZE)
#define FLASH_WORD_SIZE 32

// TODO: make this user configurable
#define FLASH_PARTITION_COUNT 2
#define FLASH_PARTITION_READ_MASK 0b11
#define FLASH_PARTITION_WRITE_MASK 0b01
#define FLASH_PARTITION_EXECUTE_MASK 0b10
#define FLASH_PARTITION_SIZES {FLASH_ROM_SIZE, FLASH_PERSISTENT_SIZE}
#define FLASH_PARTITION_NAMES {"ROM", "STOR"}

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
    ptr_t current_src_addr;
    ptr_t current_dst_addr;
    len_t current_len;
    storage_action_t current_action;
    void *current_result;
    rp2_flash_status_t status;
    // TODO: treat the flash as a single block? since the QSPI interface effectively hides the
    // block size from the user. or should we keep a literal block representation?
    storage_partition_t partitions[FLASH_PARTITION_COUNT];
} rp2_flash_storage_interface_t;

static rp2_flash_storage_interface_t __flash_interface = {
    .status = RP2_FLASH_STATUS_UNINITIALIZED,
};

static void __reset_flash_action(rp2_flash_storage_interface_t *self) {
    self->current_action = STORAGE_ACTION_NOP;
    self->current_dst_addr = NULL;
    self->current_src_addr = NULL;
    self->current_len = 0;
    self->current_result = NULL;
}

static void __call_flash_write(void *param) {
    rp2_flash_storage_interface_t *self = param;
    ptr_t write_addr = XIP_BASE + self->current_dst_addr;
    self->current_result = mem->cpy(write_addr, self->current_src_addr, self->current_len);
}

static void __call_flash_read(void *param) {
    rp2_flash_storage_interface_t *self = param;
    ptr_t read_addr = XIP_BASE + self->current_src_addr;
    self->current_result = mem->cpy(self->current_dst_addr, read_addr, self->current_len);
}

static void __call_flash_erase(void *param) {
    rp2_flash_storage_interface_t *self = param;
    ptr_t start = self->current_dst_addr;

    if ((uint32_t)(start + self->current_len) > XIP_END) {
        error(CODE_OUT_OF_BOUNDS, "__call_flash_erase: addr range %p - %p is out of bounds of flash storage", start, start + self->current_len);
    }
    
    memset(start, 1, self->current_len);
}

static len_t __rp2_flash_storage_read(storage_interface_t *iface, ptr_t dst_addr, ptr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    self->current_action = STORAGE_ACTION_READ;
    self->current_dst_addr = dst_addr;
    self->current_src_addr = src_addr;
    self->current_len = len;
    int rp2_code = flash_safe_execute(__call_flash_read, self, FLASH_MULTICORE_TIMEOUT_MS);
    code_t result = hal_sys_translate_native_code(rp2_code);
    __reset_flash_action(self);
    if (FAILURE) {
        error(result, "__rp2_flash_storage_read: operation failed with native code: %d", rp2_code);
        return 0;
    }

    if (self->current_result != NULL) {
        // everything looks like success, return the requested read len. 
        self->current_result = NULL;
        return len;
    } else {
        error(CODE_INVALID_STATE, "__rp2_flash_storage_read: operation reported success but no current_result was set.");
        return 0;
    }
}

static len_t __rp2_flash_storage_write(storage_interface_t *iface, ptr_t dst_addr, ptr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    self->current_action = STORAGE_ACTION_WRITE;
    self->current_dst_addr = dst_addr;
    self->current_src_addr = src_addr;
    self->current_len = len;
    int rp2_code = flash_safe_execute(__call_flash_write, self, FLASH_MULTICORE_TIMEOUT_MS);
    code_t result = hal_sys_translate_native_code(rp2_code);
    __reset_flash_action(self);
    if (FAILURE) {
        error(result, "__rp2_flash_storage_write: operation failed with native code: %d", rp2_code);
        return 0;
    }

    if (self->current_result != NULL) {
        // everything looks like success, return the requested read len. 
        self->current_result = NULL;
        return len;
    } else {
        error(CODE_INVALID_STATE, "__rp2_flash_storage_write: operation reported success but no current_result was set.");
        return 0;
    }
}

static code_t __rp2_flash_storage_sync(storage_interface_t *iface) {
    rp2_flash_storage_interface_t *self = iface->impl;
    self->current_action = STORAGE_ACTION_SYNC;
    __reset_flash_action(self);

    // TODO: implement flash sync, if caching is enable need to ensure all data is flushed to memory

    return CODE_SUCCESS;
}

static code_t __rp2_flash_storage_erase(storage_interface_t *iface, ptr_t dst_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    self->current_action = STORAGE_ACTION_ERASE;
    self->current_dst_addr = dst_addr;
    self->current_len = len;
    self->current_src_addr = NULL;
    int rp2_code = flash_safe_execute(__call_flash_erase, self, FLASH_MULTICORE_TIMEOUT_MS);
    code_t result = hal_sys_translate_native_code(rp2_code);
    __reset_flash_action(self);
    if (FAILURE) {
        return error(result, "__rp2_flash_storage_erase: operation failed with native code: %d", rp2_code);
    }

    return result;
}

static void __rp2_flash_storage_dispose(storage_interface_t *iface) {
    rp2_flash_storage_interface_t *self = iface->impl;
    self->base.impl = NULL;
    self->current_action = STORAGE_ACTION_NOP;
    self->current_dst_addr = NULL;
    self->current_src_addr = NULL;
    self->current_len = 0;
    self->current_result = NULL;
    self->base.read = NULL;
    self->base.write = NULL;
    self->base.dispose = NULL;
    
}

code_t rp2_flash_storage_interface_init(rp2_flash_storage_interface_t *self, storage_device_t *device) {
    self->base.impl = self;
    self->base.device = device;
    self->base.protocol = STORAGE_INTERFACE_PROTOCOL_QSPI;
    self->current_action = STORAGE_ACTION_NOP;
    self->current_dst_addr = NULL;
    self->current_src_addr = NULL;
    self->current_len = 0;
    self->current_result = NULL;
    self->base.read = __rp2_flash_storage_read;
    self->base.write = __rp2_flash_storage_write;
    self->base.erase = __rp2_flash_storage_erase;
    self->base.sync = __rp2_flash_storage_sync;
    self->base.dispose = __rp2_flash_storage_dispose;

    return CODE_SUCCESS;
}

code_t rp2_flash_storage_device_init(storage_device_t *self) {
    if (__flash_interface.status != RP2_FLASH_STATUS_UNINITIALIZED) {
        return error(CODE_INVALID_STATE, "rp2_flash_storage_persistent_init: flash storage is already initialized");
    }

    len_t partition_sizes[] = FLASH_PARTITION_SIZES;
    const char *partition_names[] = FLASH_PARTITION_NAMES;
    ptr_t partition_start = FLASH_START;
    for (int i = 0; i < FLASH_PARTITION_COUNT; i++) {
        try_fail(storage_partition_init(&__flash_interface.partitions[i], partition_names[i], 
            partition_start, partition_sizes[i], self));

        partition_start += partition_sizes[i];
    }
    
    storage_device_init(self, STORAGE_DEVICE_TYPE_FLASH_NOR, __flash_interface.partitions, 
        FLASH_PARTITION_COUNT, FLASH_BLOCK_COUNT, FLASH_BLOCK_SIZE, FLASH_SECTOR_SIZE, 
        FLASH_PAGE_SIZE, FLASH_WORD_SIZE, STORAGE_ACTION_READ | STORAGE_ACTION_WRITE | STORAGE_ACTION_ERASE);

    rp2_flash_storage_interface_init(&__flash_interface, self);
    self->interface.impl = &__flash_interface;

    __flash_interface.status = RP2_FLASH_STATUS_INITIALIZED;
    
    return CODE_SUCCESS;
}


code_t hal_storage_device_init(storage_device_t *storage, inst_num_t inst_num) {
    validate(inst_num < BOARD_STORAGE_DEVICE_COUNT);
    storage->id = inst_num;

    return rp2_flash_storage_device_init(storage);
}

#else
    #error "Flash storage not supported on this platform"
#endif
#endif
