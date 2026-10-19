#ifndef __BBU_TOP_H__
#define __BBU_TOP_H__

#include <stdint.h>
#include "bbu_operation.h"

#define MASTER_CNT_AVG (0)

/** @brief bbu tone 频率 */
// enum bbu_tone_freq_e {
// 	BBU_TONE_FREQ_10K = 100,
// 	BBU_TONE_FREQ_10K1,
// 	BBU_TONE_FREQ_15K = 150,
// 	BBU_TONE_FREQ_MAX
// };

/**
 * @brief        下一个时隙设置为loopback
 * @param[in]    data_mode:
 */
void loopback_next_set(uint8_t data_mode);

/**
 * @brief        bbu 关闭
 */
void bbu_disable(void);

/**
 * @brief        bbu 开启
 */
void bbu_enable(void);

/**
 * @brief        bbu 初始化
 * @param[in]    data_mode: 速率模式
 * @return       0: success -1: failure
 */
int bbu_init(void);

#endif
