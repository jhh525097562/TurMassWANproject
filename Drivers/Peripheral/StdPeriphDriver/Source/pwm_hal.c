/**
 * @file         pwm_hal.c
 * @brief        PWM驱动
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

#include "tk8620_soc.h"

static void pwm_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    assert_param(IS_FUNCTIONAL_STATE(cmd));

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.ptc_en  = 1;
        clk_ctrl.b.gpio_en = 1;
    } else {
        clk_ctrl.b.ptc_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

/**
 * @brief        PWM初始化
 * @param[in]    pwm: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 * @param[in]    frequency: 频率, 单位:Hz
 * @param[in]    high_duty: 占空比, 单位:%，范围：0~99
 * @retval       none
 */
void pwm_init(pwm_module_t *pwmx, pwm_init_t *param)
{
    uint32_t total_count     = 0;
    uint32_t low_level_count = 0;

    ptc_cntr_u ptc_cntr = {.data = 0};
    ptc_hrc_u  ptc_hrc  = {.data = 0};
    ptc_lrc_u  ptc_lrc  = {.data = 0};

    /* Check the parameters */
    assert_param(IS_PWM_PERIPH(pwmx));
    assert_param(IS_PWM_DUTY(param->high_duty));

    total_count = SystemCoreClock / param->freq;
    if (param->high_duty < 100) {
        low_level_count = total_count * (100 - param->high_duty) / 100;
    } else {
        low_level_count = 0;
    }

    pwm_clock_set(ENABLE);

    ptc_cntr.data   = register_read((uint32_t)&pwmx->cntr);
    ptc_cntr.b.cntr = 0;
    register_write((uint32_t)&pwmx->cntr, ptc_cntr.data);

    ptc_hrc.data  = register_read((uint32_t)&pwmx->hrc);
    ptc_hrc.b.hrc = low_level_count;
    register_write((uint32_t)&pwmx->hrc, ptc_hrc.data);

    ptc_lrc.data  = register_read((uint32_t)&pwmx->lrc);
    ptc_lrc.b.lrc = total_count;
    register_write((uint32_t)&pwmx->lrc, ptc_lrc.data);
}

/**
 * @brief        PWM去初始化
 * @param[in]    pwmx: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 * @retval       none
 */
void pwm_deinit(pwm_module_t *pwmx)
{
    /* Check the parameters */
    assert_param(IS_PWM_PERIPH(pwmx));

    pwm_clock_set(DISABLE);
}

/**
 * @brief        使能PWM
 * @param[in]    pwm: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 * @return       none
 */
void pwm_enable(pwm_module_t *pwmx)
{
    ptc_cntr_u ptc_cntr = {.data = 0};
    ptc_ctrl_u ptc_ctrl = {.data = 0};

    /* Check the parameters */
    assert_param(IS_PWM_PERIPH(pwmx));

    ptc_cntr.data   = register_read((uint32_t)&pwmx->cntr);
    ptc_cntr.b.cntr = 0;
    register_write((uint32_t)&pwmx->cntr, ptc_cntr.data);

    ptc_ctrl.data = register_read((uint32_t)&pwmx->ctrl);
    ptc_ctrl.b.oe = 1;
    ptc_ctrl.b.en = 1;
    register_write((uint32_t)&pwmx->ctrl, ptc_ctrl.data);
}

/**
 * @brief        禁能PWM
 * @param[in]    pwm: PWM外设
 *               只能选择以下一个参数：
 *      @arg      PWM0
 *      @arg      PWM1
 *      @arg      PWM2
 * @return       none
 */
void pwm_disable(pwm_module_t *pwmx)
{
    ptc_ctrl_u ptc_ctrl = {.data = 0};

    /* Check the parameters */
    assert_param(IS_PWM_PERIPH(pwmx));

    ptc_ctrl.data = register_read((uint32_t)&pwmx->ctrl);
    ptc_ctrl.b.oe = 0;
    ptc_ctrl.b.en = 0;
    register_write((uint32_t)&pwmx->ctrl, ptc_ctrl.data);
}
