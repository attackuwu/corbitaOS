#ifndef CORBITA_ATA_H
#define CORBITA_ATA_H

#include <stdint.h>

void ata_set_device(uint16_t base, uint8_t slave);
uint16_t ata_current_io(void);
uint8_t ata_current_slave(void);

int ata_read_sector_dev(uint16_t base, uint8_t slave, uint32_t lba, uint8_t *buf);
int ata_read_sector(uint32_t lba, uint8_t *buf);
int ata_write_sector_dev(uint16_t base, uint8_t slave, uint32_t lba, const uint8_t *buf);
int ata_write_sector(uint32_t lba, const uint8_t *buf);

#endif
