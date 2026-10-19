/**
 * @file         rtc_hal.h
 * @brief        RTC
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

#ifndef __RTC_HAL_H__
#define __RTC_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <time.h>

typedef void (*rtc_callback_t)(void);

/**
 * @brief        RTC启动
 * @retval       none
 */
void rtc_start(void);

/**
 * @brief        获取RTC计数器当前值
 * @return       uint32_t: 当前RTC计数器值
 */
uint32_t rtc_time_get(void);

/**
 * @brief        设置闹钟值及回调函数
 * @param[in]    alarm: 闹钟值， 单位: 1/32768 s
 * @param[in]    callback: 回调函数, 当达到设置的闹钟值后，执行回调函数。
 * @retval       none
 */
void rtc_alarm_set(uint32_t alarm, rtc_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif
