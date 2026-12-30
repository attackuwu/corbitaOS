#include <stddef.h>
#include <stdint.h>

#include "cmd.h"
#include "stdio.h"
#include "string.h"
#include "syscall.h"

static uint32_t parse_u32(const char **p, int base)
{
    uint32_t val = 0u;
    const char *s = *p;

    while (*s == ' ' || *s == '\t') {
        ++s;
    }
    if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
    }
    while (*s != '\0') {
        char c = *s;
        uint32_t d;
        if (c >= '0' && c <= '9') {
            d = (uint32_t)(c - '0');
        } else if (base == 16 && c >= 'a' && c <= 'f') {
            d = (uint32_t)(c - 'a' + 10);
        } else if (base == 16 && c >= 'A' && c <= 'F') {
            d = (uint32_t)(c - 'A' + 10);
        } else {
            break;
        }
        val = val * (uint32_t)base + d;
        ++s;
    }
    *p = s;
    return val;
}

static const char *virtio_name(uint16_t id)
{
    switch (id) {
    case 0x1000u: return "virtio-net (legacy)";
    case 0x1001u: return "virtio-blk (legacy)";
    case 0x1041u: return "virtio-net (modern 1.0)";
    case 0x1042u: return "virtio-blk (modern 1.0)";
    case 0x1050u: return "virtio-gpu (modern 1.0)";
    default:      return "virtio-other";
    }
}

void cmd_pci(void)
{
    sys_pci_dev devs[32];
    long n = syscall4(SYS_PCI_LIST, (long)(uintptr_t)devs, 32, 0, 0);
    long i;

    if (n <= 0) {
        printf("No PCI devices found.\n");
        return;
    }
    printf("BDF      VEN:DEV    CLS:SUB  CAP\n");
    for (i = 0; i < n; ++i) {
        printf("%02x:%02x.%u  %04x:%04x  %02x:%02x    0x%02x%s\n",
               devs[i].bus, devs[i].slot, devs[i].func,
               devs[i].vendor_id, devs[i].device_id,
               devs[i].class_code, devs[i].subclass,
               devs[i].cap_ptr,
               (devs[i].vendor_id == 0x1AF4u) ? "  [VirtIO]" : "");
    }
}

void cmd_virtio(void)
{
    sys_virtio_info info;
    uint32_t i;

    if (syscall4(SYS_VIRTIO_INFO, (long)(uintptr_t)&info, 0, 0, 0) != 0) {
        printf("VirtIO query failed.\n");
        return;
    }
    printf("VirtIO devices: %u\n", info.count);
    for (i = 0u; i < info.count; ++i) {
        printf("  %02x:%02x.%u  0x%04x  %s [%s]\n",
               info.devs[i].bus, info.devs[i].slot, info.devs[i].func,
               info.devs[i].device_id,
               virtio_name(info.devs[i].device_id),
               info.devs[i].is_modern ? "modern 1.0" : "legacy 0.9.5");
    }
    printf("virtio-blk: %s", info.blk_ready ? "ready" : "not active");
    if (info.blk_ready) {
        printf(" (%llu sectors, %llu MiB)",
               (unsigned long long)info.blk_capacity,
               (unsigned long long)(info.blk_capacity / 2048ULL));
    }
    printf("\n");
    printf("virtio-net: %s", info.net_ready ? "ready" : "not active");
    if (info.net_ready) {
        printf(" (MAC %02x:%02x:%02x:%02x:%02x:%02x, RX=q0 TX=q1)",
               info.net_mac[0], info.net_mac[1], info.net_mac[2],
               info.net_mac[3], info.net_mac[4], info.net_mac[5]);
    }
    printf("\n");
}

void cmd_mem(void)
{
    sys_mem_info m;

    if (syscall4(SYS_MEM_INFO, (long)(uintptr_t)&m, 0, 0, 0) != 0) {
        printf("Memory query failed.\n");
        return;
    }
    printf("Total : %llu MiB (%llu frames)\n",
           (unsigned long long)((m.total_frames * 4ULL) / 1024ULL),
           (unsigned long long)m.total_frames);
    printf("Used  : %llu KiB (%llu frames)\n",
           (unsigned long long)(m.used_frames * 4ULL),
           (unsigned long long)m.used_frames);
    printf("Free  : %llu KiB (%llu frames)\n",
           (unsigned long long)(m.free_frames * 4ULL),
           (unsigned long long)m.free_frames);
}

void cmd_lsblk(void)
{
    sys_mbr_data d;
    size_t i;
    const char *be = "none";

    if (syscall4(SYS_MBR_LIST, (long)(uintptr_t)&d, 0, 0, 0) != 0) {
        printf("lsblk failed.\n");
        return;
    }
    if (d.backend == 1u) {
        be = "virtio-blk";
    } else if (d.backend == 2u) {
        be = "ata-pio";
    }
    printf("Backend: %s, MBR: %s\n", be, d.mbr_valid ? "valid" : "none");
    if (!d.mbr_valid) {
        return;
    }
    printf("IDX  BOOT  TYPE  LBA_START   SECTORS     MiB\n");
    for (i = 0u; i < 4u; ++i) {
        if (d.parts[i].type == 0u) {
            continue;
        }
        printf("%zu    %s  0x%02x  %-10u  %-10u  %u\n",
               i,
               (d.parts[i].bootable == 0x80u) ? "yes " : "no  ",
               d.parts[i].type,
               d.parts[i].lba_start,
               d.parts[i].sector_count,
               d.parts[i].sector_count / 2048u);
    }
}

void cmd_part(const char *arg)
{
    const char *p = arg;
    uint32_t idx, type, lba, secs;

    if (arg == NULL || *arg == '\0') {
        printf("Usage: part <0-3> <type_hex> <lba_start> <sectors>\n");
        printf("Example: part 0 0x0C 2048 65536\n");
        return;
    }
    idx = parse_u32(&p, 10);
    type = parse_u32(&p, 16);
    lba = parse_u32(&p, 10);
    secs = parse_u32(&p, 10);
    if (syscall4(SYS_MBR_SET, (long)idx, (long)type, (long)lba, (long)secs) == 0) {
        printf("Updated MBR partition %u (type=0x%02x, lba=%u, sectors=%u)\n",
               idx, type, lba, secs);
    } else {
        printf("Failed to update MBR partition.\n");
    }
}

void cmd_mkfs(const char *arg)
{
    const char *p = arg;
    int is_fat32;
    uint32_t lba, secs;
    char label[16];
    size_t i = 0u;

    if (arg == NULL || *arg == '\0') {
        printf("Usage: mkfs <fat16|fat32> <lba_start> <sectors> [label]\n");
        return;
    }
    if (str_starts_with(p, "fat32 ")) {
        is_fat32 = 1;
        p += 6;
    } else if (str_starts_with(p, "fat16 ")) {
        is_fat32 = 0;
        p += 6;
    } else {
        printf("Usage: mkfs <fat16|fat32> <lba_start> <sectors> [label]\n");
        return;
    }
    lba = parse_u32(&p, 10);
    secs = parse_u32(&p, 10);
    while (*p == ' ' || *p == '\t') {
        ++p;
    }
    while (*p != '\0' && i + 1u < sizeof(label)) {
        label[i++] = *p++;
    }
    label[i] = '\0';

    if (syscall4(SYS_MKFS, is_fat32 ? 1 : 0, (long)lba, (long)secs,
                 (long)(uintptr_t)(i > 0u ? label : NULL)) == 0) {
        printf("Formatted %s at LBA %u (%u sectors).\n",
               is_fat32 ? "FAT32" : "FAT16", lba, secs);
    } else {
        printf("mkfs failed (need >= 4096 sectors and writable block device).\n");
    }
}
