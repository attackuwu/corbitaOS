#ifndef CORBITA_BLK_H
#define CORBITA_BLK_H

#include <stdint.h>

const char *blk_backend_name(void);
int blk_read_sector(uint32_t lba, uint8_t *buf);
int blk_write_sector(uint32_t lba, const uint8_t *buf);

#endif
