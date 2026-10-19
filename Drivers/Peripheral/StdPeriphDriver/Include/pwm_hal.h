/**
 * @file         pwm_hal.h
 * @brief        PWM
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-23
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-23 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#ifndef __PWM_HAL_H__
#define __PWM_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

#define pwm_module_t          ptc_module_t

#define PWM0                  PTC0
#define PWM1                  PTC1
#define PWM2                  PTC2
#define PWM3                  PTC3

#define IS_PWM_PERIPH(PERIPH) (((PERIPH) == PWM0) || ((PERIPH) == PWM1) || ((PERIPH) == PWM2) || ((PERIPH) == PWM3))
#define IS_PWM_DUTY(duty)     ((duty <= 100))

typedef struct {
    uint32_t freq;      // 频率, 单位:Hz
    uint8_t  high_duty; // 占空比, 单位:%，范围：0~99
} pwm_init_t;

/**
 * @brief        PWM初始化
 * @param[in]    pwmx: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 *      @arg      PWM3
 * @param[in]    freq: 频率, 单位:Hz
 * @param[in]    high_duty: 占空比, 单位:%，范围：0~99
 * @retval       none
 */
void pwm_init(pwm_module_t *pwmx, pwm_init_t *param);

/**
 * @brief        PWM反初始化
 * @param[in]    pwmx: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 *      @arg      PWM3
 * @retval       none
 */
void pwm_deinit(pwm_module_t *pwmx);

/**
 * @brief        设置PWM使能
 * @param[in]    pwmx: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 *      @arg      PWM3
 * @return       none
 */
void pwm_enable(pwm_module_t *pwmx);

/**
 * @brief        设置PWM禁能
 * @param[in]    pwmx: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 *      @arg      PWM3
 * @return       none
 */
void pwm_disable(pwm_module_t *pwmx);

#ifdef __cplusplus
}
#endif

#endif
