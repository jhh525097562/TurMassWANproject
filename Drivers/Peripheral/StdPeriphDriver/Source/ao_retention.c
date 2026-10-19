#include "ao_retention.h"
#include "tk8620_soc.h"

#define RETENTION_RAM_SIZE (8) // unit: Byte
#define RETENTION_RAM_ADDR (0x38)

int ao_retention_get(uint8_t *data, uint8_t bytes)
{
    uint8_t  words  = bytes / 4;
    uint8_t  remain = bytes % 4;
    uint8_t  i      = 0;
    uint8_t  j      = 0;
    uint32_t addr   = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR;
    uint32_t tmp    = 0;

    if (!data) {
        return -1;
    }

    if ((!bytes) || (bytes > RETENTION_RAM_SIZE)) {
        return -1;
    }

    for (i = 0; i < words; i++) {
        addr                        = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR + (i * 4);
        *(uint32_t *)(data + i * 4) = register_read(addr);
    }

    if (remain) {
        addr = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR + (i * 4);
        tmp  = register_read(addr);

        for (j = 0; j < remain; j++) {
            data[i * 4 + j] = (tmp >> (j * 8)) & 0xff;
        }
    }

    return 0;
}

int ao_retention_set(uint8_t *data, uint8_t bytes)
{
    uint8_t  words  = bytes / 4;
    uint8_t  remain = bytes % 4;
    uint8_t  i      = 0;
    uint32_t addr   = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR;
    uint32_t tmp    = 0;

    if (!data) {
        return -1;
    }

    if ((!bytes) || (bytes > RETENTION_RAM_SIZE)) {
        return -1;
    }

    for (i = 0; i < words; i++) {
        addr = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR + (i * 4);
        register_write(addr, *(uint32_t *)(data + i * 4));
    }

    if (remain) {
        addr = (uint32_t)&AO->ao_ctrl0 + RETENTION_RAM_ADDR + (i * 4);
        tmp  = register_read(addr);

        for (i = 0; i < remain; i++) {
            tmp &= ~(0xff << (i * 8));
            tmp |= (data[i] << (i * 8));
        }

        register_write(addr, tmp);
    }

    return 0;
}