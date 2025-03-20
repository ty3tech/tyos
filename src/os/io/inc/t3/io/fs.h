#pragma once


#include "t3/core.h"
#include "t3/io/storage.h"
#include <stdio.h>



#if OS_CAPS(IO_FS)

typedef void * fsp_t;

typedef struct {
    storage_device_t *storage;
    uint16_t name_max;
    uint16_t file_max;
    uint16_t attr_max;
    uint16_t inline_max;
} fs_config_t;

typedef struct {
    storage_device_t *storage;
    fsp_t root;
    fsp_t cwd;
    impl_t impl;
    code_t (*write_protect)(fsp_t range_start, fsp_t range_end, bool protect);
} fs_t;


code_t fs_init(fs_t *fs, fs_config_t *config);

#endif
