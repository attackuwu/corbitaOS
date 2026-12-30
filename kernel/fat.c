#include "fat.h"
#include "ata.h"
#include "string.h"

static uint16_t rd_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t rd_le32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static FAT_FS g_fs;
static uint8_t g_sec_buf[512];
static uint8_t g_fat_buf[512];

static int fat_parse_bpb(const uint8_t *b, uint32_t lba_base)
{
    uint16_t bps = rd_le16(b + 11);
    uint8_t  spc = b[13];
    uint16_t res = rd_le16(b + 14);
    uint8_t  nf  = b[16];
    uint16_t rde = rd_le16(b + 17);
    uint16_t ts16 = rd_le16(b + 19);
    uint16_t spf16 = rd_le16(b + 22);
    uint32_t ts32 = rd_le32(b + 32);
    uint32_t spf32 = rd_le32(b + 36);
    uint32_t rootc = rd_le32(b + 44);
    uint32_t total;
    uint32_t fat_sz;
    uint32_t rds;

    if (b[510] != 0x55u || b[511] != 0xAAu) {
        return 0;
    }
    if (bps != 512u || spc == 0u || (spc & (spc - 1u)) != 0u || res == 0u || nf == 0u) {
        return 0;
    }

    total = (ts16 != 0u) ? (uint32_t)ts16 : ts32;
    fat_sz = (spf16 != 0u) ? (uint32_t)spf16 : spf32;
    if (total == 0u || fat_sz == 0u) {
        return 0;
    }

    rds = ((uint32_t)rde * 32u + 511u) / 512u;

    g_fs.mounted = 1;
    g_fs.part_lba = lba_base;
    g_fs.sectors_per_cluster = spc;
    g_fs.reserved_sectors = res;
    g_fs.fat_count = nf;
    g_fs.fat_size = fat_sz;
    g_fs.root_dir_entries = rde;
    g_fs.root_dir_sectors = rds;
    g_fs.total_sectors = total;
    g_fs.fat_lba = lba_base + res;
    g_fs.first_data_lba = lba_base + res + nf * fat_sz + rds;

    if (spf16 == 0u && rootc >= 2u) {
        g_fs.is_fat32 = 1;
        g_fs.root_cluster = rootc;
        g_fs.cwd_cluster = rootc;
    } else {
        g_fs.is_fat32 = 0;
        g_fs.root_cluster = 0u;
        g_fs.cwd_cluster = 0u;
    }
    g_fs.cwd_path[0] = '/';
    g_fs.cwd_path[1] = '\0';
    return 1;
}

static int fat_mount_on_dev(uint16_t base, uint8_t slave)
{
    static uint8_t mbr[512];
    size_t p;

    if (!ata_read_sector_dev(base, slave, 0u, mbr)) {
        return 0;
    }
    ata_set_device(base, slave);

    /* Проверка superfloppy по LBA 0 */
    if (fat_parse_bpb(mbr, 0u)) {
        return 1;
    }

    /* Проверка таблицы разделов MBR */
    if (mbr[510] == 0x55u && mbr[511] == 0xAAu) {
        for (p = 0; p < 4u; ++p) {
            const uint8_t *e = mbr + 446u + p * 16u;
            uint8_t ptype = e[4];
            uint32_t plba = rd_le32(e + 8);
            if (ptype == 0u || plba == 0u) {
                continue;
            }
            if (ata_read_sector_dev(base, slave, plba, g_sec_buf)) {
                if (fat_parse_bpb(g_sec_buf, plba)) {
                    return 1;
                }
            }
        }
    }
    ata_set_device(0u, 0u);
    return 0;
}

int fat_init(void)
{
    static const uint16_t bases[2] = { 0x1F0u, 0x170u };
    size_t b;
    uint8_t s;

    g_fs.mounted = 0;
    for (b = 0; b < 2u; ++b) {
        for (s = 0; s < 2u; ++s) {
            if (fat_mount_on_dev(bases[b], s)) {
                return 1;
            }
        }
    }
    return 0;
}

uint32_t fat_cluster_to_lba(uint32_t cluster)
{
    return g_fs.first_data_lba + (cluster - 2u) * g_fs.sectors_per_cluster;
}

uint32_t fat_next_cluster(uint32_t cluster)
{
    uint32_t fat_offset;
    uint32_t fat_sec;
    uint32_t ent_off;

    if (g_fs.is_fat32) {
        fat_offset = cluster * 4u;
        fat_sec = g_fs.fat_lba + (fat_offset / 512u);
        ent_off = fat_offset % 512u;
        if (!ata_read_sector(fat_sec, g_fat_buf)) {
            return 0x0FFFFFFFu;
        }
        return rd_le32(g_fat_buf + ent_off) & 0x0FFFFFFFu;
    } else {
        uint16_t val;
        fat_offset = cluster * 2u;
        fat_sec = g_fs.fat_lba + (fat_offset / 512u);
        ent_off = fat_offset % 512u;
        if (!ata_read_sector(fat_sec, g_fat_buf)) {
            return 0xFFFFu;
        }
        val = rd_le16(g_fat_buf + ent_off);
        return (val >= 0xFFF8u) ? 0x0FFFFFFFu : (uint32_t)val;
    }
}

static void fat_format_83(const uint8_t *raw, char out[13])
{
    size_t i;
    size_t pos = 0;
    size_t name_end = 8u;
    size_t ext_end = 11u;

    while (name_end > 0u && raw[name_end - 1u] == ' ') {
        --name_end;
    }
    while (ext_end > 8u && raw[ext_end - 1u] == ' ') {
        --ext_end;
    }
    for (i = 0; i < name_end; ++i) {
        out[pos++] = (char)raw[i];
    }
    if (ext_end > 8u) {
        out[pos++] = '.';
        for (i = 8u; i < ext_end; ++i) {
            out[pos++] = (char)raw[i];
        }
    }
    out[pos] = '\0';
}

int fat_iter_dir(uint32_t start_cluster, fat_dir_cb cb, void *ctx)
{
    uint32_t sec;
    uint32_t end_sec;
    uint32_t cluster;

    if (!g_fs.mounted) {
        return 0;
    }

    if (start_cluster == 0u && !g_fs.is_fat32) {
        sec = g_fs.fat_lba + g_fs.fat_count * g_fs.fat_size;
        end_sec = sec + g_fs.root_dir_sectors;
        for (; sec < end_sec; ++sec) {
            size_t off;
            if (!ata_read_sector(sec, g_sec_buf)) {
                return 0;
            }
            for (off = 0; off < 512u; off += 32u) {
                const uint8_t *e = g_sec_buf + off;
                uint8_t attr;
                char name[13];
                uint32_t fc;
                uint32_t sz;

                if (e[0] == 0x00u) {
                    return 1;
                }
                if (e[0] == 0xE5u) {
                    continue;
                }
                attr = e[11];
                if (attr == 0x0Fu || (attr & 0x08u) != 0u) {
                    continue;
                }
                fat_format_83(e, name);
                fc = (uint32_t)rd_le16(e + 26);
                sz = rd_le32(e + 28);
                if (cb(name, attr, fc, sz, ctx)) {
                    return 1;
                }
            }
        }
        return 1;
    }

    cluster = (start_cluster == 0u) ? g_fs.root_cluster : start_cluster;
    while (cluster >= 2u && cluster < 0x0FFFFFF8u) {
        uint32_t s;
        uint32_t base_lba = fat_cluster_to_lba(cluster);
        for (s = 0; s < g_fs.sectors_per_cluster; ++s) {
            size_t off;
            if (!ata_read_sector(base_lba + s, g_sec_buf)) {
                return 0;
            }
            for (off = 0; off < 512u; off += 32u) {
                const uint8_t *e = g_sec_buf + off;
                uint8_t attr;
                char name[13];
                uint32_t fc;
                uint32_t sz;

                if (e[0] == 0x00u) {
                    return 1;
                }
                if (e[0] == 0xE5u) {
                    continue;
                }
                attr = e[11];
                if (attr == 0x0Fu || (attr & 0x08u) != 0u) {
                    continue;
                }
                fat_format_83(e, name);
                fc = ((uint32_t)rd_le16(e + 20) << 16) | (uint32_t)rd_le16(e + 26);
                sz = rd_le32(e + 28);
                if (cb(name, attr, fc, sz, ctx)) {
                    return 1;
                }
            }
        }
        cluster = fat_next_cluster(cluster);
    }
    return 1;
}

typedef struct {
    const char *target;
    int         found;
    uint8_t     attr;
    uint32_t    cluster;
    uint32_t    size;
} FAT_FIND_CTX;

static int cb_find_entry(const char *name, uint8_t attr, uint32_t first_cluster,
                         uint32_t size, void *ctx)
{
    FAT_FIND_CTX *fc = (FAT_FIND_CTX *)ctx;
    if (str_eq_ci(name, fc->target)) {
        fc->found = 1;
        fc->attr = attr;
        fc->cluster = first_cluster;
        fc->size = size;
        return 1;
    }
    return 0;
}

int fat_resolve_path(const char *path, uint32_t *out_cluster,
                            uint8_t *out_attr, uint32_t *out_size)
{
    uint32_t cur;
    uint8_t  cur_attr = 0x10u;
    uint32_t cur_size = 0u;
    char seg[16];
    const char *p = path;

    if (!g_fs.mounted) {
        return 0;
    }
    if (*p == '/') {
        cur = g_fs.is_fat32 ? g_fs.root_cluster : 0u;
        while (*p == '/') {
            ++p;
        }
    } else {
        cur = g_fs.cwd_cluster;
    }

    while (*p != '\0') {
        size_t slen = 0;
        FAT_FIND_CTX fc;

        while (*p != '\0' && *p != '/') {
            if (slen + 1u < sizeof(seg)) {
                seg[slen++] = *p;
            }
            ++p;
        }
        seg[slen] = '\0';
        while (*p == '/') {
            ++p;
        }
        if (slen == 0u || str_eq(seg, ".")) {
            continue;
        }
        if ((cur_attr & 0x10u) == 0u) {
            return 0;
        }
        fc.target = seg;
        fc.found = 0;
        fc.attr = 0;
        fc.cluster = 0;
        fc.size = 0;
        fat_iter_dir(cur, cb_find_entry, &fc);
        if (!fc.found) {
            return 0;
        }
        cur = fc.cluster;
        if (g_fs.is_fat32 && cur == 0u && (fc.attr & 0x10u) != 0u) {
            cur = g_fs.root_cluster;
        }
        cur_attr = fc.attr;
        cur_size = fc.size;
    }

    *out_cluster = cur;
    *out_attr = cur_attr;
    *out_size = cur_size;
    return 1;
}

const FAT_FS *fat_fs(void)
{
    return &g_fs;
}

const char *fat_cwd_path(void)
{
    return g_fs.cwd_path;
}

int fat_chdir(const char *arg)
{
    uint32_t cl;
    uint8_t  attr;
    uint32_t sz;

    if (!g_fs.mounted) {
        return FAT_ERR_NOT_MOUNTED;
    }
    if (arg == NULL || *arg == '\0' || str_eq(arg, "/")) {
        g_fs.cwd_cluster = g_fs.is_fat32 ? g_fs.root_cluster : 0u;
        str_copy(g_fs.cwd_path, "/", sizeof(g_fs.cwd_path));
        return FAT_OK;
    }
    if (!fat_resolve_path(arg, &cl, &attr, &sz)) {
        return FAT_ERR_NOT_FOUND;
    }
    if ((attr & 0x10u) == 0u) {
        return FAT_ERR_NOT_DIR;
    }
    g_fs.cwd_cluster = cl;

    if (arg[0] == '/') {
        str_copy(g_fs.cwd_path, arg, sizeof(g_fs.cwd_path));
    } else if (str_eq(arg, ".")) {
        /* без изменений */
    } else if (str_eq(arg, "..")) {
        size_t l = str_length(g_fs.cwd_path);
        while (l > 1u && g_fs.cwd_path[l - 1u] != '/') {
            --l;
        }
        if (l > 1u) {
            --l;
        }
        g_fs.cwd_path[l] = '\0';
    } else {
        size_t l = str_length(g_fs.cwd_path);
        if (l > 1u && l + 1u < sizeof(g_fs.cwd_path)) {
            g_fs.cwd_path[l++] = '/';
            g_fs.cwd_path[l] = '\0';
        }
        str_copy(g_fs.cwd_path + l, arg, sizeof(g_fs.cwd_path) - l);
    }
    return FAT_OK;
}

int fat_read_file(const char *path, void *buffer, uint32_t max_len, uint32_t *out_size)
{
    uint32_t cl;
    uint8_t  attr;
    uint32_t sz;
    uint32_t left;
    uint32_t copied = 0u;
    uint8_t *dst = (uint8_t *)buffer;

    if (!g_fs.mounted) {
        return FAT_ERR_NOT_MOUNTED;
    }
    if (!fat_resolve_path(path, &cl, &attr, &sz)) {
        return FAT_ERR_NOT_FOUND;
    }
    if ((attr & 0x10u) != 0u) {
        return FAT_ERR_IS_DIR;
    }
    if (out_size != NULL) {
        *out_size = sz;
    }
    left = sz;
    while (cl >= 2u && cl < 0x0FFFFFF8u && left > 0u && copied < max_len) {
        uint32_t s;
        uint32_t base_lba = fat_cluster_to_lba(cl);

        for (s = 0; s < g_fs.sectors_per_cluster && left > 0u && copied < max_len; ++s) {
            uint32_t chunk;
            uint32_t room;
            uint32_t n;

            if (!ata_read_sector(base_lba + s, g_sec_buf)) {
                return FAT_ERR_IO;
            }
            chunk = (left < 512u) ? left : 512u;
            room = max_len - copied;
            n = (chunk < room) ? chunk : room;
            memcpy(dst + copied, g_sec_buf, n);
            copied += n;
            left -= chunk;
        }
        cl = fat_next_cluster(cl);
    }
    return FAT_OK;
}
