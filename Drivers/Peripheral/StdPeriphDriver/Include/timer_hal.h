/**
 * @file         timer_hal.h
 * @brief        TIMER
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

#ifndef __TIMER_HAL_H__
#define __TIMER_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

#define IS_TIMER_PERIPH(PERIPH)       (((PERIPH) == TIMER0) || ((PERIPH) == TIMER1) || ((PERIPH) == TIMER2) || ((PERIPH) == TIMER3))
#define IS_TIMER_MODE(MODE)           (((MODE) == TIMER_CNTMODE_WRAPPING) || ((MODE) == TIMER_CNTMODE_ONESHOT))
#define IS_TIMER_PERSCALER(PERSCALER) (((PERSCALER) == TIMER_PRE_0) || ((PERSCALER) == TIMER_PRE_4) || ((PERSCALER) == TIMER_PRE_8))

typedef enum {
    TIMER_CNTMODE_WRAPPING = 0,
    TIMER_CNTMODE_ONESHOT  = 1,
} timer_mode_e;

typedef enum {
    TIMER_PRE_0 = 0, // 0 stages of prescale, clock is divided by 1
    TIMER_PRE_4 = 1, // 4 stages of prescale, clock is divided by 16
    TIMER_PRE_8 = 2, // 8 stages of prescale, clock is divided by 256
} timer_prescaler_e;

typedef struct {
    timer_prescaler_e prescaler;
    uint32_t          load;
    timer_mode_e      timer_mode;
} timer_init_t;

typedef void (*timer_callback_t)(void);

/**
 * @brief        定时器初始化
 * @param[in]    timerx: 定时器设备
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @param[in]    load: 定时器周期, 单位:us
 * @param[in]    timer_mode: 定时器模式
 *               只能选择以下一个参数：
 *      @arg      CNTMODE_WRAPPING
 *      @arg      CNTMODE_ONESHOT
 * @retval       none
 */
void timer_init(timer_module_t *timerx, timer_init_t *param);

/**
 * @brief        定时器反初始化
 * @param[in]    timerx: 定时器
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @retval       none
 */
void timer_deinit(timer_module_t *timerx);

/**
 * @brief        设置定时器使能
 * @param[in]    timerx: 定时器
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @retval       none
 */
void timer_enable(timer_module_t *timerx);

/**
 * @brief        设置定时器禁能
 * @param[in]    timerx: 定时器
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @retval       none
 */
void timer_disable(timer_module_t *timerx);

/**
 * @brief        更新定时器周期
 * @param[in]    timerx: 定时器
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @param[in]    load: 定时器周期, 单位:us
 * @retval       none
 */
void timer_reload(timer_module_t *timerx, uint32_t load);

/**
 * @brief        注册定时器中断回调函数
 * @param[in]    timerx: 定时器
 *               只能选择以下一个参数：
 *      @arg      TIMER0
 *      @arg      TIMER1
 *      @arg      TIMER2
 *      @arg      TIMER3
 * @param[in]    callback: 回调函数
 * @retval       none
 */
void timer_callback_register(timer_module_t *timerx, timer_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif