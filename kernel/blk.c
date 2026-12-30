#include "blk.h"
#include "ata.h"
#include "virtio_blk.h"

const char *blk_backend_name(void)
{
    if (virtio_blk_ready()) {
        return "virtio-blk";
    }
    if (ata_current_io() != 0u) {
        return "ata-pio";
    }
    return "none";
}

int blk_read_sector(uint32_t lba, uint8_t *buf)
{
    if (virtio_blk_ready()) {
        return virtio_blk_read_sector(lba, buf);
    }
    return ata_read_sector(lba, buf);
}

int blk_write_sector(uint32_t lba, const uint8_t *buf)
{
    if (virtio_blk_ready()) {
        return virtio_blk_write_sector(lba, buf);
    }
    return ata_write_sector(lba, buf);
}
