/**
 * @file         exti_hal.h
 * @brief        EXTI（外部中断接口）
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
#ifndef __EXTI_HAL_H__
#define __EXTI_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

#define IS_EXTI_TYPE(TYPE)       (((TYPE) < EXTI_TYPE_MAX))
#define IS_EXTI_CHANNEL(CHANNEL) ((CHANNEL) < EXTI_CH_MAX)
#define IS_EXTI_LEVEL_TIME(TIME) ((TIME) < 16)

typedef enum exti_type {
    EXTI_TYPE_LOW     = 0, /*!< EXTI低电平触发 */
    EXTI_TYPE_HIGH    = 1, /*!< EXTI高电平触发 */
    EXTI_TYPE_FALLING = 2, /*!< EXTI下降沿触发 */
    EXTI_TYPE_RISING  = 3, /*!< EXTI上升沿触发 */
    EXTI_TYPE_MAX,
} exti_type_e;

typedef enum exti_channel {
    EXTI_CH0 = 0, /*!< EXTI中断线0 */
    EXTI_CH1,     /*!< EXTI中断线1 */
    EXTI_CH2,     /*!< EXTI中断线2 */
    EXTI_CH3,     /*!< EXTI中断线3 */
    EXTI_CH4,     /*!< EXTI中断线4 */
    EXTI_CH5,     /*!< EXTI中断线5 */
    EXTI_CH6,     /*!< EXTI中断线6 */
    EXTI_CH7,     /*!< EXTI中断线7 */
    EXTI_CH_MAX,
} exti_channel_e;

typedef struct
{
    exti_channel_e channel;
    exti_type_e    type;
    uint32_t       hold_time; /* 单位:ms */
} exti_init_t;

typedef void (*exti_callback_t)(void);

/* function declarations */

/**
 * @brief        EXIT边沿触发初始化
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI中断线号
 * @param[in]    type: 边沿触发类型， 类型 exti_type
 *               只能选择以下一个参数：
 *    @arg        EXTI_TYPE_FALLING: 下降沿触发
 *    @arg        EXTI_TYPE_RISING:  上升沿触发
 * @retval       none
 */
void exti_init(exti_init_t *param);

/**
 * @brief        复位EXTI
 * @retval       none
 */
void exti_deinit(void);

/**
 * @brief        EXTI线x中断使能
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       none
 */
void exti_interrupt_enable(exti_channel_e channel);

/**
 * @brief        EXTI线x中断禁能
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       none
 */
void exti_interrupt_disable(exti_channel_e channel);

/**
 * @brief        注册EXTI中断回调函数
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg       EXTI_x (x=0..7): EXTI channel x
 * @param[in]    callback: 回调函数
 * @retval       none
 */
void exti_callback_register(exti_channel_e channel, exti_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif
