/**
 * @file         eclic_hal.c
 * @brief        ECLIC驱动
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

#include "tk8620_soc.h"

/**
 * @brief        设置优先级组
 * @param[in]    prigroup: 指定优先级组
 *    @arg        ECLIC_PRIGROUP_LEVEL0_PRIO3
 *    @arg        ECLIC_PRIGROUP_LEVEL1_PRIO2
 *    @arg        ECLIC_PRIGROUP_LEVEL2_PRIO1
 *    @arg        ECLIC_PRIGROUP_LEVEL3_PRIO0
 * @retval       none
 */
void eclic_priority_group_set(uint32_t prigroup)
{
	ECLIC_SetCfgNlbits(prigroup);
}

/**
 * @brief        使能ECLIC的中断
 * @param[in]    source: 中断请求，详见枚举类型 IRQn_Type
 * @param[in]    level: 需要设置的级别值（最大为7，具体取决于优先级组）
 * @param[in]    priority: 需要设置的优先级值（最大为7，具体取决于优先级组）
 * @retval       none
 */
void eclic_irq_enable(uint32_t source, uint8_t level, uint8_t priority)
{
	ECLIC_SetLevelIRQ(source, level);
	ECLIC_SetPriorityIRQ(source, priority);
	ECLIC_EnableIRQ(source);
}

/**
 * @brief        禁能ECLIC的中断
 * @param[in]    source: 中断请求，详见枚举类型 IRQn_Type
 * @retval       none
 */
void eclic_irq_disable(uint32_t source)
{
	ECLIC_DisableIRQ(source);
}

