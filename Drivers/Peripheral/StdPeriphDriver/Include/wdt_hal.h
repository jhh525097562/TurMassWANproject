/**
 * @file         wdt_hal.h
 * @brief        看门狗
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

#ifndef __WDT_HAL_H__
#define __WDT_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

#define IS_WDT_MODE(MODE) (((MODE) == COUNT_MODE) || ((MODE) == RESET_MODE))

typedef enum {
    COUNT_MODE = 0, /*!< 看门狗中断触发后，不重启模式 */
    RESET_MODE = 1, /*!< 看门狗中断触发后，重启模式 */
} wdt_mode_e;

typedef struct {
    uint32_t   count; /* 看门狗计数值，单位：ms */
    wdt_mode_e mode;
} wdt_init_t;

typedef void (*wdt_callback_t)(void);

/**
 * @brief        看门狗初始化
 * @param[in]    count: 看门狗计数值, 单位 : ms
 * @param[in]    mode: 0 : 关闭重启功能; else : 打开重启功能
 * @retval       none
 */
void wdt_init(wdt_init_t *param);

/**
 * @brief        看门狗反初始化
 * @retval       none
 */
void wdt_deinit(void);

/**
 * @brief        设置看门狗使能
 * @retval       none
 */
void wdt_enable(void);

/**
 * @brief        设置看门狗禁能
 * @retval       none
 */
void wdt_disable(void);

/**
 * @brief        喂狗
 * @retval       none
 */
void wdt_feed(void);

/**
 * @brief        注册看门狗超时回调函数
 * @param[in]    callback: 回调函数
 * @retval       none
 */
void wdt_callback_register(wdt_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif
