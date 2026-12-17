#include "t3/modules/tsh/fs.h"
#include <string.h>


// Destructive self test of the raw storage calls (storage_partition_erase,
// storage_partition_program) and of storage_partition_write_at. It uses the last two erase
// units of a partition and overwrites them. See src/os/io/README.md, "Storage".

#define BLKTEST_MAGIC 0x74736574u // "test"

typedef struct {
    uint32_t magic;
    uint32_t run_count;
} blktest_marker_t;

// source data that lives in flash (.rodata): the driver can't read it while it programs
static const uint8_t __src_in_flash[] = "blktest: this string is in flash, not in ram";

#define __CHECK(_cond, _name, ...) \
    do { \
        if (_cond) { \
            cli_cmd_println(self->cmd, "PASS " _name, ##__VA_ARGS__); \
        } else { \
            cli_cmd_println(self->cmd, "FAIL " _name, ##__VA_ARGS__); \
            error(CODE_ERROR, "blktest: FAIL " _name, ##__VA_ARGS__); \
            failed++; \
        } \
    } while (0)

static bool __all(const uint8_t *buf, len_t start, len_t end, uint8_t value) {
    for (len_t i = start; i < end; i++) {
        if (buf[i] != value) {
            return false;
        }
    }
    return true;
}

static code_t __fs_blktest_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_blktest_t *self = (fs_cmd_blktest_t *)impl;
    self->cmd = cmd;

    cli_cmd_get_bool(cmd, "--force", "-f", &self->force, false);
    cli_cmd_get_int16(cmd, "--device", "-d", &self->storage_device_index, 0);
    cli_cmd_get_int16(cmd, "--partition", "-p", &self->partition_index, -1);

    if (self->storage_device_index < 0 || self->storage_device_index >= sys.board->storage_device_count) {
        return cli_cmd_fail(cmd, CODE_INVALID_PARAM, "no storage device %d. See lsblk.", self->storage_device_index);
    }
    return CODE_SUCCESS;
}

static code_t __fs_blktest_cmd_invoke(impl_t impl) {
    fs_cmd_blktest_t *self = (fs_cmd_blktest_t *)impl;
    storage_device_t *dev = &sys.board->storage_devices[self->storage_device_index];
    storage_partition_t *part = NULL;

    if (self->partition_index < 0) {
        // default: the first partition that can be written
        for (int i = 0; i < dev->partition_count; i++) {
            if (storage_partition_has_permission(&dev->partitions[i], STORAGE_PARTITION_ACTION_READWRITE | STORAGE_PARTITION_ACTION_ERASE)) {
                part = &dev->partitions[i];
                break;
            }
        }
        if (part == NULL) {
            return cli_cmd_fail(self->cmd, CODE_NOT_FOUND, "device %s has no partition that can be read, written and erased", dev->name);
        }
    } else if (self->partition_index < dev->partition_count) {
        part = &dev->partitions[self->partition_index];
    } else {
        return cli_cmd_fail(self->cmd, CODE_INVALID_PARAM, "no partition %d on device %s. See lsblk.", self->partition_index, dev->name);
    }

    storage_segment_size_t erase_unit = storage_interface_min_erase_unit(dev->interface);
    storage_segment_size_t write_unit = storage_interface_min_write_unit(dev->interface);
    len_t esize = dev->segment_sizes[erase_unit.unit].size * erase_unit.size;
    len_t psize = dev->segment_sizes[write_unit.unit].size * write_unit.size;

    if (esize < 4 * psize || psize < sizeof(__src_in_flash) || part->size < 2 * esize) {
        return cli_cmd_fail(self->cmd, CODE_UNSUPPORTED, "can't test this device: erase unit %u, write unit %u, partition size %u", esize, psize, part->size);
    }

    // the two erase units under test, as offsets from the start of the partition
    len_t u0 = part->size - (2 * esize);
    len_t u1 = part->size - esize;
    len_t marker_offset = part->size - psize;

    if (!self->force) {
        cli_cmd_println(self->cmd, "This overwrites the last %u bytes of %s/%s (offset 0x%x and up). Run it again with --force.", 2 * esize, dev->name, part->name, u0);
        return CODE_NO_CHANGE;
    }

    uint8_t *buf = MALLOC(esize);
    uint8_t *page = MALLOC(psize);
    if (buf == NULL || page == NULL) {
        if (buf != NULL) FREE(buf);
        if (page != NULL) FREE(page);
        return cli_cmd_fail(self->cmd, CODE_ALLOC_FAIL, "out of memory");
    }

    int failed = 0;
    vlen_t n;
#define __ADDR(_offset) storage_partition_addr_rel(part, (storage_ptr_t)(_offset))

    cli_cmd_println(self->cmd, "testing %s/%s, offsets 0x%x - 0x%x (erase unit %u, write unit %u)", dev->name, part->name, u0, part->size, esize, psize);

    // 0. marker left by the last run: shows that data survives a reset
    blktest_marker_t marker = {0};
    n = storage_partition_read(part, &marker, marker_offset, sizeof(marker));
    if (n == sizeof(marker) && marker.magic == BLKTEST_MAGIC) {
        cli_cmd_println(self->cmd, "found the marker of run %u", marker.run_count);
    } else {
        cli_cmd_println(self->cmd, "no marker of an earlier run");
        marker.run_count = 0;
    }

    // 1. erase
    n = storage_partition_erase(part, __ADDR(u0), 2 * esize);
    __CHECK(n == 2 * esize, "erase two units (%lli)", n);
    n = storage_partition_read(part, buf, u0, esize);
    __CHECK(n == esize && __all(buf, 0, esize, 0xFF), "first unit reads back erased");
    n = storage_partition_read(part, buf, u1, esize);
    __CHECK(n == esize && __all(buf, 0, esize, 0xFF), "second unit reads back erased");

    // 2. raw program of one page from ram
    for (len_t i = 0; i < psize; i++) {
        page[i] = (uint8_t)(i ^ 0xA5);
    }
    n = storage_partition_program(part, __ADDR(u0), page, psize);
    __CHECK(n == psize, "program page 0 from ram (%lli)", n);
    n = storage_partition_read(part, buf, u0, psize);
    __CHECK(n == psize && memcmp(buf, page, psize) == 0, "page 0 reads back");

    // 3. raw program of one page whose source is in flash. the page is read past the end of
    // the string, which is fine: whatever follows it in .rodata is what gets compared.
    n = storage_partition_program(part, __ADDR(u0 + psize), (ptr_t)__src_in_flash, psize);
    __CHECK(n == psize, "program page 1 from a source in flash (%lli)", n);
    n = storage_partition_read(part, buf, u0 + psize, psize);
    __CHECK(n == psize && memcmp(buf, __src_in_flash, sizeof(__src_in_flash)) == 0, "page 1 reads back");

    // 4. things that must fail. each of these logs an error, that is expected.
    // each of the refused calls logs an error. that is expected, so say so in the log.
    info("blktest: the next 4 errors are expected");
    memset(buf, 0xFF, psize);
    n = storage_partition_program(part, __ADDR(u0), buf, psize);
    __CHECK(n < 0, "program of 0xFF over a programmed page is caught by the verify (%lli)", n);
    n = storage_partition_program(part, __ADDR(u0 + (2 * psize) + 1), page, psize);
    __CHECK(n < 0, "program at an unaligned offset is refused (%lli)", n);
    n = storage_partition_program(part, __ADDR(u0 + (2 * psize)), page, psize - 1);
    __CHECK(n < 0, "program of an unaligned length is refused (%lli)", n);
    n = storage_partition_erase(part, __ADDR(u0), esize - 1);
    __CHECK(n < 0, "erase of an unaligned length is refused (%lli)", n);
    n = storage_partition_read(part, buf, u0, psize);
    __CHECK(n == psize && memcmp(buf, page, psize) == 0, "page 0 is unchanged after the refused calls");

    // 5. write_at inside page 1: needs an erase, everything around it must survive
    len_t w_offset = psize + 100;
    len_t w_len = 50;
    uint8_t data[64];
    memset(data, 0x33, sizeof(data));
    n = storage_partition_write_at(part, __ADDR(u0 + w_offset), data, w_len);
    __CHECK(n == w_len, "write_at of %u bytes at an odd offset (%lli)", w_len, n);
    n = storage_partition_read(part, buf, u0, esize);
    __CHECK(n == esize && memcmp(buf, page, psize) == 0, "write_at kept page 0");
    __CHECK(memcmp(buf + psize, __src_in_flash, sizeof(__src_in_flash)) == 0, "write_at kept the start of page 1");
    __CHECK(__all(buf, w_offset, w_offset + w_len, 0x33), "write_at data reads back");
    __CHECK(__all(buf, 2 * psize, esize, 0xFF), "write_at left the rest of the unit erased");

    // 6. write_at into an erased area (no erase needed), then the same data again (no change)
    memset(data, 0x0F, sizeof(data));
    n = storage_partition_write_at(part, __ADDR(u0 + (3 * psize) + 5), data, 10);
    __CHECK(n == 10, "write_at into an erased area (%lli)", n);
    n = storage_partition_write_at(part, __ADDR(u0 + (3 * psize) + 5), data, 10);
    __CHECK(n == 10, "write_at of the same data again (%lli)", n);
    n = storage_partition_read(part, buf, u0, esize);
    __CHECK(n == esize && __all(buf, (3 * psize) + 5, (3 * psize) + 15, 0x0F) && __all(buf, w_offset, w_offset + w_len, 0x33) && memcmp(buf, page, psize) == 0, 
        "both write_at ranges and page 0 read back");

    // 7. write_at across the boundary of two erase units
    memset(data, 0xC3, sizeof(data));
    n = storage_partition_write_at(part, __ADDR(u1 - 10), data, 20);
    __CHECK(n == 20, "write_at across two erase units (%lli)", n);
    n = storage_partition_read(part, buf, u1 - 10, 20);
    __CHECK(n == 20 && __all(buf, 0, 20, 0xC3), "data on both sides of the boundary reads back");
    n = storage_partition_read(part, buf, u0, psize);
    __CHECK(n == psize && memcmp(buf, page, psize) == 0, "page 0 still reads back");

    // 8. out of bounds
    info("blktest: the next error is expected");
    n = storage_partition_write_at(part, __ADDR(part->size - 4), data, 8);
    __CHECK(n < 0, "write_at past the end of the partition is refused (%lli)", n);

    // 9. leave a marker for the next run
    marker.magic = BLKTEST_MAGIC;
    marker.run_count++;
    n = storage_partition_write(part, marker_offset, &marker, sizeof(marker));
    __CHECK(n == sizeof(marker), "marker of run %u written (%lli). reset and run again to see it found.", marker.run_count, n);

#undef __ADDR
    FREE(buf);
    FREE(page);

    if (failed > 0) {
        return cli_cmd_fail(self->cmd, CODE_ERROR, "%d checks FAILED. See the log for details.", failed);
    }
    cli_cmd_println(self->cmd, "all checks passed");
    return CODE_SUCCESS;
}

const cli_cmd_info_t fs_blktest_cmd_info = {
    .name = "blktest",
    .description = "Destructive self test of raw storage erase, program and write",
    .usage = "blktest --force [--device <device_index>] [--partition <partition_index>]",
    .help = "Erases and overwrites the last two erase units of a partition to test erase, program and write_at. The default partition is the first writable one. Leaves a run counter in the last page, which the next run reports.",
    .impl_size = sizeof(fs_cmd_blktest_t),
    .arg_count = 3,
    .args = {
        CLI_ARG1("--device", false, .short_name = "-d", .datatype = DATATYPE_INT16, CLI_ARG_DEFAULT("0"), .description = "Storage device index"),
        CLI_ARG1("--partition", false, .short_name = "-p", .datatype = DATATYPE_INT16, .description = "Partition index, default is the first writable partition"),
        CLI_ARG_FLAG("--force", .short_name = "-f", .description = "Required: confirms that the end of the partition may be overwritten"),
    },
    .parse_cmd = __fs_blktest_cmd_parse,
    .invoke_cmd = __fs_blktest_cmd_invoke,
};
