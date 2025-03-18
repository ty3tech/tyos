#include "t3/core/mem.h"
#include "t3/io/fs.h"
#include "t3/io/littlefs/lfs.h"



#if OS_CAPS(IO_FS)

static struct lfs_config __lfs_cfg;

// __initializer__(io_fs, 
//     __lfs_cfg.attr_max
// )

code_t fs_init(fs_t *self, fs_config_t *config) {
    self->storage = config->storage;
    self->impl = NULL;
    self->write_protect = NULL;
    self->root = NULL;
    self->cwd = NULL;
    return CODE_SUCCESS;
}




static code_t __translate_lfs_code(int lfs_code) {
    // enum lfs_error {
    //     LFS_ERR_OK          = 0,    // No error
    //     LFS_ERR_IO          = -5,   // Error during device operation
    //     LFS_ERR_CORRUPT     = -84,  // Corrupted
    //     LFS_ERR_NOENT       = -2,   // No directory entry
    //     LFS_ERR_EXIST       = -17,  // Entry already exists
    //     LFS_ERR_NOTDIR      = -20,  // Entry is not a dir
    //     LFS_ERR_ISDIR       = -21,  // Entry is a dir
    //     LFS_ERR_NOTEMPTY    = -39,  // Dir is not empty
    //     LFS_ERR_BADF        = -9,   // Bad file number
    //     LFS_ERR_FBIG        = -27,  // File too large
    //     LFS_ERR_INVAL       = -22,  // Invalid parameter
    //     LFS_ERR_NOSPC       = -28,  // No space left on device
    //     LFS_ERR_NOMEM       = -12,  // No more memory available
    //     LFS_ERR_NOATTR      = -61,  // No data/attr available
    //     LFS_ERR_NAMETOOLONG = -36,  // File name too long
    // };
    
    // TODO: can we translate more of these
    switch (lfs_code) {
        case LFS_ERR_OK:
            return CODE_SUCCESS;
        default:
            return CODE_ERROR;
    }
}

static int __translate_os_code(code_t os_code) {
    // enum lfs_error {
    //     LFS_ERR_OK          = 0,    // No error
    //     LFS_ERR_IO          = -5,   // Error during device operation
    //     LFS_ERR_CORRUPT     = -84,  // Corrupted
    //     LFS_ERR_NOENT       = -2,   // No directory entry
    //     LFS_ERR_EXIST       = -17,  // Entry already exists
    //     LFS_ERR_NOTDIR      = -20,  // Entry is not a dir
    //     LFS_ERR_ISDIR       = -21,  // Entry is a dir
    //     LFS_ERR_NOTEMPTY    = -39,  // Dir is not empty
    //     LFS_ERR_BADF        = -9,   // Bad file number
    //     LFS_ERR_FBIG        = -27,  // File too large
    //     LFS_ERR_INVAL       = -22,  // Invalid parameter
    //     LFS_ERR_NOSPC       = -28,  // No space left on device
    //     LFS_ERR_NOMEM       = -12,  // No more memory available
    //     LFS_ERR_NOATTR      = -61,  // No data/attr available
    //     LFS_ERR_NAMETOOLONG = -36,  // File name too long
    // };
    
    // TODO: can we translate more of these
    switch (os_code) {
        case CODE_SUCCESS:
            return LFS_ERR_OK;
        case CODE_NOT_FOUND:
            return LFS_ERR_NOENT;
        default:
            return LFS_ERR_IO;
    }
}

static int __lfs_read(const struct lfs_config *cfg, lfs_block_t block_addr,
    lfs_off_t block_offset, void *buffer, lfs_size_t size) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_read: fs is NULL"));
    }
    
    storage_block_t *block;
    if_not_try(storage_device_get_block(fs->storage, (ptr_t)block_addr, block_offset, &block)) {
        return __translate_os_code(_os_code);
    }
    
    if (block != NULL) {
        return storage_block_read(block, buffer, block_offset, size);
    } else {
        return __translate_os_code(error(CODE_NOT_FOUND, "__lfs_read: failed to find block at addr: %p, offset: %d", block_addr, block_offset));
    }
}

static int __lfs_prog(const struct lfs_config *cfg, lfs_block_t block_addr,
    lfs_off_t block_offset, const void *buffer, lfs_size_t size) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_prog: fs is NULL"));
    }
    
    storage_block_t *block;
    if_not_try(storage_device_get_block(fs->storage, (ptr_t)block_addr, block_offset, &block)) {
        return __translate_os_code(_os_code);
    }

    if (block != NULL) {
        return storage_block_write(block, block_offset, (ptr_t)buffer, size);
    } else {
        return __translate_os_code(error(CODE_NOT_FOUND, "__lfs_read: failed to find block at addr: %p, offset: %d", block_addr, block_offset));
    }
}

static int __lfs_erase(const struct lfs_config *cfg, lfs_block_t block_addr) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_erase: fs is NULL"));
    }

    storage_block_t *block;
    if_not_try(storage_device_get_block_at(fs->storage, (ptr_t)block_addr, &block)) {
        return __translate_os_code(_os_code);
    }

    if (block != NULL) {
        return storage_block_erase(block);
    } else {
        return __translate_os_code(error(CODE_NOT_FOUND, "__lfs_read: failed to find block at addr: %p", block_addr));
    }
}

// If your storage caches writes, make sure that the provided `sync` function
// flushes all the data to memory and ensures that the next read fetches the data
// from memory, otherwise data integrity can not be guaranteed. If the `write`
// function does not perform caching, and therefore each `read` or `write` call
// hits the memory, the `sync` function can simply return 0.
static int __lfs_sync(const struct lfs_config *cfg) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_erase: fs is NULL"));
    }

    // TODO: implement sync if caching is enabled
    return 0;
}

code_t fs_init_littlefs(fs_t *self, fs_config_t *config) {
    try_fail(fs_init(self, config));

    lfs_t *lfs = mem->alloc0(sizeof(lfs_t));
    if (lfs == NULL) {
        return CODE_ALLOC_FAIL;
    }

    struct lfs_config *lfs_cfg = mem->alloc0(sizeof(struct lfs_config));
    if (lfs == NULL) {
        mem->free(lfs);
        return CODE_ALLOC_FAIL;
    }

    lfs_cfg->context = self;

    lfs_cfg->attr_max = config->attr_max;
    lfs_cfg->block_count = self->storage->block_count;
    lfs_cfg->block_size = self->storage->block_size;
    lfs_cfg->cache_size = self->storage->page_size;
    lfs_cfg->file_max = config->file_max;
    lfs_cfg->inline_max = config->inline_max;
    lfs_cfg->name_max = config->name_max;

    lfs_cfg->read = __lfs_read;
    lfs_cfg->prog = __lfs_prog;
    lfs_cfg->erase = __lfs_erase;
    lfs_cfg->sync = __lfs_sync;

    self->impl = lfs;
    code_t result = __translate_lfs_code(lfs_mount(lfs, lfs_cfg));

    if (FAILURE) {
        mem->free(lfs_cfg);
        mem->free(lfs);
    }

    return result;
}

#endif