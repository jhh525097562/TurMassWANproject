#ifndef __EFUSE_HAL_H__
#define __EFUSE_HAL_H__

#include <stdint.h>

#define EFUSE_TOTAL_SIZE           (32)
#define EFUSE_SN_INFO_START_ADDR   (0)
#define EFUSE_SN_INFO_SIZE         (16)
#define EFUSE_USER_ZONE_START_ADDR (EFUSE_SN_INFO_START_ADDR + EFUSE_SN_INFO_SIZE)
#define EFUSE_USER_ZONE_SIZE       (EFUSE_TOTAL_SIZE - EFUSE_SN_INFO_SIZE)

typedef struct {
    uint32_t chip_type      : 8;
    uint32_t hw_board_num   : 10;
    uint32_t week           : 6;
    uint32_t year           : 7;
    uint32_t reserved1      : 1;
    uint32_t assembly_house : 8;
    uint32_t product_type   : 4;
    uint32_t chip_ser_num   : 20;
    uint32_t chip_id;
} __attribute__((packed)) chip_sn_info_t;

/**
 * @brief efuse 外设初始化
 *
 */
void efuse_init(void);

/**
 * @brief 从efuse读取芯片sn信息
 *
 * @param sn_info
 * @return int
 */
int efuse_read_sn_info(chip_sn_info_t *sn_info);

/**
 * @brief 读取efuse用户区域的数据
 *
 * @param addr: 取值范围 0 ~ 15
 * @param buf: 每个地址的数据宽度为16bits
 * @param size: 连续读取的数据个数
 * @return int
 */
int efuse_user_read(uint8_t addr, uint16_t *buf, uint8_t size);

/**
 * @brief 写数据到efuse用户区域
 *
 * @param addr: 0 ~ 15
 * @param buf: 每个地址的数据宽度为16bits
 * @param size: 连续写入的数据个数
 * @return int
 */
int efuse_user_write(uint8_t addr, uint16_t *buf, uint8_t size);

#endif
