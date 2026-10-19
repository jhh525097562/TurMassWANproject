/**
 * @file         exti_hal.c
 * @brief        EXTI（外部中断接口）驱动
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

#ifdef DRIVER_MODULE_ENABLED_EXTI

static exti_callback_t exti_callback_pointer[EXTI_CHANNEL_NUM] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};

static void exti_clock_enable(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (cmd == ENABLE) {
        clk_ctrl.b.extint_en = 1;
    } else {
        clk_ctrl.b.extint_en = 0;
    }

    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

static void exti_set_trigger_type(exti_channel_e channel, exti_type_e type)
{
    uint32_t    index = 0;
    exti_ctrl_u ctrl  = {.data = 0};

    ctrl.data = register_read((uint32_t)&EXTI->ctrl);
    index     = (8 + (channel << 1));
    ctrl.data &= (~(0x03 << index));
    ctrl.data |= (type << index);
    register_write((uint32_t)&EXTI->ctrl, ctrl.data);
}

static void exti_set_level_time(exti_channel_e channel, uint8_t hold_time)
{
    exit_cnt_u cnt     = {.data = 0};
    uint32_t   hold_ms = 0;

    hold_ms  = hold_time & 0x0f;
    cnt.data = (((SystemCoreClock / 1000) - 1) << 4) | hold_ms;

    register_write((uint32_t)&EXTI->cnt[channel], cnt.data);
}

/**
 * @brief        EXIT电平触发初始化
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI line x
 * @param[in]    type: 电平触发类型， 类型 exti_type
 *               只能选择以下一个参数：
 *    @arg        EXTI_TYPE_LOW:  低电平触发
 *    @arg        EXTI_TYPE_HIGH: 高电平触发
 * @param[in]    hold_time:  电平触发保持时间, 单位 : ms
 *               参数范围为：
 *    @arg       范围 : 0~15ms
 * @retval       none
 */
void exti_init(exti_init_t *param)
{
    assert_param(IS_EXTI_CHANNEL(param->channel));
    assert_param(IS_EXTI_TYPE(param->type));
    assert_param(IS_EXTI_LEVEL_TIME(param->hold_time));

    exti_clock_enable(ENABLE);

    exti_set_trigger_type(param->channel, param->type);
    if ((EXTI_TYPE_LOW == param->type) || (EXTI_TYPE_HIGH == param->type)) {
        exti_set_level_time(param->channel, param->hold_time);
    }
}

/**
 * @brief        复位EXTI
 * @retval       none
 */
void exti_deinit(void)
{
    exti_clock_enable(DISABLE);
}

/**
 * @brief        EXTI线x中断使能
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       none
 */
void exti_interrupt_enable(exti_channel_e channel)
{
    exti_ctrl_u exti_ctrl = {.data = 0};

    exti_ctrl.data        = register_read((uint32_t)&EXTI->ctrl);
    exti_ctrl.b.intctl_en = 1;
    exti_ctrl.b.en |= (1 << channel) & 0xff;
    register_write((uint32_t)&EXTI->ctrl, exti_ctrl.data);
}

/**
 * @brief        EXTI线x中断禁能
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       none
 */
void exti_interrupt_disable(exti_channel_e channel)
{
    exti_ctrl_u exti_ctrl = {.data = 0};

    exti_ctrl.data = register_read((uint32_t)&EXTI->ctrl);
    exti_ctrl.b.en &= ~((1 << channel) & 0xff);

    if (!(exti_ctrl.data & 0xFF)) {
        exti_ctrl.b.intctl_en = 0;
    }
    register_write((uint32_t)&EXTI->ctrl, exti_ctrl.data);
}

/**
 * @brief        get EXTI channel flag when the interrupt flag is set
 * @param[in]    channel: EXTI channel number, refer to exti_channel
 *              only one parameter can be selected which is shown as below:
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       ITStatus: status of flag (RESET or SET)
 */
static init_status_e exti_interrupt_flag_get(exti_channel_e channel)
{
    init_status_e ret    = RESET;
    exti_status_u status = {.data = 0};

    status.data = register_read((uint32_t)&EXTI->status);
    if (READ_BIT(status.data, BIT(channel))) {
        ret = SET;
    } else {
        ret = RESET;
    }
    return ret;
}

/**
 * @brief        clear EXTI channel pending flag
 * @param[in]    channel: EXTI channel number, refer to exti_channel
 *              only one parameter can be selected which is shown as below:
 *    @arg        EXTI_x (x=0..7): EXTI channel x
 * @retval       none
 */
static void exti_interrupt_flag_clear(enum exti_channel channel)
{
    exti_status_u status = {.data = 0};

    status.data = register_read((uint32_t)&EXTI->status);
    status.b.int_status |= (1 << channel);
    register_write((uint32_t)&EXTI->status, status.data);
}

/**
 * @brief        注册EXTI中断回调函数
 * @param[in]    channel: EXTI中断线号, 类型 exti_channel
 *               只能选择以下一个参数：
 *    @arg       EXTI_x (x=0..7): EXTI channel x
 * @param[in]    callback: 回调函数
 * @retval       none
 */
void exti_callback_register(exti_channel_e channel, exti_callback_t callback)
{
    exti_callback_pointer[channel] = callback;
}

static void exti_irq_handler(enum exti_channel channel)
{
    init_status_e status = exti_interrupt_flag_get(channel);
    if (status && exti_callback_pointer[channel]) {
        exti_interrupt_flag_clear(channel);
        if (exti_callback_pointer[channel] != NULL) {
            exti_callback_pointer[channel]();
        }
    }
}

/**
 * @brief        EXTI0中断函数
 */
void exti0_irq_handler(void)
{
    exti_irq_handler(EXTI_CH0);
}

/**
 * @brief        EXTI1中断函数
 */
void exti1_irq_handler(void)
{
    exti_irq_handler(EXTI_CH1);
}

/**
 * @brief        EXTI2中断函数
 */
void exti2_irq_handler(void)
{
    exti_irq_handler(EXTI_CH2);
}

/**
 * @brief        EXTI3中断函数
 */
void exti3_irq_handler(void)
{
    exti_irq_handler(EXTI_CH3);
}

/**
 * @brief        EXTI4中断函数
 */
void exti4_irq_handler(void)
{
    exti_irq_handler(EXTI_CH4);
}

/**
 * @brief        EXTI5中断函数
 */
void exti5_irq_handler(void)
{
    exti_irq_handler(EXTI_CH5);
}

/**
 * @brief        EXTI6中断函数
 */
void exti6_irq_handler(void)
{
    exti_irq_handler(EXTI_CH6);
}

/**
 * @brief        EXTI7中断函数
 */
void exti7_irq_handler(void)
{
    exti_irq_handler(EXTI_CH7);
}

#endif
