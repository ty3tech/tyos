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



#define FLASH_PERSISTENT_SIZE (1024 * 16)
#define FLASH_PERSISTENT_END (ptr_t)(XIP_END)
#define FLASH_PERSISTENT_START (ptr_t)(FLASH_PERSISTENT_END - FLASH_PERSISTENT_SIZE)

// extern uint32_t __flash_persistent_start;
// extern uint32_t __flash_persistent_end;
// extern uint32_t __flash_persistent_size;
// #define FLASH_PERSISTENT_START __flash_persistent_start



typedef struct {
    storage_interface_t base;
    ptr_t current_src_addr;
    ptr_t current_dst_addr;
    len_t current_len;
    storage_action_t current_action;
    void *current_result;
    storage_block_t block;
} rp2_flash_storage_interface_t;

static rp2_flash_storage_interface_t __flash_interface;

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
    storage_block_init(&__flash_interface.block, FLASH_PERSISTENT_START, FLASH_PERSISTENT_SIZE, self);
    storage_device_init(self, STORAGE_DEVICE_TYPE_FLASH_NOR, &__flash_interface.block, 1, FLASH_BLOCK_SIZE,
        FLASH_SECTOR_SIZE, FLASH_PAGE_SIZE, 32, STORAGE_ACTION_READ | STORAGE_ACTION_WRITE | STORAGE_ACTION_ERASE);

    rp2_flash_storage_interface_init(&__flash_interface, self);
    self->interface.impl = &__flash_interface;
    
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
