#include "t3/modules/tsh/fs.h"



static code_t __fs_lsblk_cmd_parse(cli_cmd_t *cmd, impl_t impl) {
    fs_cmd_lsblk_t *self = (fs_cmd_lsblk_t *)impl;
    self->cmd = cmd;

    return CODE_SUCCESS;
}

// NAME        MAJ:MIN RM   SIZE RO TYPE MOUNTPOINTS
// loop0         7:0    0  14,9M  1 loop /snap/canonical-livepatch/425
// loop1         7:1    0  14,9M  1 loop /snap/canonical-livepatch/428
// sda           8:0    1     0B  0 disk 
// sdb           8:16   1     0B  0 disk 
// nvme0n1     259:0    0   1,8T  0 disk 
// ├─nvme0n1p1 259:1    0 488,3G  0 part /
// ├─nvme0n1p2 259:2    0   1,3T  0 part /home
// ├─nvme0n1p3 259:3    0  62,5G  0 part 
// └─nvme0n1p4 259:4    0   500M  0 part /boot/efi
// nvme1n1     259:5    0 232,9G  0 disk 
// ├─nvme1n1p1 259:6    0    16M  0 part 
// ├─nvme1n1p2 259:7    0   232G  0 part 
// └─nvme1n1p3 259:8    0   888M  0 part 

#define LSBLK_CELL_LEN 32
#define LSBLK_COL_COUNT 6


static code_t __fs_lsblk_cmd_invoke(impl_t impl) {
    fs_cmd_lsblk_t *self = (fs_cmd_lsblk_t *)impl;
    code_t result = CODE_SUCCESS;
    
    // one header row, then a row for each device and each of its partitions
    len_t row_count = 1;
    
    for (int i = 0; i < sys.board->storage_device_count; i++) {
        row_count++;
        row_count += sys.board->storage_devices[i].partition_count;
    }
    
    cli_table_t table;
    char data[row_count * LSBLK_COL_COUNT * LSBLK_CELL_LEN];
    try_fail(cli_table_init(&table, self->cmd->cli, row_count, LSBLK_COL_COUNT, LSBLK_CELL_LEN, data));
    // next table row to fill
    slen_t row = 0;

    ansi_style_t *style = ansi_style_take();
    if (style == NULL) {
        result = error(CODE_COLLECTION_EMPTY, "Failed to take ANSI style from pool");
        goto cleanup;
    }

    ansi_style_set(style, ANSI_STYLE_BOLD, NULL, NULL);
    
    try_cleanup(cli_table_row_parse(&table, row++, style, '\t', "NAME\tADDR\tSIZE\tPERM\tTYPE\tMOUNT"));

    // cli_write(self->cmd->cli->writer, true, true, "NAME\t\tADDR\t\tSIZE\t\tPERM\t\tTYPE\t\tMOUNT");

    for (int i = 0; i < sys.board->storage_device_count; i++) {
        storage_device_t *dev = &sys.board->storage_devices[i];
        // print or process the storage device information here
        size_t dev_size = 0;
        for (int ip = 0; ip < dev->partition_count; ip++) {
            storage_partition_t *part = &dev->partitions[ip];
            dev_size += part->size;
        }

        ansi_style_reset(style);

        const char *perm = bin(&dev->permissions, 6, CFG_SYS_BYTE_ORDER, CFG_SYS_BIT_ORDER);
        try_cleanup(cli_table_row_parsef(&table, row++, style, '\t', "%s\t0x%x\t%i\t%s\t%s\t%s", dev->name, dev->base_addr, dev_size, perm, storage_device_type_to_string(dev->device_type), "/"));
        // cli_write(self->cmd->cli->writer, true, true, "%s\t\t0x%x\t%i\t\t%s\t%s\t%s", dev->name, dev->base_addr, dev_size, perm, storage_device_type_to_string(dev->device_type), "/");

        for (int ip = 0; ip < dev->partition_count; ip++) {
            storage_partition_t *part = &dev->partitions[ip];
            // print or process the partition information here
            perm = bin(&part->permissions, 4, CFG_SYS_BYTE_ORDER, CFG_SYS_BIT_ORDER);

            // storage_addr_t start_addr = storage_bounds_start_addr(&part->bounds);
            // if (start_addr.addressing == STORAGE_ADDRESSING_ABSOLUTE) {
            //     rel_start_addr = storage_addr_to_rel(&start_addr);
            // } else {
            //     rel_start_addr = start_addr.ptr;
            // }
            ansi_style_reset(style);

            try_cleanup(cli_table_row_parsef(&table, row++, style, '\t', "|-%s\t0x%x\t%i\t%s\tpart\t%s", part->name, part->bounds.start, part->size, perm, "/"));

            // if (ip == dev->partition_count - 1) {
            //     try_cleanup(cli_table_row_parsef(&table, row++, style, '\t', "└─%s\t0x%x\t%i\t%s\tpart\t%s", part->name, part->bounds.start, part->size, perm, "/"));
            // } else {
            //     try_cleanup(cli_table_row_parsef(&table, row++, style, '\t', "├─%s\t0x%x\t%i\t%s\tpart\t%s", part->name, part->bounds.start , part->size, perm, "/"));
            // }
        }
    }

    try_cleanup(cli_table_print(&table, &CLI_TABLE_PRINT_CONFIG(
        .header_style = &CLI_TABLE_STYLE_ASCII(),
    )));

cleanup:
    if (style != NULL) {
        ansi_style_dispose(style);
    }
    cli_table_dispose(&table);

    return result;
}

const cli_cmd_info_t fs_lsblk_cmd_info = {
    .name = "lsblk",
    .description = "List block devices",
    .usage = "lsblk",
    .help = "List all available block devices.",
    .impl_size = sizeof(fs_cmd_lsblk_t),
    .arg_count = 0,
    .args = {
    },
    .parse_cmd = __fs_lsblk_cmd_parse,
    .invoke_cmd = __fs_lsblk_cmd_invoke,
};
