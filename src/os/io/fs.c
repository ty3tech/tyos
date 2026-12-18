#include "t3/core/mem.h"
#include "t3/math.h"
#include "t3/str.h"
#include "t3/containers/hashtable.h"
#include "t3/containers/pool.h"
#include "t3/io/fs.h"
#include "littlefs/lfs.h"
#include "t3/io/board.h"


#if OS_CAPS(IO_FS)


static struct lfs_config __lfs_cfg;
static pool_t __fs_desc_pool;

static void __fs_desc_reset(fs_desc_t *desc) {
    if (desc->path != NULL) {
        mem->free((void *)desc->path);
        desc->path = NULL;
    }
    if (desc->name != NULL) {
        mem->free((void *)desc->name);
        desc->name = NULL;
    }
    desc->fs = NULL;
    desc->hnd = NULL;
    desc->size = 0;
    desc->offset = 0;
    desc->attrs = FS_ATTR_NONE;
    desc->flags = 0;
    desc->impl = NULL;
    desc->flags = FS_FLAG_NONE;
    pool_return(&__fs_desc_pool, desc);
}

void fs_impl_init(fs_impl_t *self, fs_t *fs) {
    self->fs = fs;
    self->impl = NULL;
    self->open = NULL;
    self->close = NULL;
    self->read = NULL;
    self->write = NULL;
    self->seek = NULL;
    self->tell = NULL;
    self->flush = NULL;
    self->remove = NULL;
    self->read_dir = NULL;
    self->stat_path = NULL;
    self->stat = NULL;
    self->move = NULL;
    self->mkdir = NULL;
    self->mount = NULL;
    self->unmount = NULL;
}

code_t fs_init(fs_t *self, fs_config_t *config) {
    validate(self != NULL);
    validate(config != NULL);
    validate(config->partition != NULL);

    self->is_mounted = false;
    self->is_formatted = false;
    self->partition = config->partition;
    self->write_protect = NULL;
    self->root = self->partition->bounds.start;
    if (self->impl.fs != self) {
        if (self->impl.fs == NULL) {
            self->impl.fs = self;
        } else {
            warn("fs_init: fs->impl.fs is not NULL (%x), setting it to self", self->impl.fs);
            self->impl.fs = self;
        }
    }
    self->cwd = NULL;
    fs_impl_init(&self->impl, self);
    hashtable_config_t hash_cfg = HASHTABLE_CONFIG();
    debug_name_set(&hash_cfg, "fs_tbl");
    hash_cfg.key_type = HASHTABLE_KEY_PTR;
    hashtable_init(&self->tbl, &hash_cfg);
    return CODE_SUCCESS;
}

code_t fs_format(fs_t *fs) {
    validate(fs != NULL);
    code_t result = fs->impl.format(&fs->impl);
    if (result == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(result, "fs_format: failed to format filesystem");
    }
}

code_t fs_mount(fs_t *fs) {
    validate_seq(
        fs != NULL,
        !fs->is_mounted);

    code_t result = fs->impl.mount(&fs->impl);
    if (result == CODE_SUCCESS) {
        fs->is_mounted = true;
        fs->cwd = fs->root;
        return CODE_SUCCESS;
    } else {
        fs->is_mounted = false;
        return error(result, "fs_mount: failed to mount filesystem");
    }
}

code_t fs_unmount(fs_t *fs) {
    validate(fs != NULL);
    validate(fs->is_mounted == true);
    validate(fs->impl.unmount != NULL);

    code_t result = fs->impl.unmount(&fs->impl);
    if (result == CODE_SUCCESS) {
        iterator_t itr;
        if_try(hashtable_get_iterator(&fs->tbl, &itr, ITERATOR_TARGET_ITEM_VALUE, ITERATOR_TARGET_CONTAINER_ITEM, ITERATOR_DIR_FORWARD)) {
            while (iterator_next(&itr)) {
                fs_desc_t *desc = (fs_desc_t *)itr.current;
                __fs_desc_reset(desc);
            }
        }
        hashtable_clear(&fs->tbl, false);
        fs->root = NULL;
        fs->cwd = NULL;
        fs->is_mounted = false;
        return CODE_SUCCESS;
    } else {
        return error(result, "fs_unmount: failed to unmount filesystem");
    }
}

fs_desc_t *fs_get_root_dir(fs_t *fs) {
    if_not_validate_seq(
        fs != NULL,
        fs->partition != NULL,
        fs->impl.impl != NULL) {
        error(CODE_NULL_REF, "fs_get_root_dir: fs is not initialized");
        return NULL;   
    }

    // TODO: can we safely return this pointer? it should be to something that already
    // lives in the heap...
    fs_desc_t *root;
    if (fs->root != NULL) {
        if_try(fs_stat(fs, fs->root, root)) {
            return root;
        } else {
            // TODO: what to do here? do we need to return the root dir to the pool?
            error(CODE_INVALID_STATE, "fs_get_root_dir: fs->root is set but failed to stat");
            pool_return(&__fs_desc_pool, fs->root);
            fs->root = NULL;
        }
    }

    // fs->storage->blocks[0].start_addr
    if_not_try(fs_open(fs, "/", FS_FLAG_READ, &root)) {
        error(CODE_INVALID_PATH, "fs_get_root_dir: failed to open root dir");
        return NULL;
    }

    if (fs->root == NULL) {
        fs->root = root->hnd;
    } else if (fs->root != root->hnd) {
        error(CODE_INVALID_STATE, "fs_get_root_dir: fs->root is not the same as the opened root dir");
        pool_return(&__fs_desc_pool, fs->root);
        fs->root = root;
    }

    return fs->root;
}

bool fs_is_dir(fs_desc_t *file) {
    return has_flags(file->attrs, FS_ATTR_DIRECTORY);
}

bool fs_is_open(fs_t *fs, fs_hnd_t hnd) {
    fs_desc_t *file = hashtable_get(&fs->tbl, hnd);
    if (file != NULL) {
        return true;
    } else {
        return false;
    }
}

const char *fs_get_path(fs_t *fs, fs_hnd_t hnd) {
    fs_desc_t *file = hashtable_get(&fs->tbl, hnd);
    if (file != NULL) {
        return file->path;
    } else {
        return NULL;
    }
}

const char *fs_get_hnd(fs_t *fs, const char *path) {
    // TODO: implement
    return NULL;
}

code_t fs_stat(fs_t *fs, fs_hnd_t hnd, fs_desc_t *out_file) {
    validate(fs != NULL);
    validate(hnd != NULL);
    validate(out_file != NULL);

    out_file = hashtable_get(&fs->tbl, hnd);
    if (out_file != NULL) {
        return CODE_SUCCESS;
    } else {
        // TODO: should we attempt to open the file here?
        return error(CODE_NOT_FOUND, "fs_stat: file hnd %x not found", hnd);
    }
}

code_t fs_open(fs_t *fs, const char *path, fs_flags_t open_mode, fs_desc_t **out_file) {
    validate(fs != NULL);
    validate(path != NULL);
    validate(out_file != NULL);

    if (!fs->is_mounted) {
        return error(CODE_INVALID_STATE, "fs_open: file system is not mounted");
    }

    fs_desc_t *file = pool_take(&__fs_desc_pool);
    if (file == NULL) {
        return error(CODE_ALLOC_FAIL, "fs_open: failed to allocate file descriptor");
    }

    file->fs = fs;

    code_t result = fs->impl.open(&fs->impl, path, open_mode, file);
    if (result == CODE_SUCCESS) {
        hashtable_insert(&fs->tbl, file->hnd, file);
        *out_file = file;
        return CODE_SUCCESS;
    } else {
        pool_return(&__fs_desc_pool, file);
        return error(result, "fs_open: faile to open file %s", path);
    }
}

code_t fs_close(fs_t *fs, fs_hnd_t hnd) {
    validate(fs != NULL);
    validate(hnd != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, hnd);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_close: file hnd %x not found", hnd);
    }

    code_t result = fs->impl.close(&fs->impl, hnd);
    if (result == CODE_SUCCESS) {
        if_try(hashtable_delete(&fs->tbl, hnd)) {
            mem->free((void *)desc->path);
            desc->path = NULL;
            mem->free((void *)desc->name);
            desc->name = NULL;
            desc->hnd = NULL;
            desc->size = 0;
            desc->offset = 0;
            desc->fs = NULL;
            desc->impl = NULL;
            desc->attrs = FS_ATTR_NONE;
            desc->flags = 0;
            pool_return(&__fs_desc_pool, desc);
        } else {
            return error(CODE_NOT_FOUND, "__lfs_impl_close: failed to find file in table");
        }
    } else {
        return error(result, "__lfs_impl_close: failed to close file hnd: %x", hnd);
    }
    return CODE_SUCCESS;
}

vlen_t fs_read(fs_t *fs, fs_hnd_t file, void *buf, len_t file_offset, len_t size) {
    validate(fs != NULL);
    validate(file != NULL);
    validate(buf != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, file);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_read: file hnd %x not found", file);
    }

    vlen_t result = fs->impl.read(&fs->impl, file, buf, file_offset, size);
    if (result < 0) {
        return error((code_t)result, "fs_read: failed to read file hnd: %x", file);
    }
    return result;
}

vlen_t fs_write(fs_t *fs, fs_hnd_t file, const void *buf, len_t file_offset, len_t size) {
    validate(fs != NULL);
    validate(file != NULL);
    validate(buf != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, file);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_write: file hnd %x not found", file);
    }

    vlen_t result = fs->impl.write(&fs->impl, file, buf, file_offset, size);
    if (result < 0) {
        return error((code_t)result, "fs_write: failed to write file hnd: %x", file);
    }
    return result;
}

code_t fs_remove(fs_t *fs, fs_hnd_t file) {
    validate(fs != NULL);
    validate(file != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, file);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_remove: file hnd %x not found", file);
    }

    // the path is needed after the close, which frees it with the descriptor
    char *path = (char *)strlclone(desc->path, FS_NAME_MAX);
    if (path == NULL) {
        return error(CODE_ALLOC_FAIL, "fs_remove: failed to copy the path");
    }

    // a file is closed before it is removed: the file system must not be left with an
    // open handle on something that is gone
    code_t result = try(fs_close(fs, file));
    if (!FAILURE) {
        result = fs_remove_path(fs, path);
    }
    mem->free(path);
    return result;
}

code_t fs_remove_path(fs_t *fs, const char *path) {
    validate(fs != NULL);
    validate(path != NULL);
    validate(fs->impl.remove != NULL);

    if (!fs->is_mounted) {
        return error(CODE_INVALID_STATE, "fs_remove_path: file system is not mounted");
    }

    code_t result = fs->impl.remove(&fs->impl, path);
    if (FAILURE) {
        return error(result, "fs_remove_path: failed to remove %s", path);
    }
    return CODE_SUCCESS;
}

code_t fs_stat_path(fs_t *fs, const char *path, fs_dir_entry_t *out_entry) {
    validate(fs != NULL);
    validate(path != NULL);
    validate(out_entry != NULL);
    validate(fs->impl.stat_path != NULL);

    if (!fs->is_mounted) {
        return error(CODE_INVALID_STATE, "fs_stat_path: file system is not mounted");
    }

    // asking whether a path exists is normal use, so not found is not logged as an error
    code_t result = fs->impl.stat_path(&fs->impl, path, out_entry);
    if (FAILURE && result != CODE_NOT_FOUND) {
        return error(result, "fs_stat_path: failed to stat %s", path);
    }
    return result;
}

code_t fs_read_dir(fs_t *fs, fs_hnd_t dir, fs_dir_entry_t *out_entry) {
    validate(fs != NULL);
    validate(dir != NULL);
    validate(out_entry != NULL);
    validate(fs->impl.read_dir != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, dir);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_read_dir: hnd %x not found", dir);
    }
    if (!fs_is_dir(desc)) {
        return error(CODE_INVALID_TYPE, "fs_read_dir: %s is not a directory", desc->path);
    }

    code_t result = fs->impl.read_dir(&fs->impl, dir, out_entry);
    if (FAILURE) {
        return error(result, "fs_read_dir: failed to read %s", desc->path);
    }
    return result;
}

code_t fs_move(fs_t *fs, fs_hnd_t hnd, const char *new_path) {
    validate(fs != NULL);
    validate(hnd != NULL);
    validate(new_path != NULL);

    fs_desc_t *desc = hashtable_get(&fs->tbl, hnd);
    if (desc == NULL) {
        return error(CODE_NOT_FOUND, "fs_move: file hnd %x not found", hnd);
    }

    code_t result = fs->impl.move(&fs->impl, hnd, new_path);
    if (result == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(result, "fs_move: failed to move file hnd: %x", hnd);
    }
}

code_t fs_mkdir(fs_t *fs, const char *path, bool recursive) {
    validate(fs != NULL);
    validate(path != NULL);

    if (!fs->is_mounted) {
        return error(CODE_INVALID_STATE, "fs_mkdir: file system is not mounted");
    }

    code_t result = fs->impl.mkdir(&fs->impl, path, recursive);
    if (result == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(result, "fs_mkdir: failed to create directory %s", path);
    }
}

void fs_dispose(fs_t *fs) {
    if (fs != NULL) {
        if (fs->partition != NULL) {
            // TODO: any cleanup needed here?
            // storage_device_put_block(fs->storage, fs->root);
        }

        if (fs->impl.dispose != NULL) {
            fs->impl.dispose(&fs->impl);
        }
        
        fs_impl_init(&fs->impl, NULL);
        
        // hashtable_clear(&fs->tbl, true);
        hashtable_dispose(&fs->tbl, true);
        fs->partition = NULL;
        fs->root = NULL;
        fs->cwd = NULL;
        fs->write_protect = NULL;
    }
}




#if OS_CAPS(IO_LITTLEFS)

#define LFS_STORAGE_ADDRESSING STORAGE_ADDRESSING_RELATIVE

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
        case LFS_ERR_CORRUPT:
            return CODE_CORRUPT;
        case LFS_ERR_IO:
            return CODE_IO_ERROR;
        case LFS_ERR_NOENT:
            return CODE_NOT_FOUND;
        case LFS_ERR_NOMEM:
            return CODE_ALLOC_FAIL;
        case LFS_ERR_NAMETOOLONG:
            return CODE_INVALID_PATH;
        case LFS_ERR_EXIST:
            return CODE_DUPLICATE;
        case LFS_ERR_NOTEMPTY:
            // a directory that still has entries can't be removed
            return CODE_INVALID_OPERATION;
        case LFS_ERR_NOTDIR:
            // a part of the path that has to be a directory is a file
            return CODE_INVALID_TYPE;
        case LFS_ERR_ISDIR:
            return CODE_INVALID_TARGET;
        case LFS_ERR_NOSPC:
            return CODE_OVERFLOW;
        default:
            // every lfs error is negative. a positive value is a count, not an error.
            return lfs_code < 0 ? CODE_ERROR : CODE_SUCCESS;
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

static int __lfs_read(const struct lfs_config *cfg, lfs_block_t block_index,
    lfs_off_t block_offset, void *buffer, lfs_size_t size) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_read: fs is NULL"));
    }
    
    storage_ptr_t block_addr = (storage_ptr_t)((block_index * fs->partition->device->segment_sizes[fs->partition->device->primary_segment_unit].size) + block_offset);
    storage_addr_t addr = storage_partition_addr(fs->partition, LFS_STORAGE_ADDRESSING, (storage_ptr_t)block_addr);

    if_not_try(storage_partition_validate_addr(fs->partition, &addr, 0, size)) {
        return __translate_os_code(error(_os_code, "__lfs_read: failed to verify segment addr: %p, offset: %d, size: %d", block_addr, block_offset, size));
    }
    
    vlen_t read = storage_partition_read_from(fs->partition, buffer, addr, size);
    if (read < 0) {
        return __translate_os_code(error((code_t)read, "__lfs_read: failed to read %d bytes from addr: %p, offset: %d", size, block_addr, block_offset));
    } else if (read != size) {
        return __translate_os_code(error(CODE_IO_ERROR, "__lfs_read: requested read %d bytes from addr: %p, offset: %d but only read %d bytes", size, block_addr, block_offset, read));
    }
    return LFS_ERR_OK;
}

static int __lfs_prog(const struct lfs_config *cfg, lfs_block_t block_index,
    lfs_off_t block_offset, const void *buffer, lfs_size_t size) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_prog: fs is NULL"));
    }
    
    storage_ptr_t block_addr = (storage_ptr_t)((block_index * fs->partition->device->segment_sizes[fs->partition->device->primary_segment_unit].size) + block_offset);
    storage_addr_t addr = storage_partition_addr(fs->partition, LFS_STORAGE_ADDRESSING, (storage_ptr_t)block_addr);

    if_not_try(storage_partition_validate_addr(fs->partition, &addr, 0, size)) {
        return __translate_os_code(error(_os_code, "__lfs_read: failed to verify sector addr: %p, offset: %d, size: %d", block_addr, block_offset, size));
    }

    // raw program: littlefs has already erased the block and keeps track of what is free
    // in it. storage_partition_write_at would erase and rewrite the whole block here.
    vlen_t wrote = storage_partition_program(fs->partition, addr, (ptr_t)buffer, size);
    if (wrote < 0) {
        return __translate_os_code(error((code_t)wrote, "__lfs_prog: failed to write %d bytes to addr: %p, offset: %d", size, block_addr, block_offset));
    } else if (wrote != size) {
        return __translate_os_code(error(CODE_IO_ERROR, "__lfs_prog: requested write %d bytes to addr: %p, offset: %d but only wrote %d bytes", size, block_addr, block_offset, wrote));
    }
    return LFS_ERR_OK;
}

static int __lfs_erase(const struct lfs_config *cfg, lfs_block_t block_index) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_erase: fs is NULL"));
    }

    storage_ptr_t block_addr = (storage_ptr_t)(block_index * fs->partition->device->segment_sizes[fs->partition->device->primary_segment_unit].size);
    storage_addr_t addr = storage_partition_addr(fs->partition, LFS_STORAGE_ADDRESSING, (storage_ptr_t)block_addr);
    len_t segment_size = fs->partition->device->segment_sizes[fs->partition->device->primary_segment_unit].size;

    if_not_try(storage_partition_validate_addr(fs->partition, &addr, 0, segment_size)) {
        return __translate_os_code(error(_os_code, "__lfs_erase: failed to verify sector addr: %p, size: %d", block_addr, segment_size));
    }

    vlen_t erased = storage_partition_erase(fs->partition, addr, segment_size);
    if (erased < 0) {
        return __translate_os_code(error((code_t)erased, "__lfs_erase: failed to erase sector addr: %p, size: %d", block_addr, segment_size));
    } else if (erased != segment_size) {
        return __translate_os_code(error(CODE_IO_ERROR, "__lfs_erase: requested erase %d bytes at addr: %p, but only erased %d bytes", segment_size, block_addr, erased));
    }
    return LFS_ERR_OK;
}

// If your storage caches writes, make sure that the provided `sync` function
// flushes all the data to memory and ensures that the next read fetches the data
// from memory, otherwise data integrity can not be guaranteed. If the `write`
// function does not perform caching, and therefore each `read` or `write` call
// hits the memory, the `sync` function can simply return 0.
static int __lfs_sync(const struct lfs_config *cfg) {
    fs_t *fs = (fs_t *)cfg->context;
    if (fs == NULL) {
        return __translate_os_code(error(CODE_NULL_REF, "__lfs_sync: fs is NULL"));
    }

    // TODO: implement sync if caching is enabled
    
    return LFS_ERR_OK;
}

#define lfs_try(_expr) try(__translate_lfs_code(_expr))
#define lfs_try_fail(_expr) try_fail(__translate_lfs_code(_expr))
#define lfs_if_try(_expr) if_try(__translate_lfs_code(_expr))
#define lfs_if_not_try(_expr) if_not_try(__translate_lfs_code(_expr))


bool __lfs_impl_is_formatted(fs_impl_t *self) {
    validate(self != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return false;
    }

    code_t result = __translate_lfs_code(lfs_mount(lfs, &__lfs_cfg));
    if (result == CODE_SUCCESS) {
        lfs_unmount(lfs);
        return true;
    } else {
        return false;
    }
}

code_t __lfs_impl_format(fs_impl_t *self) {
    validate(self != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_format: lfs is NULL");
    }

    // code_t result = __translate_lfs_code(lfs_mount(lfs, &__lfs_cfg));
    // if (result != CODE_SUCCESS) {
    //     return error(result, "__lfs_impl_format: failed to mount filesystem");
    // }
    

    const struct lfs_config *cfg = lfs->cfg;
    if (cfg == NULL) {
        const struct lfs_config tmp = {0};
        cfg = &tmp;
        warn("__lfs_impl_format: lfs->cfg is NULL, using default config which is likely incorrect");
    }
    code_t result = __translate_lfs_code(lfs_format(lfs, cfg));
    if (result != CODE_SUCCESS) {
        return error(result, "__lfs_impl_format: failed to format filesystem");
    }

    return CODE_SUCCESS;
}

static code_t __lfs_impl_open(fs_impl_t *self, const char *path, fs_flags_t mode, fs_desc_t *out_file) {
    validate(self != NULL);
    validate(path != NULL);
    validate(out_file != NULL);
    
    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_open: lfs is NULL");
    }

    struct lfs_info info;
    int lfs_code = lfs_stat(lfs, path, &info);
    const char *name = info.name;

    if (lfs_code == LFS_ERR_NOENT && (mode & FS_FLAG_CREATE)) {
        // a file that does not exist yet and is about to be created
        info.type = LFS_TYPE_REG;
        info.size = 0;
        name = strrchr(path, '/');
        name = (name != NULL) ? name + 1 : path;
    } else if (lfs_code < 0) {
        return error(__translate_lfs_code(lfs_code), "__lfs_impl_open: %s: lfs_stat failed with %d", path, lfs_code);
    }

    if (info.type == LFS_TYPE_REG) {
        lfs_file_t *file = mem->alloc0(sizeof(lfs_file_t));
        if (file == NULL) {
            return error(CODE_ALLOC_FAIL, "__lfs_impl_open: failed to allocate file");
        }

        int flags = 0;
        if (mode & FS_FLAG_READ) {
            flags |= LFS_O_RDONLY;
        }
        if (mode & FS_FLAG_WRITE) {
            flags |= LFS_O_WRONLY;
        }
        if (flags == 0) {
            flags = LFS_O_RDONLY;
        }
        if (mode & FS_FLAG_APPEND) {
            flags |= LFS_O_APPEND;
        }
        if (mode & FS_FLAG_CREATE) {
            flags |= LFS_O_CREAT;
        }
        if (mode & FS_FLAG_TRUNCATE) {
            flags |= LFS_O_TRUNC;
        }

        lfs_code = lfs_file_open(lfs, file, path, flags);
        if (lfs_code < 0) {
            mem->free(file);
            return error(__translate_lfs_code(lfs_code), "__lfs_impl_open: failed to open file %s: %d", path, lfs_code);
        }

        // the handle is the address of the open lfs file: unique for as long as it is open
        out_file->hnd = file;
        out_file->path = strlclone(path, LFS_NAME_MAX);
        out_file->name = strlclone(name, LFS_NAME_MAX);
        out_file->size = lfs_file_size(lfs, file);
        out_file->flags = mode;
        out_file->offset = file->pos;
        out_file->fs = self->fs;
        out_file->impl = file;
        out_file->attrs = FS_ATTR_NONE;
    } else if (info.type == LFS_TYPE_DIR) {
        lfs_dir_t *dir = mem->alloc0(sizeof(lfs_dir_t));
        if (dir == NULL) {
            return error(CODE_ALLOC_FAIL, "__lfs_impl_open: failed to allocate dir");
        }
        lfs_code = lfs_dir_open(lfs, dir, path);
        if (lfs_code < 0) {
            mem->free(dir);
            return error(__translate_lfs_code(lfs_code), "__lfs_impl_open: failed to open directory %s: %d", path, lfs_code);
        }

        out_file->hnd = dir;
        out_file->path = strlclone(path, LFS_NAME_MAX);
        out_file->name = strlclone(name, LFS_NAME_MAX);
        out_file->size = info.size;
        out_file->impl = dir;
        out_file->flags = mode;
        out_file->offset = dir->pos;
        out_file->fs = self->fs;
        out_file->attrs = FS_ATTR_DIRECTORY;
    } else {
        return error(CODE_UNSUPPORTED, "__lfs_impl_open: %s has unknown type %d", path, info.type);
    }
    return CODE_SUCCESS;
}

/**
 * the open lfs file behind a handle, or NULL if the handle is not an open regular file
 */
static lfs_file_t *__lfs_get_file(fs_impl_t *self, fs_hnd_t hnd, fs_desc_t **out_desc) {
    fs_desc_t *desc = hashtable_get(&self->fs->tbl, hnd);
    if (out_desc != NULL) {
        *out_desc = desc;
    }
    if (desc == NULL || desc->fs != self->fs || desc->impl == NULL || fs_is_dir(desc)) {
        return NULL;
    }
    return (lfs_file_t *)desc->impl;
}

static code_t __lfs_impl_close(fs_impl_t *self, fs_hnd_t file) {
    validate(self != NULL);
    validate(file != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_close: lfs is NULL");
    }

    fs_desc_t *desc = hashtable_get(&self->fs->tbl, file);
    if (desc == NULL || desc->impl == NULL) {
        return error(CODE_NOT_FOUND, "__lfs_impl_close: hnd %x is not open", file);
    }

    // closing a file is what commits its data. lfs releases the file either way, so the
    // memory is freed even if the close reports an error.
    int lfs_code = fs_is_dir(desc) ? lfs_dir_close(lfs, (lfs_dir_t *)desc->impl) : lfs_file_close(lfs, (lfs_file_t *)desc->impl);
    mem->free(desc->impl);
    desc->impl = NULL;

    if (lfs_code < 0) {
        return error(__translate_lfs_code(lfs_code), "__lfs_impl_close: failed to close %s: %d", desc->path, lfs_code);
    }

    return CODE_SUCCESS;
}

vlen_t __lfs_impl_read(fs_impl_t *self, fs_hnd_t file, void *buf, len_t file_offset, len_t size) {
    validate(self != NULL);
    validate(file != NULL);
    validate(buf != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_read: lfs is NULL");
    }

    lfs_file_t *lfs_file = __lfs_get_file(self, file, NULL);
    if (lfs_file == NULL) {
        return error(CODE_NOT_FOUND, "__lfs_impl_read: hnd %x is not an open file", file);
    }

    lfs_soff_t lfs_code = lfs_file_seek(lfs, lfs_file, file_offset, LFS_SEEK_SET);
    if (lfs_code < 0) {
        return error(__translate_lfs_code(lfs_code), "__lfs_impl_read: failed to seek to %u: %d", file_offset, lfs_code);
    }

    // reads up to size bytes, less at the end of the file
    lfs_ssize_t read = lfs_file_read(lfs, lfs_file, buf, size);
    if (read < 0) {
        return error(__translate_lfs_code(read), "__lfs_impl_read: failed to read file: %d", read);
    }

    return read;
}

vlen_t __lfs_impl_write(fs_impl_t *self, fs_hnd_t file, const void *buf, len_t file_offset, len_t size) {
    validate(self != NULL);
    validate(file != NULL);
    validate(buf != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_write: lfs is NULL");
    }

    fs_desc_t *desc = NULL;
    lfs_file_t *lfs_file = __lfs_get_file(self, file, &desc);
    if (lfs_file == NULL) {
        return error(CODE_NOT_FOUND, "__lfs_impl_write: hnd %x is not an open file", file);
    }

    // a file opened for append always writes at its end, lfs takes care of that
    if (!(desc->flags & FS_FLAG_APPEND)) {
        lfs_soff_t lfs_code = lfs_file_seek(lfs, lfs_file, file_offset, LFS_SEEK_SET);
        if (lfs_code < 0) {
            return error(__translate_lfs_code(lfs_code), "__lfs_impl_write: failed to seek to %u: %d", file_offset, lfs_code);
        }
    }

    // the data reaches the storage device when the file is closed
    lfs_ssize_t written = lfs_file_write(lfs, lfs_file, buf, size);
    if (written < 0) {
        return error(__translate_lfs_code(written), "__lfs_impl_write: failed to write file: %d", written);
    }

    desc->size = lfs_file_size(lfs, lfs_file);

    return written;
}

static void __lfs_info_to_entry(const struct lfs_info *info, fs_dir_entry_t *out_entry) {
    strncpy(out_entry->name, info->name, FS_NAME_MAX);
    out_entry->name[FS_NAME_MAX] = '\0';
    out_entry->attrs = (info->type == LFS_TYPE_DIR) ? FS_ATTR_DIRECTORY : FS_ATTR_NONE;
    out_entry->size = (info->type == LFS_TYPE_DIR) ? 0 : info->size;
}

code_t __lfs_impl_mkdir(fs_impl_t *self, const char *path, bool recursive) {
    validate(self != NULL);
    validate(path != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_mkdir: lfs is NULL");
    }

    if (!recursive) {
        // not logged here: that a path exists is for the caller to judge
        return __translate_lfs_code(lfs_mkdir(lfs, path));
    }

    // create every directory on the way, shortest first: "/a", "/a/b", "/a/b/c"
    len_t len = strnlen(path, LFS_NAME_MAX * 4);
    char *partial = mem->alloc(len + 1);
    if (partial == NULL) {
        return error(CODE_ALLOC_FAIL, "__lfs_impl_mkdir: failed to allocate the path");
    }

    code_t result = CODE_SUCCESS;
    for (len_t i = 1; i <= len; i++) {
        if (path[i] != '/' && path[i] != '\0') {
            continue;
        }
        if (path[i - 1] == '/') {
            // "//" or a slash at the end
            continue;
        }
        memcpy(partial, path, i);
        partial[i] = '\0';

        int lfs_code = lfs_mkdir(lfs, partial);
        if (lfs_code < 0 && lfs_code != LFS_ERR_EXIST) {
            result = __translate_lfs_code(lfs_code);
            break;
        }
    }
    mem->free(partial);

    return result;
}

static code_t __lfs_impl_read_dir(fs_impl_t *self, fs_hnd_t hnd, fs_dir_entry_t *out_entry) {
    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_read_dir: lfs is NULL");
    }

    fs_desc_t *desc = hashtable_get(&self->fs->tbl, hnd);
    if (desc == NULL || desc->impl == NULL || !fs_is_dir(desc)) {
        return error(CODE_NOT_FOUND, "__lfs_impl_read_dir: hnd %x is not an open directory", hnd);
    }

    // 1: got an entry, 0: end of the directory, negative: error
    struct lfs_info info;
    int lfs_code = lfs_dir_read(lfs, (lfs_dir_t *)desc->impl, &info);
    if (lfs_code < 0) {
        return error(__translate_lfs_code(lfs_code), "__lfs_impl_read_dir: lfs_dir_read failed with %d", lfs_code);
    }
    if (lfs_code == 0) {
        return CODE_NO_DATA;
    }

    __lfs_info_to_entry(&info, out_entry);
    return CODE_SUCCESS;
}

static code_t __lfs_impl_stat_path(fs_impl_t *self, const char *path, fs_dir_entry_t *out_entry) {
    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_stat_path: lfs is NULL");
    }

    struct lfs_info info;
    int lfs_code = lfs_stat(lfs, path, &info);
    if (lfs_code < 0) {
        return __translate_lfs_code(lfs_code);
    }

    __lfs_info_to_entry(&info, out_entry);
    return CODE_SUCCESS;
}

code_t __lfs_impl_move(fs_impl_t *self, fs_hnd_t hnd, const char *new_path) {
    validate(self != NULL);
    validate(hnd != NULL);
    validate(new_path != NULL);

    fs_desc_t *file_desc = hashtable_get(&self->fs->tbl, hnd);
    validate(file_desc != NULL);
    validate(file_desc->fs == self->fs);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_rename: lfs is NULL");
    }

    code_t result = __translate_lfs_code(lfs_rename(lfs, file_desc->path, new_path));
    
    if (FAILURE) {
        return error(result, "__lfs_impl_rename: failed to rename file");
    }

    return CODE_SUCCESS;
}

code_t __lfs_impl_remove(fs_impl_t *self, const char *path) {
    validate(self != NULL);
    validate(path != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_remove: lfs is NULL");
    }

    // not logged here: not found and not empty are for the caller to judge
    return __translate_lfs_code(lfs_remove(lfs, path));
}

static code_t __lfs_impl_mount(fs_impl_t *self) {
    validate(self != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_mount: lfs is NULL");
    }

    const struct lfs_config *lfs_cfg = lfs->cfg;
    lfs->cfg = NULL;

    if (lfs_cfg == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_mount: lfs_cfg is NULL, did you call fs_init_littlefs?");
    }
    
    code_t result = __translate_lfs_code(lfs_mount(lfs, lfs_cfg));
    
    if (FAILURE) {
        return error(result, "__lfs_impl_mount: failed to mount filesystem");
    }

    return CODE_SUCCESS;
}

static code_t __lfs_impl_unmount(fs_impl_t *self) {
    validate(self != NULL);

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return error(CODE_NULL_REF, "__lfs_impl_unmount: lfs is NULL");
    }

    code_t result = __translate_lfs_code(lfs_unmount(lfs));
    
    if (FAILURE) {
        return error(result, "__lfs_impl_unmount: failed to unmount filesystem");
    }

    return CODE_SUCCESS;
}

static void __lfs_impl_dispose(fs_impl_t *self) {
    if (self == NULL) {
        return;
    }

    lfs_t *lfs = (lfs_t *)self->impl;
    if (lfs == NULL) {
        return;
    }

    // TODO: check if we need to unmount here
    if (self->fs->is_mounted) {
        try(__lfs_impl_unmount(self));
    }

    if (lfs->cfg != NULL) {
        mem->free((void *)lfs->cfg);
        lfs->cfg = NULL;
    }
    mem->free(lfs);
    self->impl = NULL;
    self->open = NULL;
    self->close = NULL;
    self->read = NULL;
    self->write = NULL;
    self->mkdir = NULL;
    self->move = NULL;
    self->remove = NULL;
    self->read_dir = NULL;
    self->stat_path = NULL;
    self->stat = NULL;
    self->seek = NULL;
    self->tell = NULL;
    self->flush = NULL;
    self->remove = NULL;
}

struct lfs_config *lfs_config_create(fs_config_t *fs_cfg) {
    struct lfs_config *lfs_cfg = mem->alloc0(sizeof(struct lfs_config));
    if (lfs_cfg == NULL) {
        return NULL;
    }
    if_not_try(lfs_config_init(lfs_cfg, fs_cfg)) {
        mem->free(lfs_cfg);
        return NULL;
    }
    return lfs_cfg;
}

code_t lfs_config_init(struct lfs_config *lfs_cfg, fs_config_t *fs_cfg) {
    validate_seq(
        lfs_cfg != NULL,
        fs_cfg != NULL,
        fs_cfg->partition != NULL,
        fs_cfg->partition->device != NULL);

    storage_device_t *device = fs_cfg->partition->device;
    
    lfs_cfg->attr_max = fs_cfg->attr_max;
    lfs_cfg->file_max = fs_cfg->file_max;
    lfs_cfg->inline_max = fs_cfg->inline_max;
    lfs_cfg->name_max = fs_cfg->name_max;
    lfs_cfg->context = fs_cfg;
    
    lfs_cfg->block_count = storage_partition_get_count(fs_cfg->partition, device->primary_segment_unit);
    lfs_cfg->block_size = device->segment_sizes[device->primary_segment_unit].size;
    lfs_cfg->cache_size = device->segment_sizes[STORAGE_SEGMENT_TYPE_PAGE].size;
    lfs_cfg->read_size = 16;
    // every prog call from littlefs is a multiple of prog_size at a multiple of prog_size,
    // which is what storage_partition_program needs
    lfs_cfg->prog_size = device->segment_sizes[STORAGE_SEGMENT_TYPE_PAGE].size;
    lfs_cfg->lookahead_size = 64;
    lfs_cfg->block_cycles = 500;

    lfs_cfg->read = __lfs_read;
    lfs_cfg->prog = __lfs_prog;
    lfs_cfg->erase = __lfs_erase;
    lfs_cfg->sync = __lfs_sync;

    fs_cfg->impl_cfg = lfs_cfg;

    return CODE_SUCCESS;
}

code_t fs_init_littlefs(fs_t *self, fs_config_t *fs_cfg) {
    validate(self != NULL);
    validate(fs_cfg != NULL);
    validate(fs_cfg->partition != NULL);

    struct lfs_config *lfs_cfg;
    if (fs_cfg->impl_cfg == NULL) {
        lfs_cfg = lfs_config_create(fs_cfg);
        if (lfs_cfg == NULL) {
            return CODE_ALLOC_FAIL;
        }
    } else {
        lfs_cfg = fs_cfg->impl_cfg;
        if (lfs_cfg->context != fs_cfg) {
            info("fs_init_littlefs: lfs_cfg context does not match fs_cfg, initializing it now");
            lfs_config_init(lfs_cfg, fs_cfg);
        }
    }

    try_fail(fs_init(self, fs_cfg));

    lfs_t *lfs = fs_cfg->impl;

    if (lfs == NULL) {
        lfs = mem->alloc0(sizeof(lfs_t));
        validate_alloc(lfs);
    }
    
    // struct lfs_config *lfs_cfg = mem->alloc0(sizeof(struct lfs_config));
    // if (lfs == NULL) {
    //     mem->free(lfs);
    //     return CODE_ALLOC_FAIL;
    // }

    lfs_cfg->context = self;

    // lfs_cfg->attr_max = config->attr_max;
    // lfs_cfg->block_count = self->storage->block_count;
    // lfs_cfg->block_size = self->storage->block_size;
    // lfs_cfg->cache_size = self->storage->page_size;
    // lfs_cfg->file_max = config->file_max;
    // lfs_cfg->inline_max = config->inline_max;
    // lfs_cfg->name_max = config->name_max;
    // lfs_cfg->read_size = 32;
    // lfs_cfg->prog_size = 32;
    // lfs_cfg->block_cycles = 500;

    // lfs_cfg->read = __lfs_read;
    // lfs_cfg->prog = __lfs_prog;
    // lfs_cfg->erase = __lfs_erase;
    // lfs_cfg->sync = __lfs_sync;

    self->impl.impl = lfs;
    self->impl.format = __lfs_impl_format;
    self->impl.open = __lfs_impl_open;
    self->impl.close = __lfs_impl_close;
    self->impl.read = __lfs_impl_read;
    self->impl.write = __lfs_impl_write;
    self->impl.mkdir = __lfs_impl_mkdir;
    self->impl.move = __lfs_impl_move;
    self->impl.remove = __lfs_impl_remove;
    self->impl.read_dir = __lfs_impl_read_dir;
    self->impl.stat_path = __lfs_impl_stat_path;
    self->impl.dispose = __lfs_impl_dispose;
    self->impl.mount = __lfs_impl_mount;
    self->impl.unmount = __lfs_impl_unmount;
    self->impl.is_formatted = __lfs_impl_is_formatted;

    // we are temporarily storing the config on the lfs struct so we can find it again
    lfs->cfg = lfs_cfg;

    return CODE_SUCCESS;
}

// used by the automount in __initialize_fs, with or without the fstab
static code_t __lfs_try_mount(storage_partition_t *part) {
    struct lfs_config *lfs_cfg = MALLOC0(sizeof(struct lfs_config));
    lfs_t *lfs = MALLOC0(sizeof(lfs_t));
    fs_config_t fs_cfg = FS_CONFIG(
        .partition = part,
    );
    try_fail(lfs_config_init(lfs_cfg, &fs_cfg));

    int result = lfs_mount(lfs, lfs_cfg);

    if (result < 0) {
        FREE(lfs_cfg);
        FREE(lfs);
        info("Failed to mount LittleFS on dev_id=%d, part_index=%d: %d", part->device->id, part->index, result);
        return CODE_UNHANDLED;
    } else {
        fs_t *fs = MALLOC0(sizeof(fs_t));
        fs_cfg.impl = lfs;
        if_not_try(fs_init_littlefs(fs, &fs_cfg)) {
            error(CODE_INIT_FAIL, "Failed to initialize LittleFS on dev_id=%d, part_index=%d", part->device->id, part->index);
            FREE(lfs_cfg);
            FREE(lfs);
            FREE(fs);

            return _os_code;
        } else {
            info("Successfully mounted LittleFS on dev_id=%d, part_index=%d", part->device->id, part->index);
        }
    }

    return CODE_SUCCESS;
}

#endif



#if CFG(IO_FS_FSTAB)

#define FSTAB_KEY "ZvDExY5CUMZR0vVovPSTjHwd1gsELZoMoowWHWLpLh1ApvKN6EeirF4gIPzGlxy"
#define FSTAB_VERSION 1

typedef struct {
    id64_t dev_id;
    slen_t part_index;
    fs_impl_type_t fs_type;
} fstab_entry_t;

typedef struct {
    id32_t version;
    // TODO: should fstab be required to live at a fixed location? i.e. dev0/part0?
    id64_t dev_id;
    slen_t part_index;
    slen_t entry_count;
    fstab_entry_t *entries;
    // TODO: created, modified, etc.?
} fstab_t;

static fstab_t __fstab = {0};
static bool __fstab_dirty = false;

#define __FSTAB_INITIALIZED (__fstab.version != 0)

#define __FSTAB_FIELDS_V1 version, dev_id, part_index, entry_count


#define __FSTAB_WRITE_FIELD(_field) \
    try_fail(storage_partition_write(part, offset, &__fstab._field, sizeof(__fstab._field))); \
    offset += sizeof(__fstab._field);

#define __FSTAB_READ_FIELD(_field) \
    try_fail(storage_partition_read(part, &__fstab._field,  offset, sizeof(__fstab._field))); \
    offset += sizeof(__fstab._field);

#define __FSTAB_READ_FIELDS(...) \
    CALL_MACRO_FOR_EACH(__FSTAB_READ_FIELD, __VA_ARGS__)

#define __FSTAB_WRITE_FIELDS(...) \
    CALL_MACRO_FOR_EACH(__FSTAB_WRITE_FIELD, __VA_ARGS__)

#define __FSTAB_FIELDS_ACT(_version, _action) \
    switch (_version) { \
        case 1: { _action(__FSTAB_FIELDS_V1); break; } \
        default: { error(CODE_UNSUPPORTED, "Unsupported fstab version: %d", _version); break; } \
    }

#define __FSTAB_READ(_version) __FSTAB_FIELDS_ACT(_version, __FSTAB_READ_FIELDS)

#define __FSTAB_WRITE(_version) __FSTAB_FIELDS_ACT(_version, __FSTAB_WRITE_FIELDS)


static code_t __fstab_init(fstab_t *self, storage_partition_t *part) {
    validate_not_null(self, part);
    
    if (__FSTAB_INITIALIZED) {
        return error(CODE_ALREADY_INITIALIZED, "__fstab_init: fstab already initialized");
    }

    // init always starts at the current fstab version so no need to maintain/reference history here?
    self->version = FSTAB_VERSION;
    self->dev_id = part->device->id;
    self->part_index = part->index;
    self->entry_count = 0;
    self->entries = NULL;

    __fstab_dirty = true;

    return CODE_SUCCESS;
}

static code_t __fstab_save(fstab_t *self, storage_partition_t *part, bool sync) {
    validate_not_null(self);

    if (!__FSTAB_INITIALIZED) {
        return error(CODE_UNINITIALIZED, "__fstab_save: fstab not initialized");
    }

    if (part == NULL) {
        storage_device_t *dev = board_get_storage_device(&BOARD_LOCAL, self->dev_id);
        if (dev == NULL) {
            return error(CODE_NOT_FOUND, "__fstab_save: storage device not found");
        }

        if (self->part_index >= dev->partition_count) {
            return error(CODE_INVALID_ARGS, "__fstab_save: invalid partition index: %d on dev_id=%d", self->part_index, self->dev_id);
        }

        part = &dev->partitions[self->part_index];

        if (part == NULL) {
            return error(CODE_NOT_FOUND, "__fstab_save: storage partition not found");
        }
    } else if (part->device->id != self->dev_id || part->index != self->part_index) {
        return error(CODE_INVALID_ARGS, "__fstab_save: partition does not match fstab device and part index");
    }

    if (!storage_partition_has_permission(part, STORAGE_PARTITION_ACTION_WRITE)) {
        return error(CODE_ACCESS_DENIED, "__fstab_save: storage partition does not have write permission");
    }

    if (!__fstab_dirty) {
        warn("__fstab_save: fstab not dirty, save may be redundant or out of sync...");
    }

    info("Saving fstab to storage partition: dev_id=%d, part_index=%d", self->dev_id, self->part_index);
    len_t offset = sizeof(FSTAB_KEY);
    __FSTAB_WRITE(__fstab.version);
    info("Fstab version: %d successfully written.", __fstab.version);

    __fstab_dirty = false;

    if (sync) {
        try(storage_partition_sync(part));
    }

    return CODE_SUCCESS;
}

static code_t __fstab_add_entry(fstab_t *self, storage_partition_t *part) {
    validate_not_null(self, part, part->fs);
    
    if (!__FSTAB_INITIALIZED) {
        return error(CODE_UNINITIALIZED, "__fstab_add_entry: fstab not initialized");
    }

    fstab_entry_t *new_entries = REALLOC0(__fstab.entries, sizeof(fstab_entry_t) * (__fstab.entry_count + 1));
    validate_alloc(new_entries);

    __fstab.entries = new_entries;
    __fstab.entries[__fstab.entry_count].dev_id = part->device->id;
    __fstab.entries[__fstab.entry_count].part_index = part->index;
    __fstab.entries[__fstab.entry_count].fs_type = part->fs->impl_type;
    __fstab.entry_count++;
    __fstab_dirty = true;

    return CODE_SUCCESS;
}

static code_t __fstab_load(fstab_t *self, storage_partition_t *part, len_t offset) {
    if (__fstab.version != 0) {
        return error(CODE_ALREADY_INITIALIZED, "__fstab_load: fstab already initialized");
    }

    if (!storage_partition_has_permission(part, STORAGE_PARTITION_ACTION_READ)) {
        return error(CODE_ACCESS_DENIED, "__fstab_load: storage partition does not have read permission");
    }

    try_fail(storage_partition_read(part, &__fstab.version,  offset, sizeof(__fstab.version)));

    if (__fstab.version < FSTAB_VERSION) {
        // TODO: upgrade path for older fstab versions
        __FSTAB_READ(__fstab.version);
    } else if (__fstab.version > FSTAB_VERSION) {
        return error(CODE_UNSUPPORTED, "__fstab_load: fstab version not supported: %d", __fstab.version);
    }

    if (self->dev_id != part->device->id || self->part_index != part->index) {
        // TODO: repair this here?
        // self->dev_id = part->device->id;
        // self->part_index = part->index;
        // __fstab_dirty = true;
        // save...
        return error(CODE_INVALID_ARGS, "__fstab_load: partition does not match fstab device and part index");
    }

    // TODO: upgrade path for fstab entries if needed
    try_fail(storage_partition_read(part, &__fstab.entries,  offset, sizeof(__fstab.entries) * __fstab.entry_count));

    int mounted = 0;
    int failed = 0;
    
    for (int i = 0; i < __fstab.entry_count; i++) {
        fstab_entry_t *entry = &__fstab.entries[i];
        if (entry->fs_type == FS_IMPL_NONE) {
            error(CODE_UNSUPPORTED, "Skipping entry with FS_IMPL_NONE on dev_id=%d, part_index=%d", part->device->id, part->index);
            failed++;
        }
#if OS_CAPS(IO_LITTLEFS)
        else if (entry->fs_type == FS_IMPL_LITTLEFS) {
            // Initialize LittleFS for this entry
            code_t result = __lfs_try_mount(part);

            if (result == CODE_SUCCESS) {
                debug("Successfully tried mount LittleFS on dev_id=%d, part_index=%d", part->device->id, part->index);
                mounted++;
            } else {
                // count any failure to mount as an error since it indicates the filesystem could not be used
                failed++;
                error(CODE_INIT_FAIL, "Failed to try mount LittleFS: %d on dev_id=%d, part_index=%d", result, part->device->id, part->index);
            }
        }
#endif
        else {
            warn("Skipping entry with unknown or unsupported FS type: %d on dev_id=%d, part_index=%d", entry->fs_type, part->device->id, part->index);
        }
    }
    
    if (failed > 0 && mounted == 0) {
        return error(CODE_INIT_FAIL, "Failed to mount any filesystems");
    } else if (mounted > 0 && failed > 0) {
        warn("Some filesystems failed to mount");
        return CODE_PARTIAL_SUCCESS;
    } else {
        if (mounted != __fstab.entry_count) {
            // this may happen if a file-system was previously supported, but is no longer available 
            // and still mounted on the partition...
            warn("Not all filesystems were mounted successfully or accounted for. Mounted: %d, Failed: %d, Total: %d", mounted, failed, __fstab.entry_count);
        } else {
            // even if nothing mounted, we consider it a success as long as there were no failures
            return CODE_SUCCESS;
        }
    }
}

#else
#define __FSTAB_INITIALIZED false
#endif

// TODO: WIP on "FSTAB", idea was a filesystem table that describes which filesystems should be 
// mounted on which partitions at boot time so we can automatically mount them during initialization
// instead of blindly detecting them. also paves the way for more advanced filesystem management features in the future,
// as well as a small "BIOS"-like layer for managing filesystem initialization and mounting at boot time,
// as well as entry point control (i.e. running startup code from a specific filesystem or partition at boot time)

void __initialize_fs(void *args) {
    pool_config_t pool_args = POOL_CONFIG();
    debug_name_set(&pool_args, "fs_desc_pool");
    pool_args.item_type.datatype = DATATYPE_OBJECT;
    pool_args.item_type.size_hint = sizeof(fs_desc_t);
    pool_args.item_init.prealloc = true;
    pool_args.init_capacity = 8;
    pool_args.auto_expand = true;
    pool_init(&__fs_desc_pool, &pool_args);

#if CFG(IO_FS_AUTOMOUNT)
    int fs_found = 0;

#if CFG(IO_FS_FSTAB)
    char buf[sizeof(FSTAB_KEY)] = {0};

    for (int id = 0; id < BOARD_LOCAL.storage_device_count; id++) {
        storage_device_t *store = &BOARD_LOCAL.storage_devices[id];

        for (int ip = 0; ip < store->partition_count; ip++) {
            storage_partition_t *part = &store->partitions[ip];

            if (storage_partition_has_permission(part, STORAGE_PARTITION_ACTION_READ)) {
                vlen_t read = storage_partition_read(part, buf, 0, sizeof(buf) - 1);

                if (strcmp(buf, FSTAB_KEY) == 0) {
                    // found fs table on partition
                    if (!__FSTAB_INITIALIZED) {
                        info("Initializing FSTAB with partition dev:%s, part:%s", store->name, part->name);
                        if (IS_FAILURE(__fstab_load(&__fstab, part, 0)) || !__FSTAB_INITIALIZED) {
                            error(CODE_INIT_FAIL, "Failed to initialize FSTAB with partition dev:%s, part:%s", store->name, part->name);
                            // TODO: should we remove the fstab key from the partition if initialization fails?
                            // otherwise it will remain marked as having an FSTAB_KEY even though initialization failed
                            // and prevent re-initialization attempts on this partition in the future, or other filesystems
                            if (storage_partition_has_permission(part, STORAGE_PARTITION_ACTION_ERASE)) {
                                try(storage_partition_erase(part, storage_partition_addr_rel(part, 0), sizeof(FSTAB_KEY)));
                            }
                        } else {
                            fs_found = __fstab.entry_count;
                        }
                    } else {
                        error(CODE_INIT_FAIL, "FSTAB already initialized, duplicate FSTAB_KEY found on dev:%s, part:%s", store->name, part->name);
                        // TODO: should we remove duplicate fstabs? how to determine the correct one to keep?
                        if (storage_partition_has_permission(part, STORAGE_PARTITION_ACTION_ERASE)) {
                            try(storage_partition_erase(part, storage_partition_addr_rel(part, 0), sizeof(FSTAB_KEY)));
                        }
                    }
                }
            }
        }
    }
#endif

    // if we find no fstab, it may be disabled so check partitions for various filesystem types
    // if fstab is initialized here, we should make sure we don't find any orphaned filesystems 
    // that are not tracked by the fstab, and add them or notify in some way...
#if OS_CAPS(IO_LITTLEFS)
    for (int id = 0; id < BOARD_LOCAL.storage_device_count; id++) {
        storage_device_t *store = &BOARD_LOCAL.storage_devices[id];

        for (int ip = 0; ip < store->partition_count; ip++) {
            storage_partition_t *part = &store->partitions[ip];

            code_t result = __lfs_try_mount(part);

            if (result == CODE_SUCCESS) {
                fs_found++;
            }
        }
    }
#endif

#if CFG(IO_FS_FSTAB)
    // if fstab is configured but not initialized, initialize it now with any detected filesystems
    // or empty if none are mounted, but still create the fstab structure to track future mounts
    // and stamp the FSTAB_KEY to mark the fstab as initialized
    if (!__FSTAB_INITIALIZED) {
        storage_partition_t *part = NULL;
        
        for (int id = 0; id < BOARD_LOCAL.storage_device_count; id++) {
            // find the first partition with read/write permission to use for initializing the fstab
                for (int ip = 0; ip < BOARD_LOCAL.storage_devices[id].partition_count; ip++) {
                if (storage_partition_has_permission(&BOARD_LOCAL.storage_devices[id].partitions[ip], STORAGE_PARTITION_ACTION_READWRITE)) {
                    part = &BOARD_LOCAL.storage_devices[id].partitions[ip];
                    break;
                }
            }

            if (part != NULL)
                break;
        }

        if (part == NULL) {
            error(CODE_INVALID_ACTION, "No suitable partition found for initializing FSTAB");
        } else {
            info("Initializing empty FSTAB on dev:%s, part:%s", part->device->name, part->name);

            try(__fstab_init(&__fstab, part));

            if (fs_found > 0) {
                for (int id = 0; id < BOARD_LOCAL.storage_device_count; id++) {
                    storage_device_t *store = &BOARD_LOCAL.storage_devices[id];

                    for (int ip = 0; ip < store->partition_count; ip++) {
                        storage_partition_t *part = &store->partitions[ip];

                        if (part->fs != NULL) {
                            try(__fstab_add_entry(&__fstab, part));
                        }
                    }
                }
            }

            if_try (__fstab_save(&__fstab, part, false)) {
                info("writing FSTAB key to dev:%s, part:%s", part->device->name, part->name);
                try(storage_partition_write(part, 0, FSTAB_KEY, sizeof(FSTAB_KEY)));
                try(storage_partition_sync(part));
            }
        }
    } else {
        for (int id = 0; id < BOARD_LOCAL.storage_device_count; id++) {
            storage_device_t *store = &BOARD_LOCAL.storage_devices[id];

            for (int ip = 0; ip < store->partition_count; ip++) {
                storage_partition_t *part = &store->partitions[ip];
                if (part->fs != NULL) {
                    // ensure the filesystem is accounted for in fstab
                    for (int ie = 0; ie < __fstab.entry_count; ie++) {
                        if (__fstab.entries[ie].part_index == part->index) {
                            break;
                        }
                        if (ie == __fstab.entry_count - 1) {
                            warn("Filesystem on dev:%s, part:%s not found in FSTAB!", part->device->name, part->name);
                            // TODO: automatically update FSTAB with new filesystem entry?
                            try(__fstab_add_entry(&__fstab, part));
                        }
                    }
                }
            }
        }
    }

    if (__fstab_dirty) {
        try(__fstab_save(&__fstab, NULL, true));
    }
#endif

#endif
}

STARTUP_TASK(__initialize_fs, SET_PRIORITY(PRIORITY_DEFAULT, -2), NULL);


#endif