#pragma once


#include "t3/hal/core.h"
#include "t3/hal/fs.h"


typedef struct __storage_device storage_device_t;
typedef struct __storage_partition storage_partition_t;
typedef struct __storage_interface storage_interface_t;

typedef void *storage_ptr_t;

#ifndef CFG_IO_STORAGE_DEVICE_TYPE_NAMES
#define CFG_IO_STORAGE_DEVICE_TYPE_NAMES 1
#endif

#define __STORAGE_DEVICE_TYPE_LIST(_prefix, X) \
    X(_prefix, FLASH_NAND)                                                                \
    X(_prefix, FLASH_NOR)                                                                 \
    X(_prefix, SRAM)                                                                      \
    X(_prefix, EEPROM)                                                                    \
    X(_prefix, SDCARD)                                                                    \
    X(_prefix, USB)

typedef enum {
    __STORAGE_DEVICE_TYPE_LIST(STORAGE_DEVICE_TYPE, __ENUM_ENTRY)
} storage_device_type_t;

const char *storage_device_type_to_string(storage_device_type_t os_code);

// typedef enum {
//     STORAGE_DEVICE_TYPE_FLASH_NAND,
//     STORAGE_DEVICE_TYPE_FLASH_NOR,
//     STORAGE_DEVICE_TYPE_SRAM,
//     STORAGE_DEVICE_TYPE_EEPROM,
//     STORAGE_DEVICE_TYPE_SDCARD,
//     STORAGE_DEVICE_TYPE_USB,
// } storage_device_type_t;



typedef enum {
    STORAGE_SEGMENT_TYPE_DEVICE,
    STORAGE_SEGMENT_TYPE_BLOCK,
    STORAGE_SEGMENT_TYPE_SECTOR,
    STORAGE_SEGMENT_TYPE_PAGE,
    STORAGE_SEGMENT_TYPE_BYTE,
    STORAGE_SEGMENT_TYPE_COUNT,
} storage_segment_unit_t;

typedef enum {
    STORAGE_PARTITION_ACTION_NOP = 0,
    STORAGE_PARTITION_ACTION_READ = 1,
    STORAGE_PARTITION_ACTION_WRITE = 2,
    STORAGE_PARTITION_ACTION_ERASE = 4,
    STORAGE_PARTITION_ACTION_EXECUTE = 8,
    STORAGE_PARTITION_ACTION_SYNC = 16,
    STORAGE_PARTITION_ACTION_READWRITE = STORAGE_PARTITION_ACTION_READ | STORAGE_PARTITION_ACTION_WRITE,
} storage_partition_action_t;

typedef enum {
    STORAGE_PARTITION_FLAG_NONE = 0,
    // Indicates that the partition uses a flash swap mechanism for safe write operations.
    STORAGE_PARTITION_FLAG_FSWAP = 1,
} storage_partition_flags_t;

typedef enum {
    STORAGE_DEVICE_ACTION_NOP = 0,
    STORAGE_DEVICE_ACTION_SEEK = 1,
    STORAGE_DEVICE_ACTION_FORMAT = 2,
    STORAGE_DEVICE_ACTION_PARTITION = 4,
    STORAGE_DEVICE_ACTION_MOUNT = 8,
    STORAGE_DEVICE_ACTION_FLUSH = 16,
    STORAGE_DEVICE_ACTION_SYNC = 32,
} storage_device_action_t;

typedef enum {
    STORAGE_INTERFACE_PROTOCOL_UNKNOWN,
    STORAGE_INTERFACE_PROTOCOL_SPI,
    STORAGE_INTERFACE_PROTOCOL_QSPI,
    STORAGE_INTERFACE_PROTOCOL_I2C,
    STORAGE_INTERFACE_PROTOCOL_SDCARD,
    STORAGE_INTERFACE_PROTOCOL_USB,
} storage_interface_protocol_t;

typedef enum {
    STORAGE_ADDRESSING_ABSOLUTE,
    STORAGE_ADDRESSING_RELATIVE,
} storage_addressing_t;

typedef struct {
    // TODO: it would be nice to have a pointer to the device here, but takes extra space for every
    // instance and usually we have a pointer to the device handy
    // however, it allows for standalone functions to be called without needing to pass the device
    storage_device_t *device;
    storage_partition_t *partition;
    storage_addressing_t addressing;
    storage_ptr_t ptr;
} storage_addr_t;

typedef struct {
    storage_segment_unit_t unit;
    len_t size;
} storage_segment_size_t;

typedef struct {
    storage_device_t *device;
    storage_partition_t *partition;
    storage_addressing_t addressing;
    storage_ptr_t start;
    storage_ptr_t end;
} storage_bounds_t;

// The interface is the raw device. It does what the hardware does and nothing more:
// - read: any address, any length.
// - write: program `len` bytes as they are. no erase. address and len are multiples of the
//   min write unit. on flash this only clears bits. `src_addr` can point anywhere, the
//   driver copies it if the device can't read it during the operation.
// - erase: address and len are multiples of the min erase unit.
// - write and erase return only when the data is on the device, and return `len` or a
//   negative code_t. they must be safe to call while the other cores are running, or fail.
// - the addresses passed in are absolute and carry the partition (storage.c resolves and
//   bounds-checks them first). the driver still checks them against the device.
// - min_write_unit, min_erase_unit and max_erase_unit can be NULL: storage.c then uses one
//   page, one sector and one block for flash, and one byte for everything else.
// Erase-before-write for callers that want it is in storage_partition_write_at.
typedef struct __storage_interface {
    storage_device_t *device;
    impl_t impl;
    storage_interface_protocol_t protocol;
    storage_segment_size_t (*min_write_unit)(storage_interface_t *self);
    storage_segment_size_t (*min_erase_unit)(storage_interface_t *self);
    storage_segment_size_t (*max_erase_unit)(storage_interface_t *self);
    vlen_t (*read)(storage_interface_t *self, storage_ptr_t dst_addr, storage_addr_t src_addr, len_t len);
    vlen_t (*write)(storage_interface_t *self, storage_addr_t dst_addr, storage_ptr_t src_addr, len_t len);
    vlen_t (*erase)(storage_interface_t *self, storage_addr_t start_addr, len_t len);
    code_t (*sync)(storage_interface_t *self);
    void (*dispose)(storage_interface_t *self);
} storage_interface_t;


// TODO: we're using storage_block to basically represent a partition...
typedef struct __storage_partition {
    const char *name;
    slen_t index;
    storage_device_t *device;
    // TODO: should partition addressing be relative to the device or absolute? relative to device
    // feels more natural, but absolute is easier to work with.
    // or we could include a relative and absolute address?
    storage_bounds_t bounds;
    size_t size;
    storage_partition_action_t permissions;
    storage_partition_flags_t flags;
    struct __fs *fs;
} storage_partition_t;

typedef struct __storage_device {
    const char *name;
    id64_t id;
    inst_num_t inst_num;
    impl_t impl;
    storage_ptr_t base_addr;
    storage_bounds_t bounds;
    storage_device_action_t permissions;
    storage_interface_t *interface;
    storage_device_type_t device_type;
    slen_t partition_count;
    storage_partition_t *partitions;
    // smallest erasable unit of the device
    storage_segment_unit_t primary_segment_unit;
    storage_segment_size_t segment_sizes[STORAGE_SEGMENT_TYPE_COUNT];
    // number of 'blocks' in the device
    mlen_t primary_segment_count;
    // mlen_t block_count;
    // // largest erasable unit of the device
    // len_t block_size; // TODO: can block sizes vary on a single device?
    // // smallest erasable unit of the device
    // mlen_t sector_size;
    // // largest programmable unit of the device
    // mlen_t page_size;
} storage_device_t;



extern code_t hal_storage_device_init(storage_device_t *storage, inst_num_t inst_num);
