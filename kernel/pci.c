#include "pci.h"
#include "io.h"

#define PCI_CONFIG_ADDR 0xCF8u
#define PCI_CONFIG_DATA 0xCFCu

static PCI_DEVICE g_pci_devs[PCI_MAX_DEVICES];
static size_t g_pci_count;

static inline uint32_t pci_addr(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    return 0x80000000u |
           ((uint32_t)bus << 16) |
           ((uint32_t)(slot & 0x1Fu) << 11) |
           ((uint32_t)(func & 0x07u) << 8) |
           ((uint32_t)offset & 0xFCu);
}

uint32_t pci_read_u32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    outl(PCI_CONFIG_ADDR, pci_addr(bus, slot, func, offset));
    return inl(PCI_CONFIG_DATA);
}

void pci_write_u32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t val)
{
    outl(PCI_CONFIG_ADDR, pci_addr(bus, slot, func, offset));
    outl(PCI_CONFIG_DATA, val);
}

uint16_t pci_read_u16(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    uint32_t d = pci_read_u32(bus, slot, func, offset);
    return (uint16_t)((d >> ((offset & 2u) * 8u)) & 0xFFFFu);
}

uint8_t pci_read_u8(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset)
{
    uint32_t d = pci_read_u32(bus, slot, func, offset);
    return (uint8_t)((d >> ((offset & 3u) * 8u)) & 0xFFu);
}

void pci_write_u16(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint16_t val)
{
    uint32_t aligned = pci_read_u32(bus, slot, func, offset);
    uint32_t shift = (offset & 2u) * 8u;
    aligned &= ~(0xFFFFu << shift);
    aligned |= ((uint32_t)val << shift);
    pci_write_u32(bus, slot, func, offset, aligned);
}

void pci_enable_device(const PCI_DEVICE *dev)
{
    uint16_t cmd = pci_read_u16(dev->bus, dev->slot, dev->func, 0x04u);
    /* Включаем I/O space (0), Memory space (1), Bus Master (2) */
    cmd |= 0x0007u;
    pci_write_u16(dev->bus, dev->slot, dev->func, 0x04u, cmd);
}

static void pci_probe_func(uint8_t bus, uint8_t slot, uint8_t func)
{
    uint16_t vendor = pci_read_u16(bus, slot, func, 0x00u);
    PCI_DEVICE *d;
    uint16_t status;
    uint8_t i;

    if (vendor == 0xFFFFu || g_pci_count >= PCI_MAX_DEVICES) {
        return;
    }

    d = &g_pci_devs[g_pci_count++];
    d->bus = bus;
    d->slot = slot;
    d->func = func;
    d->vendor_id = vendor;
    d->device_id = pci_read_u16(bus, slot, func, 0x02u);
    d->revision = pci_read_u8(bus, slot, func, 0x08u);
    d->prog_if = pci_read_u8(bus, slot, func, 0x09u);
    d->subclass = pci_read_u8(bus, slot, func, 0x0Au);
    d->class_code = pci_read_u8(bus, slot, func, 0x0Bu);
    d->header_type = pci_read_u8(bus, slot, func, 0x0Eu);

    status = pci_read_u16(bus, slot, func, 0x06u);
    d->cap_ptr = ((status & 0x0010u) != 0u) ? (uint8_t)(pci_read_u8(bus, slot, func, 0x34u) & 0xFCu) : 0u;

    for (i = 0u; i < 6u; ++i) {
        d->bar[i] = 0ULL;
        d->bar_is_io[i] = 0u;
    }

    if ((d->header_type & 0x7Fu) == 0x00u) {
        for (i = 0u; i < 6u; ++i) {
            uint8_t off = (uint8_t)(0x10u + i * 4u);
            uint32_t raw = pci_read_u32(bus, slot, func, off);
            if ((raw & 1u) != 0u) {
                d->bar_is_io[i] = 1u;
                d->bar[i] = (uint64_t)(raw & 0xFFFFFFFCu);
            } else {
                uint32_t type = (raw >> 1) & 3u;
                uint64_t addr = (uint64_t)(raw & 0xFFFFFFF0u);
                if (type == 2u && i + 1u < 6u) {
                    uint32_t hi = pci_read_u32(bus, slot, func, (uint8_t)(off + 4u));
                    addr |= ((uint64_t)hi << 32);
                    d->bar[i] = addr;
                    ++i;
                } else {
                    d->bar[i] = addr;
                }
            }
        }
    }
}

void pci_init(void)
{
    uint16_t bus;
    uint8_t slot;

    g_pci_count = 0u;
    for (bus = 0u; bus < 256u; ++bus) {
        for (slot = 0u; slot < 32u; ++slot) {
            uint16_t v = pci_read_u16((uint8_t)bus, slot, 0u, 0x00u);
            uint8_t htype;
            if (v == 0xFFFFu) {
                continue;
            }
            pci_probe_func((uint8_t)bus, slot, 0u);
            htype = pci_read_u8((uint8_t)bus, slot, 0u, 0x0Eu);
            if ((htype & 0x80u) != 0u) {
                uint8_t func;
                for (func = 1u; func < 8u; ++func) {
                    if (pci_read_u16((uint8_t)bus, slot, func, 0x00u) != 0xFFFFu) {
                        pci_probe_func((uint8_t)bus, slot, func);
                    }
                }
            }
        }
    }
}

size_t pci_device_count(void)
{
    return g_pci_count;
}

const PCI_DEVICE *pci_get_device(size_t index)
{
    if (index >= g_pci_count) {
        return NULL;
    }
    return &g_pci_devs[index];
}
