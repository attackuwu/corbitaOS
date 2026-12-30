#include "cmd.h"
#include "fs.h"
#include "stdio.h"

void cmd_fsinfo(void)
{
    sys_fsinfo fs;

    if (fs_info(&fs) != 0 || !fs.mounted) {
        printf("No FAT32/FAT16 filesystem mounted.\n");
        return;
    }
    printf("FS     : %s (IDE 0x%x %s)\n",
           fs.is_fat32 ? "FAT32" : "FAT16",
           (unsigned int)fs.ata_io, fs.ata_slave ? "slave" : "master");
    printf("Part   : LBA %u (%u sectors)\n",
           (unsigned int)fs.part_lba, (unsigned int)fs.total_sectors);
    printf("Cluster: %u sectors (%u bytes)\n",
           (unsigned int)fs.sectors_per_cluster,
           (unsigned int)(fs.sectors_per_cluster * 512u));
    printf("FAT    : LBA %u (x%u, %u sec each)\n",
           (unsigned int)fs.fat_lba, (unsigned int)fs.fat_count,
           (unsigned int)fs.fat_size);
    printf("Data   : LBA %u\n", (unsigned int)fs.first_data_lba);
}
