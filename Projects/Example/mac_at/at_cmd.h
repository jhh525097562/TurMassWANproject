#ifndef __AT_CMD_H__
#define __AT_CMD_H__

#include <stdint.h>

#define MAX_DATA_LENGTH 2048

typedef struct sensi_info {
    uint8_t  flag;
    uint32_t frame_cnt;
    uint32_t bcn_cnt;
    uint32_t data_cnt;
    uint32_t data_success1;
    uint32_t data_success2;
} sensi_info_t;

void usr_cmd_init(void);

#endif
