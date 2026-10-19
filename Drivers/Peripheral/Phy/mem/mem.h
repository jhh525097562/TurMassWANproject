#ifndef __MEM_H__
#define __MEM_H__

#include "stdint.h"
#include "bbu_param.h"

#define MEM_FAIL    (0)
#define MEM_SUCCESS (1)

typedef struct {
    uint16_t power_table[61 * 3];
    int32_t  offset_ppm;
    uint8_t  pin1_num;      // 引脚1的序号
    uint8_t  pin2_num;      // 引脚2的序号
    uint8_t  pin1_tx_state; // RF发送时引脚1的电平状态。0-低电平，1-高电平
} mem_phy_t;

int32_t mem_phy_get(mem_phy_t *mem_phy);
void    mem_phy_set(void);
#endif
