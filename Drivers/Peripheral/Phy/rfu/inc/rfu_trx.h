#ifndef __RFU_TRX_H__
#define __RFU_TRX_H__

#include <stdint.h>

#define RFU_TRX_FREQ_OFFSET 500000 /* 发送接收频偏 */

/**
 * @brief        RF打开接收
 */
void rf_rx_open(void);

/**
 * @brief        RF关闭接收
 */
void rf_rx_close(void);

/**
 * @brief        RF打开发送
 */
void rf_tx_open(void);

/**
 * @brief        RF关闭发送
 */
void rf_tx_close(void);

/**
 * @brief        RF发送频率设置
 * @param[in]    freq: 频率值，单位：Hz
 * @return       返回值
 */
int rf_tx_freq_set(uint32_t freq);

/**
 * @brief        RF接收频率设置
 * @param[in]    freq: 频率值，单位：Hz
 * @return       返回值
 */
int rf_rx_freq_set(uint32_t freq);

/**
 * @brief        RF发送增益设置
 * @param[in]    tx_power: 发送功率
 * @return       返回值
 */
int rf_tx_gain(int32_t tx_power);

/**
 * @brief        下一时隙RF发送频率设置
 * @param[out]   freq_hz: 频率
 */
int rftx_next_set(uint32_t freq_hz);

/**
 * @brief        下一时隙RF接收频率设置
 * @param[out]   freq_hz: 频率
 */
int rfrx_next_set(uint32_t freq_hz);

/**
 * @brief        下一时隙RF空闲设置
 *
 */
void rf_idle_next_set(void);

#endif
