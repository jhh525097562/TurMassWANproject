#ifndef __AT_PARAM_H__
#define __AT_PARAM_H__

#include <stdint.h>

#include "mac_api.h"

#define PARAM_FAIL               (-1)
#define PARAM_SUCCESS            (0)

#define FLASH_PARAM_CRC_SEED     0xffff
#define FLASH_PARAM_POLY16       0x1021
#define FLASH_PARAM_MAGIC_NUMBER 0x9629 // 需要与MAC_API里保持一致
#define FLASH_SECTOR_SIZE        4096

typedef struct app_param { // 需要与MAC_API里保持一致
    uint32_t   baudRate;
    MacInitCfg initCfg;
} app_param_t;

int32_t app_param_get(uint8_t *param_buff, uint16_t param_size);
int32_t app_param_set(uint8_t *param_buff, uint16_t params_size);

#endif
