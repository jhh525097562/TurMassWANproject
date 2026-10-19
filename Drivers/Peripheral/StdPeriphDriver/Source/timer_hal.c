/**
 * @file         timer_hal.c
 * @brief        TIMER驱动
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

timer_callback_t timer_callback_pointer[4] = {NULL, NULL, NULL, NULL};

static void timer_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.timer_en = 1;
    } else {
        clk_ctrl.b.timer_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

static uint8_t timer_interrupt_flag_get(timer_module_t *timerx)
{
    volatile timer_mis_u timer_mis = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_mis.data = register_read((uint32_t)&timerx->mis);

    return timer_mis.b.mis;
}

static void timer_int_clear(timer_module_t *timerx)
{
    volatile timer_intclr_u timer_intclr = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_intclr.data     = register_read((uint32_t)&timerx->intclr);
    timer_intclr.b.intclr = 1;
    register_write((uint32_t)&timerx->intclr, timer_intclr.data);
}

void timer_init(timer_module_t *timerx, timer_init_t *param)
{
    volatile timer_load_u timer_load = {.data = 0};
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));
    assert_param(IS_TIMER_MODE(param->timer_mode));
    assert_param(IS_TIMER_PERSCALER(param->prescaler));

    timer_clock_set(ENABLE);
    timer_ctrl.data          = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.size        = 1;
    timer_ctrl.b.pre         = param->prescaler;
    timer_ctrl.b.mode        = 1;
    timer_ctrl.b.oneshot_cnt = param->timer_mode;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);

    timer_load.data          = register_read((uint32_t)&timerx->load);
    timer_load.b.load = param->load;
    register_write((uint32_t)&timerx->load, timer_load.data);

    timer_int_clear(timerx);
}

void timer_deinit(timer_module_t *timerx)
{
    volatile timer_load_u timer_load = {.data = 0};
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_clock_set(ENABLE);
    timer_load.data   = register_read((uint32_t)&timerx->load);
    timer_load.b.load = 0;
    register_write((uint32_t)&timerx->load, timer_load.data);

    timer_ctrl.data           = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.interrupt_en = 0;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);
    timer_clock_set(DISABLE);
}

void timer_enable(timer_module_t *timerx)
{
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_ctrl.data     = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.enable = 1;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);
}

void timer_disable(timer_module_t *timerx)
{
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_ctrl.data     = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.enable = 0;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);
}

void timer_interrupt_enable(timer_module_t *timerx)
{
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_ctrl.data           = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.interrupt_en = 1;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);
}

void timer_interrupt_disable(timer_module_t *timerx)
{
    volatile timer_ctrl_u timer_ctrl = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_ctrl.data           = register_read((uint32_t)&timerx->ctrl);
    timer_ctrl.b.interrupt_en = 0;
    register_write((uint32_t)&timerx->ctrl, timer_ctrl.data);
}

void timer_reload(timer_module_t *timerx, uint32_t load)
{
    volatile timer_load_u timer_load = {.data = 0};

    assert_param(IS_TIMER_PERIPH(timerx));

    timer_load.data          = register_read((uint32_t)&timerx->load);
    timer_load.b.load = load;
    register_write((uint32_t)&timerx->load, timer_load.data);
}

void timer_callback_register(timer_module_t *timerx, timer_callback_t callback)
{
    if (TIMER0 == timerx) {
        timer_callback_pointer[0] = callback;
    } else if (TIMER1 == timerx) {
        timer_callback_pointer[1] = callback;
    } else if (TIMER2 == timerx) {
        timer_callback_pointer[2] = callback;
    } else if (TIMER3 == timerx) {
        timer_callback_pointer[3] = callback;
    }
}

void tim0_irq_handler(void)
{
    if (timer_interrupt_flag_get(TIMER0)) {
        timer_int_clear(TIMER0);
        if (timer_callback_pointer[0]) {
            timer_callback_pointer[0]();
        }
    }
}

void tim1_irq_handler(void)
{
    if (timer_interrupt_flag_get(TIMER1)) {
        timer_int_clear(TIMER1);
        if (timer_callback_pointer[1]) {
            timer_callback_pointer[1]();
        }
    }
}

void tim2_irq_handler(void)
{
    if (timer_interrupt_flag_get(TIMER2)) {
        timer_int_clear(TIMER2);
        if (timer_callback_pointer[2]) {
            timer_callback_pointer[2]();
        }
    }
}

void tim3_irq_handler(void)
{
    if (timer_interrupt_flag_get(TIMER3)) {
        timer_int_clear(TIMER3);
        if (timer_callback_pointer[3]) {
            timer_callback_pointer[3]();
        }
    }
}
