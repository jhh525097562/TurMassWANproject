#ifndef __BBU_TRX_H__
#define __BBU_TRX_H__

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "pwr_manager.h"

#define WAKEUP_VERIFY_TIMES (5)

// 数据收发缓存的最大值
#ifdef HIGH_CAPACITY
#define BBU_TRX_MAX (1600) // 1536+4：64*25=1600
#else
#define BBU_TRX_MAX (620) // 600+4：62*10=620
#endif

/**
 * @brief       bbu 发送数据初始化
 * @param[in]   slot_idx:
 */
void bbu_txdata_init(uint8_t slot_idx);

/**
 * @brief        bbu 接收数据初始化
 * @param[in]    slot_idx:
 */
void bbu_rxdata_init(uint8_t slot_idx);

/**
 * @brief        bbu agc 初始化
 */
void bbu_agc_init(int mode);

/**
 * @brief        bbu 发送BCN初始化
 */
void bbu_txbcn_init(uint8_t bcn_mode);

/**
 * @brief        bbu 接收BCN初始化
 */
void bbu_rxbcn_init(uint8_t bcn_mode);

/**
 * @brief        bbu 设置下一时隙为空闲
 */
void bbu_idle_next_set(uint8_t slot_idx);

/**
 * @brief        bbu 设置下一时隙为发送BCN
 */
void bbu_txbcn_next_set(uint8_t slot_idx);

/**
 * @brief        bbu 设置下一时隙为接收BCN
 */
void bbu_rxbcn_next_set(uint8_t slot_idx);

/**
 * @brief        bbu 设置下一时隙为发送数据
 */
void bbu_txdata_next_set(void);

/**
 * @brief        bbu 设置下一时隙为接收数据
 */
void bbu_rxdata_next_set(void);

/**
 * @brief
 */
void bbu_data_monitor(void);

/**
 * @brief        bbu 设置唤醒BCN参数
 * @param[in]    role: 唤醒主从模式
 * @param[in]    mode: 无线唤醒模式
 * @param[in]    id  : 唤醒ID
 * @param[in]    freq: 频率
 * @param[in]    period: 侦听周期
 */
void bbu_wakeup_bcn_set(wakeup_role_e role, uint8_t mode, uint8_t id, uint32_t freq, uint32_t period);

/**
 * @brief        数据发送
 * @param[in]    slot_idx: 时隙索引
 */
uint32_t txdata_send(uint32_t slot_idx, uint8_t *tx_buf, uint32_t tx_len);

/**
 * @brief        发送剩余包数据
 * @param[in]    id: txbuf 0 或者 tx buf 1
 * @param[in]    wr_pos: 数据位置
 * @param[in]    wr_len: 数据长度
 */
int txdata_send_post(uint8_t id, uint32_t wr_pos, uint32_t wr_len);

#endif
