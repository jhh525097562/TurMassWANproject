/**
 * @file         eclic_hal.h
 * @brief        改进型内核中断控制器(ECLIC)
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-20
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-20 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#ifndef __ECLIC_HAL_H__
#define __ECLIC_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

/* 首先判断级别（Level），Level 数字值越大的中断源，其仲裁优先级越高。
 * 如果 Level 相等，则其次判断优先级（Priority），Priority 数字值越大的中断源，其仲裁优先级越高。
 * 如果 Level 和 Priority 都相等，则再次判断判断中断 ID，中断 ID 越大的中断源，其仲裁优先级越高。
 */

/* constants definitions */
#define ECLIC_PRIGROUP_LEVEL0_PRIO3    (0) /*!< 0位用于级别（Level），3位用于优先级（Priority） */
#define ECLIC_PRIGROUP_LEVEL1_PRIO2    (1) /*!< 1位用于级别（Level），2位用于优先级（Priority） */
#define ECLIC_PRIGROUP_LEVEL2_PRIO1    (2) /*!< 2位用于级别（Level），1位用于优先级（Priority） */
#define ECLIC_PRIGROUP_LEVEL3_PRIO0    (3) /*!< 3位用于级别（Level），0位用于优先级（Priority） */

/* 使能全局中断 */
#define eclic_global_interrupt_enable  __enable_irq
/* 禁能全局中断 */
#define eclic_global_interrupt_disable __disable_irq

/* function declarations */

/**
 * @brief        设置优先级组
 * @param[in]    prigroup: 指定优先级组
 *    @arg        ECLIC_PRIGROUP_LEVEL0_PRIO3
 *    @arg        ECLIC_PRIGROUP_LEVEL1_PRIO2
 *    @arg        ECLIC_PRIGROUP_LEVEL2_PRIO1
 *    @arg        ECLIC_PRIGROUP_LEVEL3_PRIO0
 * @retval       none
 */
void eclic_priority_group_set(uint32_t prigroup);

/**
 * @brief        使能ECLIC的中断
 * @param[in]    source: 中断请求，详见枚举类型 IRQn_Type
 * @param[in]    level: 需要设置的级别值（最大为7，具体取决于优先级组）
 * @param[in]    priority: 需要设置的优先级值（最大为7，具体取决于优先级组）
 * @retval       none
 */
void eclic_irq_enable(uint32_t source, uint8_t level, uint8_t priority);

/**
 * @brief        禁能ECLIC的中断
 * @param[in]    source: 中断请求，详见枚举类型 IRQn_Type
 * @retval       none
 */
void eclic_irq_disable(uint32_t source);

#ifdef __cplusplus
}
#endif

#endif