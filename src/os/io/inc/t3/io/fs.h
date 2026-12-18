#pragma once


#include "t3/core.h"
#include "t3/io/storage.h"
#include "t3/containers/hashtable.h"
#if OS_CAPS(IO_LITTLEFS)
#include "littlefs/lfs.h"
#endif


#if OS_CAPS(IO_FS)

typedef void *fs_hnd_t;
typedef void *fs_addr_t;
typedef struct __fs fs_t;
typedef struct __fs_impl fs_impl_t;

typedef enum {
    FS_IMPL_NONE = 0,
#if OS_CAPS(IO_LITTLEFS)
    FS_IMPL_LITTLEFS = 1,
#endif
    FS_IMPL_FATFS = 2,
} fs_impl_type_t;

typedef enum {
    FS_FLAG_NONE = 0x00,
    FS_FLAG_READ = 0x01,
    FS_FLAG_WRITE = 0x02,
    FS_FLAG_APPEND = 0x04,
    FS_FLAG_CREATE = 0x08,
    FS_FLAG_TRUNCATE = 0x10,
} fs_flags_t;

typedef enum {
    FS_ATTR_NONE = 0x00,
    FS_ATTR_READ_ONLY = 0x01,
    FS_ATTR_HIDDEN = 0x02,
    FS_ATTR_SYSTEM = 0x04,
    FS_ATTR_VOLUME_ID = 0x08,
    FS_ATTR_DIRECTORY = 0x10,
    FS_ATTR_ARCHIVE = 0x20,
    FS_ATTR_LINK = 0x40,
} fs_attrs_t;

typedef struct __fs_desc {
    fs_t *fs;
    const char *path;
    const char *name;
    fs_hnd_t hnd;
    len_t size;
    len_t offset;
    fs_attrs_t attrs;
    fs_flags_t flags;
    impl_t impl;
} fs_desc_t;

// longest name of one file or directory, without the terminator
#define FS_NAME_MAX 255

// one entry of a directory, or what fs_stat_path knows about a path
typedef struct {
    char name[FS_NAME_MAX + 1];
    // size in bytes, 0 for a directory
    len_t size;
    // FS_ATTR_DIRECTORY for a directory
    fs_attrs_t attrs;
} fs_dir_entry_t;

typedef struct __fs_impl {
    fs_t *fs;
    impl_t impl;
    code_t (*format)(fs_impl_t *self);
    bool (*is_formatted)(fs_impl_t *self);
    code_t (*mount)(fs_impl_t *self);
    code_t (*open)(fs_impl_t *self, const char *path, fs_flags_t open_mode, fs_desc_t *out_file);
    code_t (*close)(fs_impl_t *self, fs_hnd_t file);
    // read and write return the number of bytes, or a negative code_t
    vlen_t (*read)(fs_impl_t *self, fs_hnd_t file, void *buf, len_t file_offset, len_t size);
    vlen_t (*write)(fs_impl_t *self, fs_hnd_t file, const void *buf, len_t file_offset, len_t size);
    // removes a file or an empty directory that is not open
    code_t (*remove)(fs_impl_t *self, const char *path);
    // next entry of an open directory. CODE_NO_DATA at the end.
    code_t (*read_dir)(fs_impl_t *self, fs_hnd_t dir, fs_dir_entry_t *out_entry);
    code_t (*stat_path)(fs_impl_t *self, const char *path, fs_dir_entry_t *out_entry);
    code_t (*stat)(fs_impl_t *self, fs_hnd_t file, fs_desc_t *out_file);
    code_t (*move)(fs_impl_t *self, fs_hnd_t hnd, const char *new_path);
    code_t (*mkdir)(fs_impl_t *self, const char *path, bool recursive);
    code_t (*seek)(fs_impl_t *self, fs_hnd_t file, long offset, int whence);
    code_t (*tell)(fs_impl_t *self, fs_hnd_t file, long *offset);
    code_t (*flush)(fs_impl_t *self, fs_hnd_t file);
    code_t (*unmount)(fs_impl_t *self);
    void (*dispose)(fs_impl_t *self);
} fs_impl_t;

typedef struct {
    storage_partition_t *partition;
    impl_t impl;
    impl_t impl_cfg;
    uint16_t name_max;
    uint16_t file_max;
    uint16_t attr_max;
    uint16_t inline_max;
} fs_config_t;

#define FS_CONFIG_DEFAULT \
    .partition = NULL, \
    .impl = NULL, \
    .impl_cfg = NULL, \
    .name_max = 255, \
    .file_max = 255, \
    .attr_max = 255, \
    .inline_max = 255
#define FS_CONFIG(...) CONFIG(fs_config_t, FS_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))

typedef struct __fs {
    storage_partition_t *partition;
    fs_impl_type_t impl_type;
    fs_hnd_t root;
    fs_hnd_t cwd;
    fs_impl_t impl;
    hashtable_t tbl;
    bool is_mounted;
    bool is_formatted;
    code_t (*write_protect)(fs_hnd_t range_start, fs_hnd_t range_end, bool protect);
} fs_t;


code_t fs_init(fs_t *fs, fs_config_t *config);
code_t fs_format(fs_t *fs);
code_t fs_mount(fs_t *fs);
code_t fs_unmount(fs_t *fs);
bool fs_is_dir(fs_desc_t *file);
fs_desc_t *fs_get_root_dir(fs_t *fs);
code_t fs_stat(fs_t *fs, fs_hnd_t hnd, fs_desc_t *out_file);
/**
 * Open a file or a directory of a mounted file system. `(*out_file)->hnd` is the handle
 * for the calls below. With FS_FLAG_CREATE a file that does not exist is created.
 */
code_t fs_open(fs_t *fs, const char *path, fs_flags_t open_mode, fs_desc_t **out_file);
/**
 * Close a handle. Data written to a file is only safely on the device after the close.
 */
code_t fs_close(fs_t *fs, fs_hnd_t file);
/**
 * Read up to `size` bytes at `file_offset`.
 * @return the number of bytes read (less than `size` at the end of the file, 0 at or past
 *         the end), or a negative code_t
 */
vlen_t fs_read(fs_t *fs, fs_hnd_t file, void *buf, len_t file_offset, len_t size);
/**
 * Write `size` bytes at `file_offset`. The file grows as needed. A file opened with
 * FS_FLAG_APPEND always writes at its end and ignores `file_offset`.
 * @return the number of bytes written, or a negative code_t
 */
vlen_t fs_write(fs_t *fs, fs_hnd_t file, const void *buf, len_t file_offset, len_t size);
/**
 * Close an open file or directory and remove it. The handle is gone afterwards, also
 * when the remove fails.
 */
code_t fs_remove(fs_t *fs, fs_hnd_t file);
/**
 * Remove a file or an empty directory that is not open.
 * @return CODE_NOT_FOUND if there is no such path, CODE_INVALID_OPERATION if it is a
 *         directory that is not empty
 */
code_t fs_remove_path(fs_t *fs, const char *path);
/**
 * Name, size and type of what is at `path`, without opening it. Logs nothing when the
 * path does not exist.
 * @return CODE_NOT_FOUND if there is no such path
 */
code_t fs_stat_path(fs_t *fs, const char *path, fs_dir_entry_t *out_entry);
/**
 * Read the next entry of a directory opened with fs_open. The entries "." and ".." are
 * part of the list if the file system has them (littlefs does).
 * @return CODE_SUCCESS with an entry, CODE_NO_DATA (not a failure) at the end
 */
code_t fs_read_dir(fs_t *fs, fs_hnd_t dir, fs_dir_entry_t *out_entry);
code_t fs_move(fs_t *fs, fs_hnd_t hnd, const char *new_path);
/**
 * Create a directory. With `recursive` the missing directories above it are created too,
 * and a directory that already exists is not an error.
 * @return CODE_DUPLICATE if the path exists (without `recursive`), CODE_NOT_FOUND if a
 *         directory above it is missing (without `recursive`)
 *
 * All paths of this api are absolute ("/a/b"). A current directory is a matter of the
 * caller, see tsh_resolve_path for the one of a tsh session.
 */
code_t fs_mkdir(fs_t *fs, const char *path, bool recursive);
void fs_dispose(fs_t *fs);


#if OS_CAPS(IO_LITTLEFS)
/**
 * Create a new LittleFS configuration structure based on the provided filesystem configuration.
 */
struct lfs_config *lfs_config_create(fs_config_t *fs_cfg);
/**
 * Initialize the LittleFS configuration structure based on the provided filesystem configuration.
 */
code_t lfs_config_init(struct lfs_config *lfs_cfg, fs_config_t *fs_cfg);
/**
 * Initialize LittleFS for the given filesystem instance using the provided configuration.
 */
code_t fs_init_littlefs(fs_t *self, fs_config_t *fs_cfg);
#endif


__decl_initializer__(fs);

#endif
