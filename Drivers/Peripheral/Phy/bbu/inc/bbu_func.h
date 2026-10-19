#ifndef __BBU_FUNC_H__
#define __BBU_FUNC_H__
#include <stdint.h>

/**
 * @brief        bbu 参数初始化
 * @param[in]    data_mode: 数率模式
 */
void bbu_param_init(uint8_t data_mode);

/**
 * @brief        loopback设置，与loopback_next_set配合，进行loopback功能调试
 */
void bbu_data_loop_handle(void);

void bbu_pn_init(uint8_t bcn_mode);

#endif
