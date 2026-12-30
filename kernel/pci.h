#ifndef CORBITA_PCI_H
#define CORBITA_PCI_H

#include <stddef.h>
#include <stdint.h>

#define PCI_MAX_DEVICES 64u
#define PCI_VENDOR_VIRTIO 0x1AF4u

typedef struct {
    uint8_t  bus;
    uint8_t  slot;
    uint8_t  func;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t  class_code;
    uint8_t  subclass;
    uint8_t  prog_if;
    uint8_t  revision;
    uint8_t  header_type;
    uint8_t  cap_ptr;
    uint64_t bar[6];
    uint8_t  bar_is_io[6];
} PCI_DEVICE;

uint32_t pci_read_u32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
uint16_t pci_read_u16(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
uint8_t  pci_read_u8(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
void     pci_write_u32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t val);
void     pci_write_u16(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint16_t val);

void pci_enable_device(const PCI_DEVICE *dev);
void pci_init(void);
size_t pci_device_count(void);
const PCI_DEVICE *pci_get_device(size_t index);

#endif
