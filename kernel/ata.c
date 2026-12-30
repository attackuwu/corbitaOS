#include <stddef.h>

#include "ata.h"
#include "io.h"

static uint16_t g_ata_io;
static uint8_t  g_ata_slave;

static int ata_wait_not_bsy(uint16_t base)
{
    uint32_t timeout = 100000u;
    while (timeout-- > 0u) {
        if ((inb((uint16_t)(base + 7u)) & 0x80u) == 0u) {
            return 1;
        }
        io_wait();
    }
    return 0;
}

static int ata_wait_drq(uint16_t base)
{
    uint32_t timeout = 100000u;
    while (timeout-- > 0u) {
        uint8_t st = inb((uint16_t)(base + 7u));
        if ((st & 0x01u) != 0u || (st & 0x20u) != 0u) {
            return 0; /* ERR или DF */
        }
        if ((st & 0x80u) == 0u && (st & 0x08u) != 0u) {
            return 1;
        }
        io_wait();
    }
    return 0;
}

int ata_read_sector_dev(uint16_t base, uint8_t slave, uint32_t lba, uint8_t *buf)
{
    uint16_t *wbuf = (uint16_t *)buf;
    size_t i;

    if (inb((uint16_t)(base + 7u)) == 0xFFu) {
        return 0;
    }
    if (!ata_wait_not_bsy(base)) {
        return 0;
    }

    outb((uint16_t)(base + 6u), (uint8_t)(0xE0u | ((slave & 1u) << 4) | ((lba >> 24) & 0x0Fu)));
    for (i = 0; i < 4; ++i) {
        io_wait();
    }
    outb((uint16_t)(base + 2u), 1u);
    outb((uint16_t)(base + 3u), (uint8_t)(lba & 0xFFu));
    outb((uint16_t)(base + 4u), (uint8_t)((lba >> 8) & 0xFFu));
    outb((uint16_t)(base + 5u), (uint8_t)((lba >> 16) & 0xFFu));
    outb((uint16_t)(base + 7u), 0x20u); /* ЧТЕНИЕ СЕКТОРОВ */

    if (!ata_wait_drq(base)) {
        return 0;
    }
    for (i = 0; i < 256u; ++i) {
        wbuf[i] = inw(base);
    }
    return 1;
}

int ata_read_sector(uint32_t lba, uint8_t *buf)
{
    if (g_ata_io == 0u) {
        return 0;
    }
    return ata_read_sector_dev(g_ata_io, g_ata_slave, lba, buf);
}

void ata_set_device(uint16_t base, uint8_t slave)
{
    g_ata_io = base;
    g_ata_slave = slave;
}

uint16_t ata_current_io(void)
{
    return g_ata_io;
}

uint8_t ata_current_slave(void)
{
    return g_ata_slave;
}

int ata_write_sector_dev(uint16_t base, uint8_t slave, uint32_t lba, const uint8_t *buf)
{
    const uint16_t *wbuf = (const uint16_t *)buf;
    size_t i;

    if (inb((uint16_t)(base + 7u)) == 0xFFu) {
        return 0;
    }
    if (!ata_wait_not_bsy(base)) {
        return 0;
    }

    outb((uint16_t)(base + 6u), (uint8_t)(0xE0u | ((slave & 1u) << 4) | ((lba >> 24) & 0x0Fu)));
    for (i = 0; i < 4; ++i) {
        io_wait();
    }
    outb((uint16_t)(base + 2u), 1u);
    outb((uint16_t)(base + 3u), (uint8_t)(lba & 0xFFu));
    outb((uint16_t)(base + 4u), (uint8_t)((lba >> 8) & 0xFFu));
    outb((uint16_t)(base + 5u), (uint8_t)((lba >> 16) & 0xFFu));
    outb((uint16_t)(base + 7u), 0x30u); /* ЗАПИСЬ СЕКТОРОВ */

    if (!ata_wait_drq(base)) {
        return 0;
    }
    for (i = 0; i < 256u; ++i) {
        outw(base, wbuf[i]);
    }
    outb((uint16_t)(base + 7u), 0xE7u); /* СБРОС КЭША */
    return ata_wait_not_bsy(base);
}

int ata_write_sector(uint32_t lba, const uint8_t *buf)
{
    if (g_ata_io == 0u) {
        return 0;
    }
    return ata_write_sector_dev(g_ata_io, g_ata_slave, lba, buf);
}
