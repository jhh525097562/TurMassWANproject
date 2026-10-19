#ifndef __RFU_FUNC_H__
#define __RFU_FUNC_H__
#include <stdint.h>
#include <stdarg.h>

/** @brief 缓存RF频点设置寄存器 */
enum rf_freq_reg_ctrl_e {
    RF_FREQ_RG_SX_CTRL1,      /**< 参考rf寄存器表 */
    RF_FREQ_RG_SX_EN_CTRL,    /**< 参考rf寄存器表 */
    RF_FREQ_RG_SX_CTRL0,      /**< 参考rf寄存器表 */
    RF_FREQ_RG_SX_FCAL_CTRL1, /**< 参考rf寄存器表 */
    RF_FREQ_RG_SX_SDM_INT,    /**< 参考rf寄存器表 */
    RF_FREQ_RG_SX_SDM_FRAC    /**< 参考rf寄存器表 */
};

/** @brief 设置频率类型，对rf单元配置 */
enum freq_type_e {
    FREQ_TX,      /**< 发送频率 */
    FREQ_RX,      /**< 接收频率 */
    FREQ_TX_INIT, /**< 发送频率初始化 */
    FREQ_RX_INIT, /**< 接收频率初始化 */
    FREQ_MAX
};

/** @brief VCO锁定类型 */
enum freq_set_type_e {
    FREQ_SET_AUTO_CAL,        /**< 自动 */
    FREQ_SET_MUAL_CAL,        /**< 手动 */
    FREQ_SET_WAKEUP_MUAL_CAL, /**< 唤醒手动 */
    FREQ_SET_MAX
};

/** @brief PA缓开或者缓关，不能直接关闭或者开启 */
enum pa_ramp_type_e {
    PA_RAMP_UP,   /**< PA开启 */
    PA_RAMP_DOWN, /**< PA关闭 */
    PA_RAMP_MAX
};

struct rfu_ctrl_s {
    int32_t  rf_pwr; // 发送功率（dbm）
    uint32_t tx_lock_fail_cnt;
    uint32_t rx_lock_fail_cnt;
    uint32_t rf_last_freq;
    uint8_t  rf_tx_status; // 0: tx closed 1: tx opened
    uint8_t  rf_rx_status; // 0: rx closed 1: rx opened
    int32_t  offset_ppm;
    uint8_t  pin1_num;      // 引脚1的序号
    uint8_t  pin2_num;      // 引脚2的序号
    uint8_t  pin1_tx_state; // RF发送时引脚1的电平状态。0-低电平，1-高电平
};

extern struct rfu_ctrl_s rfu_ctrl;

/**
 * @brief        RF校准
 * @retval       0 : succ
 *               -1: fail
 * @note         初始化校准一次，每次开始使用
 */
int rf_calibration(void);

/**
 * @brief        发送增益设置
 * @param[in]    tx_power: 发送功率
 */
void tk2201_tx_gain_set(int32_t tx_power);

/**
 * @brief        频率设置
 * @param[in]    freq: 频率值
 * @param[in]    freq_type: 频率类型
 * @return       ?
 */
uint8_t tk2201_freq_set(uint32_t freq, enum freq_type_e freq_type);

/**
 * @brief
 *
 * @param[in]    ramp_type:
 */
void tk2201_pa_ramp(enum pa_ramp_type_e ramp_type);

/**
 * @brief        功率表查询
 * @param[out]   tx_power_table: 功率表
 */
void tk2201_tx_gain_lut_get(uint16_t **tx_power_table);

/**
 * @brief        功率表设置
 * @param[in]    tx_power_table: 功率表
 */
void tk2201_tx_gain_lut_set(uint16_t **tx_power_table);

/**
 * @brief        射频开关的电平查询
 * @param[out]   pin1_num:      引脚1的序号
 * @param[out]   pin2_num:      引脚2的序号
 * @param[out]   pin1_tx_state: 射频发送时引脚1的电平状态。0-低电平，1-高电平
 */
void tk2201_rf_switch_get(uint8_t *pin1_num, uint8_t *pin2_num, uint8_t *pin1_tx_state);

/**
 * @brief        射频开关的电平设置
 * @param[in]    pin1_num:      引脚1的序号
 * @param[in]    pin2_num:      引脚2的序号
 * @param[in]    pin1_tx_state: 射频发送时引脚1的电平状态。0-低电平，1-高电平
 */
void tk2201_rf_switch_set(uint8_t pin1_num, uint8_t pin2_num, uint8_t pin1_tx_state);

#endif
