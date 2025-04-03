#pragma once


#include "t3/hal/core.h"

typedef struct __storage_device storage_device_t;
typedef struct __storage_interface storage_interface_t;

typedef enum {
    STORAGE_DEVICE_TYPE_FLASH_NAND,
    STORAGE_DEVICE_TYPE_FLASH_NOR,
    STORAGE_DEVICE_TYPE_SRAM,
    STORAGE_DEVICE_TYPE_EEPROM,
    STORAGE_DEVICE_TYPE_SDCARD,
    STORAGE_DEVICE_TYPE_USB,
} storage_device_type_t;

typedef enum {
    STORAGE_ACTION_NOP = 0,
    STORAGE_ACTION_READ = 1,
    STORAGE_ACTION_WRITE = 2,
    STORAGE_ACTION_SEEK = 4,
    STORAGE_ACTION_ERASE = 8,
    STORAGE_ACTION_FLUSH = 16,
    STORAGE_ACTION_SYNC = 32,
} storage_action_t;

typedef enum {
    STORAGE_INTERFACE_PROTOCOL_SPI,
    STORAGE_INTERFACE_PROTOCOL_QSPI,
    STORAGE_INTERFACE_PROTOCOL_I2C,
    STORAGE_INTERFACE_PROTOCOL_SDCARD,
    STORAGE_INTERFACE_PROTOCOL_USB,
} storage_interface_protocol_t;

typedef struct __storage_interface {
    storage_device_t *device;
    impl_t impl;
    storage_interface_protocol_t protocol;
    len_t (*read)(storage_interface_t *self, ptr_t dst_addr, ptr_t src_addr, len_t len);
    len_t (*write)(storage_interface_t *self, ptr_t dst_addr, ptr_t src_addr, len_t len);
    code_t (*erase)(storage_interface_t *self, ptr_t dst_addr, len_t len);
    code_t (*sync)(storage_interface_t *self);
    void (*dispose)(storage_interface_t *self);
} storage_interface_t;

// TODO: we're using storage_block to basically represent a partition...
typedef struct {
    const char *name;
    storage_device_t *device;
    ptr_t start_addr;
    size_t size;
} storage_partition_t;

typedef struct __storage_device {
    impl_t impl;
    id32_t id;
    storage_action_t available_actions;
    storage_interface_t interface;
    storage_device_type_t device_type;
    slen_t partition_count;
    storage_partition_t *partitions;
    mlen_t block_count;
    len_t block_size; // TODO: can block sizes vary on a single device? 
    mlen_t sector_size;
    mlen_t page_size;
    slen_t word_size;
} storage_device_t;



extern code_t hal_storage_device_init(storage_device_t *storage, inst_num_t inst_num);
