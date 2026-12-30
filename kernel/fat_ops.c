#include <stddef.h>

#include "fat_ops.h"
#include "blk.h"
#include "fat.h"
#include "string.h"

static void wr_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void wr_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t rd_le32_ops(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void zero_buf(uint8_t *b, size_t n)
{
    size_t i;
    for (i = 0u; i < n; ++i) {
        b[i] = 0u;
    }
}

static void copy_label11(uint8_t out[11], const char *label)
{
    size_t i = 0u;
    for (i = 0u; i < 11u; ++i) {
        out[i] = ' ';
    }
    if (label == NULL || label[0] == '\0') {
        label = "CORBITAOS";
    }
    for (i = 0u; i < 11u && label[i] != '\0'; ++i) {
        char c = label[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 'a' + 'A');
        }
        out[i] = (uint8_t)c;
    }
}

int fat_mbr_read(MBR_PART_INFO out[4])
{
    uint8_t sec[512];
    size_t i;

    if (!blk_read_sector(0u, sec)) {
        return 0;
    }
    if (sec[510] != 0x55u || sec[511] != 0xAAu) {
        return 0;
    }
    for (i = 0u; i < 4u; ++i) {
        const uint8_t *e = sec + 446u + i * 16u;
        out[i].bootable = e[0];
        out[i].type = e[4];
        out[i].lba_start = rd_le32_ops(e + 8);
        out[i].sector_count = rd_le32_ops(e + 12);
    }
    return 1;
}

int fat_mbr_set_partition(uint8_t index, uint8_t type, uint32_t lba_start, uint32_t sector_count)
{
    uint8_t sec[512];
    uint8_t *e;

    if (index >= 4u) {
        return 0;
    }
    if (!blk_read_sector(0u, sec)) {
        zero_buf(sec, sizeof(sec));
    }
    e = sec + 446u + (size_t)index * 16u;
    zero_buf(e, 16u);
    e[0] = (index == 0u) ? 0x80u : 0x00u;
    e[4] = type;
    wr_le32(e + 8, lba_start);
    wr_le32(e + 12, sector_count);
    sec[510] = 0x55u;
    sec[511] = 0xAAu;
    return blk_write_sector(0u, sec);
}

int fat_format_volume(int is_fat32, uint32_t part_lba, uint32_t total_sectors, const char *label)
{
    uint8_t sec[512];
    uint32_t reserved;
    uint32_t spc;
    uint32_t fat_sz;
    uint32_t root_dir_entries;
    uint32_t root_dir_sectors;
    uint32_t fat_lba;
    uint32_t s;
    uint8_t f;

    if (total_sectors < 4096u) {
        return 0;
    }

    zero_buf(sec, sizeof(sec));
    sec[0] = 0xEBu; sec[1] = 0x58u; sec[2] = 0x90u; /* Короткий переход JMP */
    sec[3] = 'C'; sec[4] = 'O'; sec[5] = 'R'; sec[6] = 'B';
    sec[7] = 'I'; sec[8] = 'T'; sec[9] = 'A'; sec[10] = ' ';

    wr_le16(sec + 11, 512u);   /* байт на сектор */
    sec[16] = 2u;              /* 2 копии FAT */
    sec[21] = 0xF8u;           /* дескриптор носителя «жёсткий диск» */
    wr_le16(sec + 24, 63u);    /* секторов на дорожку */
    wr_le16(sec + 26, 255u);   /* головок */
    wr_le32(sec + 28, part_lba);
    wr_le32(sec + 32, total_sectors);
    sec[510] = 0x55u;
    sec[511] = 0xAAu;

    if (is_fat32) {
        reserved = 32u;
        spc = (total_sectors >= 524288u) ? 8u : 1u;
        fat_sz = (total_sectors / spc + 127u) / 128u;
        if (fat_sz == 0u) {
            fat_sz = 1u;
        }
        sec[13] = (uint8_t)spc;
        wr_le16(sec + 14, (uint16_t)reserved);
        wr_le16(sec + 17, 0u);  /* число записей корня = 0 в FAT32 */
        wr_le16(sec + 22, 0u);  /* размер FAT16 = 0 в FAT32 */
        wr_le32(sec + 36, fat_sz);
        wr_le32(sec + 44, 2u);  /* корневой кластер = 2 */
        wr_le16(sec + 48, 1u);  /* сектор FSInfo = 1 */
        wr_le16(sec + 50, 6u);  /* резервный загрузочный сектор = 6 */
        sec[64] = 0x80u;
        sec[66] = 0x29u;
        wr_le32(sec + 67, 0xC0B17A01u);
        copy_label11(sec + 71, label);
        sec[82] = 'F'; sec[83] = 'A'; sec[84] = 'T'; sec[85] = '3'; sec[86] = '2';
        sec[87] = ' '; sec[88] = ' '; sec[89] = ' ';
        if (!blk_write_sector(part_lba, sec)) {
            return 0;
        }
        if (!blk_write_sector(part_lba + 6u, sec)) {
            return 0;
        }
        /* Запись минимального сектора FSInfo */
        zero_buf(sec, sizeof(sec));
        wr_le32(sec + 0, 0x41615252u);
        wr_le32(sec + 484, 0x61417272u);
        wr_le32(sec + 488, 0xFFFFFFFFu);
        wr_le32(sec + 492, 3u);
        sec[510] = 0x55u;
        sec[511] = 0xAAu;
        if (!blk_write_sector(part_lba + 1u, sec)) {
            return 0;
        }
        root_dir_sectors = 0u;
    } else {
        reserved = 1u;
        spc = (total_sectors >= 65536u) ? 8u : 4u;
        root_dir_entries = 512u;
        root_dir_sectors = (root_dir_entries * 32u) / 512u;
        fat_sz = (total_sectors / spc + 255u) / 256u;
        if (fat_sz == 0u) {
            fat_sz = 1u;
        }
        sec[13] = (uint8_t)spc;
        wr_le16(sec + 14, (uint16_t)reserved);
        wr_le16(sec + 17, (uint16_t)root_dir_entries);
        wr_le16(sec + 22, (uint16_t)fat_sz);
        sec[36] = 0x80u;
        sec[38] = 0x29u;
        wr_le32(sec + 39, 0xC0B17A02u);
        copy_label11(sec + 43, label);
        sec[54] = 'F'; sec[55] = 'A'; sec[56] = 'T'; sec[57] = '1'; sec[58] = '6';
        sec[59] = ' '; sec[60] = ' '; sec[61] = ' ';
        if (!blk_write_sector(part_lba, sec)) {
            return 0;
        }
    }

    /* Обнуление таблиц FAT и инициализация зарезервированных кластеров 0, 1 (и корневого 2 для FAT32) */
    fat_lba = part_lba + reserved;
    for (f = 0u; f < 2u; ++f) {
        uint32_t base = fat_lba + (uint32_t)f * fat_sz;
        zero_buf(sec, sizeof(sec));
        if (is_fat32) {
            wr_le32(sec + 0, 0x0FFFFFF8u);
            wr_le32(sec + 4, 0x0FFFFFFFu);
            wr_le32(sec + 8, 0x0FFFFFFFu);
        } else {
            wr_le16(sec + 0, 0xFFF8u);
            wr_le16(sec + 2, 0xFFFFu);
        }
        if (!blk_write_sector(base, sec)) {
            return 0;
        }
        zero_buf(sec, sizeof(sec));
        for (s = 1u; s < fat_sz; ++s) {
            if (!blk_write_sector(base + s, sec)) {
                return 0;
            }
        }
    }

    /* Обнуление корневого каталога */
    zero_buf(sec, sizeof(sec));
    if (is_fat32) {
        uint32_t data_lba = fat_lba + 2u * fat_sz;
        for (s = 0u; s < spc; ++s) {
            if (!blk_write_sector(data_lba + s, sec)) {
                return 0;
            }
        }
    } else {
        uint32_t root_lba = fat_lba + 2u * fat_sz;
        for (s = 0u; s < root_dir_sectors; ++s) {
            if (!blk_write_sector(root_lba + s, sec)) {
                return 0;
            }
        }
    }
    return 1;
}

static uint16_t rd_le16_ops(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static char up_ch(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

static int encode_83(const char *name, uint8_t out[11])
{
    size_t i = 0u, pos = 0u;
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    for (i = 0u; i < 11u; ++i) {
        out[i] = ' ';
    }
    i = 0u;
    while (name[i] != '\0' && name[i] != '.') {
        if (pos >= 8u) {
            return 0;
        }
        out[pos++] = (uint8_t)up_ch(name[i++]);
    }
    if (pos == 0u) {
        return 0;
    }
    if (name[i] == '.') {
        ++i;
        pos = 8u;
        while (name[i] != '\0') {
            if (pos >= 11u) {
                return 0;
            }
            out[pos++] = (uint8_t)up_ch(name[i++]);
        }
    }
    return 1;
}

static int match_83(const uint8_t a[11], const uint8_t b[11])
{
    size_t i;
    for (i = 0u; i < 11u; ++i) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static uint32_t fat_get_entry(uint32_t cluster)
{
    const FAT_FS *fs = fat_fs();
    uint8_t sec[512];
    uint32_t off, fsec, eoff;

    if (fs->is_fat32) {
        off = cluster * 4u;
        fsec = fs->fat_lba + off / 512u;
        eoff = off % 512u;
        if (!blk_read_sector(fsec, sec)) {
            return 0x0FFFFFFFu;
        }
        return rd_le32_ops(sec + eoff) & 0x0FFFFFFFu;
    } else {
        uint16_t v;
        off = cluster * 2u;
        fsec = fs->fat_lba + off / 512u;
        eoff = off % 512u;
        if (!blk_read_sector(fsec, sec)) {
            return 0xFFFFu;
        }
        v = rd_le16_ops(sec + eoff);
        return (v >= 0xFFF8u) ? 0x0FFFFFFFu : (uint32_t)v;
    }
}

static int fat_set_entry(uint32_t cluster, uint32_t val)
{
    const FAT_FS *fs = fat_fs();
    uint8_t sec[512];
    uint32_t off, eoff, f;

    for (f = 0u; f < fs->fat_count; ++f) {
        uint32_t base = fs->fat_lba + f * fs->fat_size;
        if (fs->is_fat32) {
            off = cluster * 4u;
            eoff = off % 512u;
            if (!blk_read_sector(base + off / 512u, sec)) {
                return 0;
            }
            val &= 0x0FFFFFFFu;
            wr_le32(sec + eoff, (rd_le32_ops(sec + eoff) & 0xF0000000u) | val);
            if (!blk_write_sector(base + off / 512u, sec)) {
                return 0;
            }
        } else {
            off = cluster * 2u;
            eoff = off % 512u;
            if (!blk_read_sector(base + off / 512u, sec)) {
                return 0;
            }
            wr_le16(sec + eoff, (uint16_t)(val & 0xFFFFu));
            if (!blk_write_sector(base + off / 512u, sec)) {
                return 0;
            }
        }
    }
    return 1;
}

static uint32_t fat_total_data_clusters(void)
{
    const FAT_FS *fs = fat_fs();
    uint32_t data_secs = fs->total_sectors - (fs->reserved_sectors + fs->fat_count * fs->fat_size + fs->root_dir_sectors);
    return data_secs / fs->sectors_per_cluster;
}

static uint32_t fat_alloc_cluster(void)
{
    uint32_t max_cl = fat_total_data_clusters() + 2u;
    uint32_t cl;
    const FAT_FS *fs = fat_fs();
    uint32_t eoc = fs->is_fat32 ? 0x0FFFFFFFu : 0xFFFFu;

    for (cl = 2u; cl < max_cl; ++cl) {
        if (fat_get_entry(cl) == 0u) {
            if (!fat_set_entry(cl, eoc)) {
                return 0u;
            }
            return cl;
        }
    }
    return 0u;
}

static void fat_free_chain(uint32_t start)
{
    uint32_t cl = start;
    uint32_t guard = 65536u;
    while (cl >= 2u && cl < 0x0FFFFFF8u && guard-- > 0u) {
        uint32_t next = fat_get_entry(cl);
        (void)fat_set_entry(cl, 0u);
        cl = next;
    }
}

static int fat_zero_cluster(uint32_t cl)
{
    const FAT_FS *fs = fat_fs();
    uint8_t zero[512];
    uint32_t lba = fat_cluster_to_lba(cl);
    uint32_t s;
    zero_buf(zero, sizeof(zero));
    for (s = 0u; s < fs->sectors_per_cluster; ++s) {
        if (!blk_write_sector(lba + s, zero)) {
            return 0;
        }
    }
    return 1;
}

/* Разбор пути на кластер родителя и конечное имя 8.3 */
static int split_parent(const char *path, uint32_t *parent_cl, uint8_t leaf83[11])
{
    const FAT_FS *fs = fat_fs();
    char parent[128];
    const char *slash = NULL;
    const char *p = path;
    size_t plen;

    if (!fs->mounted || path == NULL || path[0] == '\0') {
        return 0;
    }
    while (*p != '\0') {
        if (*p == '/') {
            slash = p;
        }
        ++p;
    }
    if (slash == NULL) {
        *parent_cl = fs->cwd_cluster;
        return encode_83(path, leaf83);
    }
    plen = (size_t)(slash - path);
    if (plen == 0u) {
        *parent_cl = fs->is_fat32 ? fs->root_cluster : 0u;
    } else {
        uint8_t attr = 0u;
        uint32_t sz = 0u;
        if (plen >= sizeof(parent)) {
            return 0;
        }
        memcpy(parent, path, plen);
        parent[plen] = '\0';
        if (!fat_resolve_path(parent, parent_cl, &attr, &sz) || (attr & 0x10u) == 0u) {
            return 0;
        }
    }
    return encode_83(slash + 1, leaf83);
}

/* Поиск записи по имени 8.3 или первого свободного слота в каталоге */
static int dir_find_slot(uint32_t dir_cl, const uint8_t name83[11],
                         int want_existing, uint32_t *out_lba, uint32_t *out_off)
{
    const FAT_FS *fs = fat_fs();
    uint8_t sec[512];
    uint32_t s, off;

    if (dir_cl == 0u && !fs->is_fat32) {
        uint32_t root_lba = fs->fat_lba + fs->fat_count * fs->fat_size;
        for (s = 0u; s < fs->root_dir_sectors; ++s) {
            if (!blk_read_sector(root_lba + s, sec)) {
                return 0;
            }
            for (off = 0u; off < 512u; off += 32u) {
                uint8_t *e = sec + off;
                if (want_existing) {
                    if (e[0] == 0x00u) return 0;
                    if (e[0] == 0xE5u || e[11] == 0x0Fu) continue;
                    if (match_83(e, name83)) {
                        *out_lba = root_lba + s;
                        *out_off = off;
                        return 1;
                    }
                } else {
                    if (e[0] == 0x00u || e[0] == 0xE5u) {
                        *out_lba = root_lba + s;
                        *out_off = off;
                        return 1;
                    }
                }
            }
        }
        return 0;
    }

    while (dir_cl >= 2u && dir_cl < 0x0FFFFFF8u) {
        uint32_t base = fat_cluster_to_lba(dir_cl);
        for (s = 0u; s < fs->sectors_per_cluster; ++s) {
            if (!blk_read_sector(base + s, sec)) {
                return 0;
            }
            for (off = 0u; off < 512u; off += 32u) {
                uint8_t *e = sec + off;
                if (want_existing) {
                    if (e[0] == 0x00u) return 0;
                    if (e[0] == 0xE5u || e[11] == 0x0Fu) continue;
                    if (match_83(e, name83)) {
                        *out_lba = base + s;
                        *out_off = off;
                        return 1;
                    }
                } else {
                    if (e[0] == 0x00u || e[0] == 0xE5u) {
                        *out_lba = base + s;
                        *out_off = off;
                        return 1;
                    }
                }
            }
        }
        dir_cl = fat_get_entry(dir_cl);
    }
    return 0;
}

static void write_dir_entry(uint8_t *e, const uint8_t name83[11], uint8_t attr,
                            uint32_t first_cl, uint32_t size)
{
    zero_buf(e, 32u);
    memcpy(e, name83, 11u);
    e[11] = attr;
    wr_le16(e + 20, (uint16_t)(first_cl >> 16));
    wr_le16(e + 26, (uint16_t)(first_cl & 0xFFFFu));
    wr_le32(e + 28, size);
}

int fat_write_file(const char *path, const uint8_t *data, uint32_t len)
{
    const FAT_FS *fs = fat_fs();
    uint32_t parent_cl = 0u, lba = 0u, off = 0u;
    uint8_t name83[11];
    uint8_t sec[512];
    uint32_t first_cl = 0u, prev_cl = 0u;
    uint32_t written = 0u;
    uint32_t bytes_per_cl;

    if (!split_parent(path, &parent_cl, name83)) {
        return 0;
    }
    bytes_per_cl = fs->sectors_per_cluster * 512u;

    /* Поиск существующей записи или свободного слота */
    if (dir_find_slot(parent_cl, name83, 1, &lba, &off)) {
        if (!blk_read_sector(lba, sec)) return 0;
        if ((sec[off + 11u] & 0x10u) != 0u) return 0; /* является каталогом */
        {
            uint32_t old_cl = ((uint32_t)rd_le16_ops(sec + off + 20u) << 16) |
                              (uint32_t)rd_le16_ops(sec + off + 26u);
            if (old_cl >= 2u) {
                fat_free_chain(old_cl);
            }
        }
    } else if (!dir_find_slot(parent_cl, name83, 0, &lba, &off)) {
        return 0;
    }

    while (written < len) {
        uint32_t cl = fat_alloc_cluster();
        uint32_t cl_lba;
        uint32_t s;
        if (cl == 0u) {
            if (first_cl >= 2u) fat_free_chain(first_cl);
            return 0;
        }
        if (first_cl == 0u) {
            first_cl = cl;
        } else {
            (void)fat_set_entry(prev_cl, cl);
        }
        prev_cl = cl;
        cl_lba = fat_cluster_to_lba(cl);
        for (s = 0u; s < fs->sectors_per_cluster; ++s) {
            uint8_t dbuf[512];
            uint32_t remain = (len > written) ? (len - written) : 0u;
            uint32_t chunk = (remain > 512u) ? 512u : remain;
            zero_buf(dbuf, sizeof(dbuf));
            if (chunk > 0u && data != NULL) {
                memcpy(dbuf, data + written, chunk);
                written += chunk;
            }
            if (!blk_write_sector(cl_lba + s, dbuf)) {
                return 0;
            }
        }
        (void)bytes_per_cl;
    }

    if (!blk_read_sector(lba, sec)) return 0;
    write_dir_entry(sec + off, name83, 0x20u, first_cl, len);
    return blk_write_sector(lba, sec);
}

int fat_mkdir(const char *path)
{
    const FAT_FS *fs = fat_fs();
    uint32_t parent_cl = 0u, lba = 0u, off = 0u;
    uint8_t name83[11];
    uint8_t sec[512];
    uint32_t new_cl;
    static const uint8_t dot83[11]    = {'.',' ',' ',' ',' ',' ',' ',' ',' ',' ',' '};
    static const uint8_t dotdot83[11] = {'.','.',' ',' ',' ',' ',' ',' ',' ',' ',' '};

    if (!split_parent(path, &parent_cl, name83)) {
        return 0;
    }
    if (dir_find_slot(parent_cl, name83, 1, &lba, &off)) {
        return 0; /* уже существует */
    }
    if (!dir_find_slot(parent_cl, name83, 0, &lba, &off)) {
        return 0;
    }
    new_cl = fat_alloc_cluster();
    if (new_cl == 0u || !fat_zero_cluster(new_cl)) {
        return 0;
    }

    /* Запись '.' и '..' */
    zero_buf(sec, sizeof(sec));
    write_dir_entry(sec + 0u,  dot83,    0x10u, new_cl, 0u);
    write_dir_entry(sec + 32u, dotdot83, 0x10u, (parent_cl == fs->root_cluster && fs->is_fat32) ? 0u : parent_cl, 0u);
    if (!blk_write_sector(fat_cluster_to_lba(new_cl), sec)) {
        return 0;
    }

    if (!blk_read_sector(lba, sec)) return 0;
    write_dir_entry(sec + off, name83, 0x10u, new_cl, 0u);
    return blk_write_sector(lba, sec);
}

int fat_remove(const char *path)
{
    uint32_t parent_cl = 0u, lba = 0u, off = 0u;
    uint8_t name83[11];
    uint8_t sec[512];
    uint32_t first_cl;

    if (!split_parent(path, &parent_cl, name83)) {
        return 0;
    }
    if (!dir_find_slot(parent_cl, name83, 1, &lba, &off)) {
        return 0;
    }
    if (!blk_read_sector(lba, sec)) return 0;
    first_cl = ((uint32_t)rd_le16_ops(sec + off + 20u) << 16) |
               (uint32_t)rd_le16_ops(sec + off + 26u);
    if (first_cl >= 2u) {
        fat_free_chain(first_cl);
    }
    sec[off] = 0xE5u; /* удалён */
    return blk_write_sector(lba, sec);
}

int fat_rename(const char *old_name, const char *new_name)
{
    uint32_t parent_cl = 0u, lba = 0u, off = 0u;
    uint8_t old83[11], new83[11];
    uint8_t sec[512];

    if (!split_parent(old_name, &parent_cl, old83)) {
        return 0;
    }
    if (!encode_83(new_name, new83)) {
        return 0;
    }
    if (!dir_find_slot(parent_cl, old83, 1, &lba, &off)) {
        return 0;
    }
    if (!blk_read_sector(lba, sec)) return 0;
    memcpy(sec + off, new83, 11u);
    return blk_write_sector(lba, sec);
}
