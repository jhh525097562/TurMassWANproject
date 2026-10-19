/**
 * @file         watchdog_hal.c
 * @brief        看门狗驱动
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

#define WDT_WRITE_EN  0x1ACCE551
#define WDT_WRITE_DIS 0x00000000

static uint32_t       wdt_load_value = 0;
static wdt_callback_t wdt_callback   = NULL;

static void wdt_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.wdt_en = 1;
    } else {
        clk_ctrl.b.wdt_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

/**
 * @brief        配置看门狗参数
 * @param[in]    count: 看门狗计数值, 单位 : ms
 * @param[in]    mode: 0 : 关闭重启功能; else : 打开重启功能
 * @retval       none
 */
void wdt_init(wdt_init_t *param)
{
    wdt_ctrl_u wdt_ctrl = {.data = 0};

    assert_param(IS_WDT_MODE(param->mode));
    assert_param(param->count > 0);

    wdt_clock_set(ENABLE);

    register_write((uint32_t)&WDT->lock, WDT_WRITE_EN);

    if (COUNT_MODE == param->mode) {
        wdt_load_value = (param->count * (SystemCoreClock / 1000));
    } else if (RESET_MODE == param->mode) {
        wdt_load_value = (param->count * (SystemCoreClock / 1000)) >> 1;
    }
    register_write((uint32_t)&WDT->load, wdt_load_value);

    wdt_ctrl.data = register_read((uint32_t)&WDT->ctrl);
    if (COUNT_MODE == param->mode) {
        wdt_ctrl.b.resen = 0;
        wdt_ctrl.b.inten = 1;
    } else if (RESET_MODE == param->mode) {
        wdt_ctrl.b.resen = 1;
        wdt_ctrl.b.inten = 0;
    }
    register_write((uint32_t)&WDT->ctrl, wdt_ctrl.data);

    register_write((uint32_t)&WDT->lock, WDT_WRITE_DIS);
}

void wdt_deinit(void)
{
    wdt_clock_set(DISABLE);
}

/**
 * @brief        看门狗使能
 * @retval       none
 */
void wdt_enable(void)
{
    wdt_ctrl_u wdt_ctrl = {.data = 0};
    wdt_ctrl.data       = register_read((uint32_t)&WDT->ctrl);
    wdt_ctrl.b.inten    = 1;

    register_write((uint32_t)&WDT->lock, WDT_WRITE_EN);
    register_write((uint32_t)&WDT->ctrl, wdt_ctrl.data);
    register_write((uint32_t)&WDT->lock, WDT_WRITE_DIS);
}

/**
 * @brief        看门狗禁能
 * @retval       none
 */
void wdt_disable(void)
{
    wdt_ctrl_u wdt_ctrl = {.data = 0};
    wdt_ctrl.b.resen    = 0;
    wdt_ctrl.b.inten    = 0;

    register_write((uint32_t)&WDT->lock, WDT_WRITE_EN);
    register_write((uint32_t)&WDT->ctrl, wdt_ctrl.data);
    register_write((uint32_t)&WDT->lock, WDT_WRITE_DIS);
}

/**
 * @brief        喂狗
 * @retval       none
 */
void wdt_feed(void)
{
    register_write((uint32_t)&WDT->lock, WDT_WRITE_EN);
    register_write((uint32_t)&WDT->load, wdt_load_value);
    register_write((uint32_t)&WDT->lock, WDT_WRITE_DIS);
}

/**
 * @brief        get watchdog IT status
 * @param[in]    none
 * @return       ITStatus: SET or RESET
 */
static init_status_e wdt_flag_get(void)
{
    init_status_e status  = RESET;
    wdt_mis_u     wdt_mis = {.data = 0};

    wdt_mis.data = register_read((uint32_t)&WDT->mis);
    if (wdt_mis.b.mis) {
        status = SET;
    } else {
        status = RESET;
    }

    return status;
}

/**
 * @brief        clear interrupt state of watchdog
 * @param[in]    none
 * @return       none
 */
static void wdt_flag_clear(void)
{
    wdt_intclr_u wdt_intclr = {.data = 0};

    register_write((uint32_t)&WDT->lock, WDT_WRITE_EN);

    wdt_intclr.data     = register_read((uint32_t)&WDT->intclr);
    wdt_intclr.b.intclr = 1;
    register_write((uint32_t)&WDT->intclr, wdt_intclr.data);

    register_write((uint32_t)&WDT->lock, WDT_WRITE_DIS);
}

/**
 * @brief        注册看门狗中断回调函数
 * @param[in]    callback: 回调函数
 * @retval       none
 */
void wdt_callback_register(wdt_callback_t callback)
{
    wdt_callback = callback;
}

/**
 * @brief        看门狗中断
 * @retval       none
 */
void wdt_irq_handler(void)
{
    if (SET == wdt_flag_get()) {
        wdt_flag_clear();
        if (wdt_callback) {
            wdt_callback();
        }
    }
}
