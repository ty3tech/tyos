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


// how long flash_safe_execute waits for the other core to park in ram
#define FLASH_MULTICORE_TIMEOUT_MS 100

#include "hardware/flash.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "hardware/sync.h"
#include "t3/io/storage.h"
#include "t3/rp2/board.h"
#include "t3/rp2/cpu.h"
#include <string.h>



// TODO: make more of this user configurable
#define FLASH_TOTAL_SIZE BOARD_FLASH_STORAGE_SIZE
#define FLASH_SWAP_SIZE FLASH_BLOCK_SIZE
#define FLASH_PERSISTENT_SIZE (1024 * 1024)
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

// end of the firmware image in flash, from the linker script
extern char __flash_binary_end;

/**
 * number of bytes at the start of flash that hold the running firmware
 */
static uint32_t __flash_image_size() {
    uint32_t end = (uint32_t)&__flash_binary_end;
    if (end < XIP_BASE || end > XIP_BASE + FLASH_TOTAL_SIZE) {
        // not running from flash (a ram build)
        return 0;
    }
    return end - XIP_BASE;
}

/**
 * Turn an address into an offset from the start of flash and check it.
 * `align` is the unit the offset and len must be multiples of (1 for none).
 * `modify` is true for program and erase, which may not touch the firmware image.
 */
static code_t __flash_resolve(rp2_flash_storage_interface_t *self, const char *op, storage_addr_t addr, 
    len_t len, uint32_t align, bool modify, uint32_t *out_offset) {
    if (addr.device == NULL) {
        addr.device = self->base.device;
    }
    if (len == 0) {
        return error(CODE_INVALID_ARGS, "rp2 flash %s: len is 0", op);
    }

    uint32_t abs = (uint32_t)storage_addr_to_abs(&addr);
    if (abs < XIP_BASE || (uint64_t)(abs - XIP_BASE) + len > FLASH_TOTAL_SIZE) {
        return error(CODE_OUT_OF_BOUNDS, "rp2 flash %s: range %p + %u is outside of flash", op, (void *)abs, len);
    }

    uint32_t offset = abs - XIP_BASE;
    if (((offset | len) & (align - 1)) != 0) {
        return error(CODE_INVALID_ARGS, "rp2 flash %s: offset 0x%x and len %u must be multiples of %u", op, offset, len, align);
    }

    if (modify && offset < __flash_image_size()) {
        return error(CODE_ACCESS_DENIED, "rp2 flash %s: offset 0x%x is inside the firmware image (ends at 0x%x)", op, offset, __flash_image_size());
    }

    *out_offset = offset;
    return CODE_SUCCESS;
}

typedef struct {
    uint32_t offset;
    const uint8_t *data;
    size_t len;
} rp2_flash_call_t;

// The two functions below run with interrupts off and the other core locked out, and flash
// can't be read while the sdk call is running. Keep them to the one sdk call (which lives
// in ram): no logging, no error handling, nothing else that could need an interrupt.
static void __flash_program_locked(void *param) {
    rp2_flash_call_t *call = param;
    flash_range_program(call->offset, call->data, call->len);
}

static void __flash_erase_locked(void *param) {
    rp2_flash_call_t *call = param;
    flash_range_erase(call->offset, call->len);
}

static bool __other_core_is_running(uint other) {
    if (other == 0) {
        // core 0 always runs
        return true;
    }
#if OS_CAPS(IO_CPU)
    rp2_cpu_core_t *core = board_get_rp2_core(other);
    // entry is set before the core is launched and cleared when it exits
    return core != NULL && (core->state.is_running || core->state.entry != NULL);
#else
    return false;
#endif
}

/**
 * Run a flash program or erase so that nothing executes from flash while it runs.
 * XIP is off for the duration, so interrupts are off on this core and the other core has to
 * be parked in ram:
 * - if the other core is a lockout victim, flash_safe_execute parks it and turns the
 *   interrupts off.
 * - if the other core is not running, turning the interrupts off is enough.
 * - if the other core is running and is not a lockout victim, there is no safe way to do
 *   this and the call fails.
 * An erase of one sector takes around 50 ms, and up to 400 ms on a worn chip. Interrupts
 * are off for that long.
 */
static code_t __flash_exec(void (*func)(void *), rp2_flash_call_t *call) {
    uint other = get_core_num() ^ 1;

    if (multicore_lockout_victim_is_initialized(other)) {
        int rp2_code = flash_safe_execute(func, call, FLASH_MULTICORE_TIMEOUT_MS);
        if (rp2_code != PICO_OK) {
            code_t result = hal_sys_translate_native_code(rp2_code);
            return error(IS_FAILURE(result) ? result : CODE_ERROR, "rp2 flash: flash_safe_execute failed with native code %d", rp2_code);
        }
        return CODE_SUCCESS;
    }

    // check with interrupts off, so nothing on this core can start the other one in between
    uint32_t irq_state = save_and_disable_interrupts();
    if (__other_core_is_running(other)) {
        restore_interrupts(irq_state);
        return error(CODE_INVALID_STATE, "rp2 flash: core%u is running and is not a lockout victim, can't program or erase safely", other);
    }
    func(call);
    restore_interrupts(irq_state);
    return CODE_SUCCESS;
}

static bool __is_in_flash(const void *ptr, len_t len) {
    uint32_t start = (uint32_t)ptr;
    return start < XIP_BASE + FLASH_TOTAL_SIZE && (uint64_t)start + len > XIP_BASE;
}

static vlen_t __rp2_flash_storage_read(storage_interface_t *iface, storage_ptr_t dest_addr, storage_addr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    uint32_t offset;
    try_fail(__flash_resolve(self, "read", src_addr, len, 1, false, &offset));
    if (dest_addr == NULL) {
        return error(CODE_NULL_REF, "rp2 flash read: dest_addr is NULL");
    }

    // flash is memory mapped (XIP), a read is a copy. if the other core is in the middle of
    // a program or erase, this core is parked by the lockout and never gets here.
    memcpy(dest_addr, (const void *)(XIP_BASE + offset), len);
    return len;
}

/**
 * raw page program. does not erase: bits can only go from 1 to 0.
 */
static vlen_t __rp2_flash_storage_write(storage_interface_t *iface, storage_addr_t dst_addr, storage_ptr_t src_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    uint32_t offset;
    try_fail(__flash_resolve(self, "program", dst_addr, len, FLASH_PAGE_SIZE, true, &offset));
    if (src_addr == NULL) {
        return error(CODE_NULL_REF, "rp2 flash program: src_addr is NULL");
    }

    try_fail(__begin_op(self));
    self->current_op.dest_addr = dst_addr;
    self->current_op.src_addr = storage_device_addr(self->base.device, STORAGE_ADDRESSING_ABSOLUTE, src_addr);
    self->current_op.len = len;
    self->current_op.partition = dst_addr.partition;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_WRITE;
    try(__handle_op(self));

    // flash can't be read while it is being programmed, so a source that is itself in flash
    // (a string literal, a const table) goes through a page buffer on the stack
    bool bounce = __is_in_flash(src_addr, len);
    uint8_t page[FLASH_PAGE_SIZE];
    const uint8_t *src = src_addr;
    code_t result = CODE_SUCCESS;
    len_t done = 0;

    while (done < len) {
        rp2_flash_call_t call = {
            .offset = offset + done,
            .data = src + done,
            .len = len - done,
        };
        if (bounce) {
            memcpy(page, src + done, FLASH_PAGE_SIZE);
            call.data = page;
            call.len = FLASH_PAGE_SIZE;
        }

        result = __flash_exec(__flash_program_locked, &call);
        if (IS_FAILURE(result)) {
            break;
        }

        if (memcmp((const void *)(XIP_BASE + call.offset), call.data, call.len) != 0) {
            result = error(CODE_IO_ERROR, "rp2 flash program: verify failed at offset 0x%x, len %u. was the range erased?", call.offset, call.len);
            break;
        }
        done += call.len;
    }

    self->current_op.code = result;
    try(__end_op(self));

    // not a ?: of the two: len is unsigned and would turn a negative code into a huge length
    if (IS_FAILURE(result)) {
        return result;
    }
    return len;
}

static code_t __rp2_flash_storage_sync(storage_interface_t *iface) {
    // nothing is cached: program and erase return when the data is in flash
    return CODE_SUCCESS;
}

static vlen_t __rp2_flash_storage_erase(storage_interface_t *iface, storage_addr_t start_addr, len_t len) {
    rp2_flash_storage_interface_t *self = iface->impl;
    uint32_t offset;
    try_fail(__flash_resolve(self, "erase", start_addr, len, FLASH_SECTOR_SIZE, true, &offset));

    try_fail(__begin_op(self));
    self->current_op.dest_addr = start_addr;
    self->current_op.len = len;
    self->current_op.partition = start_addr.partition;
    self->current_op.partition_action = STORAGE_PARTITION_ACTION_ERASE;
    try(__handle_op(self));

    rp2_flash_call_t call = {
        .offset = offset,
        .data = NULL,
        .len = len,
    };
    code_t result = __flash_exec(__flash_erase_locked, &call);

    if (!IS_FAILURE(result)) {
        const uint8_t *erased = (const uint8_t *)(XIP_BASE + offset);
        for (len_t i = 0; i < len; i++) {
            if (erased[i] != 0xFF) {
                result = error(CODE_IO_ERROR, "rp2 flash erase: verify failed at offset 0x%x", offset + i);
                break;
            }
        }
    }

    self->current_op.code = result;
    try(__end_op(self));

    // not a ?: of the two: len is unsigned and would turn a negative code into a huge length
    if (IS_FAILURE(result)) {
        return result;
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

    // the firmware image has to end inside the first partition. program and erase refuse to
    // touch the image either way (__flash_resolve), this just says so at boot.
    if (__flash_image_size() > partition_sizes[0]) {
        error(CODE_OUT_OF_BOUNDS, "rp2_flash_storage_device_init: firmware image (%u bytes) runs past partition %s (%u bytes)", 
            __flash_image_size(), partition_names[0], partition_sizes[0]);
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
