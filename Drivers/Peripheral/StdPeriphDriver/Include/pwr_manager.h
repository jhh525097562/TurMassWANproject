#ifndef __PWR_MANAGER_H__
#define __PWR_MANAGER_H__

#include <stdint.h>
#include "gpio_hal.h"

typedef enum sleep_voltage {
    VOL_1V2 = 0,
    VOL_1V1 = 1,
    VOL_1V0 = 2,
    VOL_0V9 = 3,
    VOL_MAX
} sleep_voltage_e;

typedef enum faststart_ctrl {
    FASTSTART_DIS_AO_1V2,
    FASTSTART_DIS_AO_1V0,
    FASTSTART_EN_AO_1V0,
    FASTSTART_EN_AO_1V2,
    FASTSTART_MAX
} faststart_ctrl_e;

typedef enum {
    STARTUP_MODE_NORMAL,
    STARTUP_MODE_EXTI_IO_WAKEUP,
    STARTUP_MODE_TIMER_WAKEUP,
    STARTUP_MODE_WIRELESS_WAKEUP,
} startup_mode_e;

typedef enum {
    EXTI_LOW,
    EXTI_HIGH,
    EXTI_LVL_MAX
} exti_io_level_e;

typedef enum {
    WAKEUP_SOURCE_NONE     = 0,
    WAKEUP_SOURCE_EXTI_0   = 0x01,
    WAKEUP_SOURCE_EXTI_1   = 0x02,
    WAKEUP_SOURCE_EXTI_2   = 0x04,
    WAKEUP_SOURCE_EXTI_3   = 0x08,
    WAKEUP_SOURCE_EXTI_4   = 0x10,
    WAKEUP_SOURCE_EXTI_5   = 0x20,
    WAKEUP_SOURCE_EXTI_6   = 0x40,
    WAKEUP_SOURCE_EXTI_7   = 0x80,
    WAKEUP_SOURCE_TIMER    = 0x100,
    WAKEUP_SOURCE_WIRELESS = 0x200,
} wakeup_source_e;

/**
 * @brief 		空中信号唤醒主从模式
 */
typedef enum {
    WAKEUP_MASTER = 0,      // 主模式（唤醒端）
    WAKEUP_SLAVE_STAGE_ONE, // 从模式（被唤醒端）
    WAKEUP_SLAVE_STAGE_TWO, // 从模式（被唤醒端）
    WAKEUP_ROLE_MAX
} wakeup_role_e;

/**
 * @brief 		唤醒配置
 */
typedef struct {
    volatile wakeup_source_e wakeup_source; // 休眠类型，支持组合使用
    uint8_t                  wakeup_id;     // 空中信号唤醒-唤醒信号ID
    uint32_t                 freq;          // 空中信号唤醒-唤醒信号中心频率
    uint32_t                 period;        // 空中信号唤醒-唤醒监听周期（unit ms）
    uint32_t                 timer_time;    // 定时器唤醒-定时时间（unit ms）
    exti_io_level_e          io_level;      // 外部IO唤醒-唤醒电平
    uint8_t                  wireless_mode; // range 1~4
} wakeup_config_t;

void    pwr_manager_exti_wakeup_enable(uint8_t type, uint8_t ext_gpio);
void    pwr_manager_exti_wakeup_disable(uint8_t ext_gpio);
void    pwr_manager_timer_wakeup_disable(void);
uint8_t pwr_manager_exti_vol_get(void);

uint32_t pwr_manager_wakeup_source_get(void);

uint32_t pwr_manager_timer_config(uint32_t time);
void     pwr_manager_timer_enable(uint32_t timer_cnt);

void pwr_manager_start_mode_set(uint8_t enable);

void    pwr_manager_wakeup_id_set(uint8_t id);
uint8_t pwr_manager_wakeup_id_get(void);

void     pwr_manager_wakeup_freq_set(uint32_t freq);
uint32_t pwr_manager_wakeup_freq_get(void);

void     pwr_manager_cadperiod_set(uint32_t cnt);
uint32_t pwr_manager_cadperiod_get(void);

void     pwr_manager_timer_time_set(uint32_t cnt);
uint32_t pwr_manager_timer_time_get(void);

void    pwr_manager_wireless_mode_set(uint8_t mode);
uint8_t pwr_manager_wireless_mode_get(void);

void pwr_manager_wakeup_rc32k_count_set(uint32_t count);
void pwr_manager_wakeup_vco_param_set(uint32_t tcode, uint32_t p_code, uint32_t aac);
void pwr_manager_wakeup_rf_cal_mode_set(uint32_t cal_mode);
void pwr_manager_wakeup_bg_param_set(uint8_t ptat, uint8_t zt);

uint32_t pwr_manager_wakeup_vco_tcode_get(void);
uint32_t pwr_manager_wakeup_vco_pcode_get(void);
uint32_t pwr_manager_wakeup_vco_aac_get(void);
uint32_t pwr_manager_wakeup_rf_cal_mode_get(void);
uint32_t pwr_manager_wakeup_rc32k_count_get(void);

void pwr_manager_sx_ldo_shutdown(void);
void pwr_manager_standby_mode(void);
void pwr_manager_faststart_ctrl(faststart_ctrl_e ctrl);

void pwr_manager_sleep(uint32_t time_ms);

void ao_wakeup_param_get(wakeup_config_t *wakeup_param);
void ao_wakeup_param_set(wakeup_config_t *wakeup_param);

#endif
