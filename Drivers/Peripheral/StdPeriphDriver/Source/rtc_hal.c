/**
 ******************************************************************************
 * @file    rtc_hal.c
 * @author  Tao-Link Application Team
 * @brief   HAL module driver.
 *
 */

#include "rtc_hal.h"
#include "tk8620.h"

rtc_callback_t rtc_callback_pointer = NULL;

void rtc_start(void)
{
    SYSCTRL->clk_ctrl.b.rtc_en = 1;
    RTC->ctrl.data             = 1;
}

/**
 * @brief        获取RTC计数器当前值
 * @return       uint32_t: 当前RTC计数器值
 */
uint32_t rtc_time_get(void)
{
    return RTC->data.b.data;
}

/**
 * @brief        获取当前RTC中断状态
 * @retval       ITStatus: SET or RESET
 */
static uint8_t rtc_interrupt_flag_get(void)
{
    return RTC->mis.b.mis;
}

/**
 * @brief        清空RTC中断状态
 * @retval       none
 */

void rtc_interrupt_flag_clear(void)
{
    RTC->icr.b.icr = 1;
}

/**
 * @brief        设置闹钟值及相应的回调函数
 * @param[in]    alarm: 闹钟值， 单位: 1/32768 s
 * @param[in]    callback: 回调函数, 当达到设置的闹钟值后，执行回调函数。
 * @retval       none
 */
void rtc_alarm_set(uint32_t alarm, rtc_callback_t callback)
{
    rtc_callback_pointer = callback;
    RTC->imsc.b.imsc     = 1;
    RTC->match.b.match   = RTC->data.b.data + alarm;
}

/**
 * @brief  Handle Alarm interrupt request.
 * @param  hrtc RTC handle
 * @retval None
 */
void rtc_irq_handler(void)
{
    if (0 != rtc_interrupt_flag_get()) {
        rtc_interrupt_flag_clear();
        if (rtc_callback_pointer) {
            rtc_callback_pointer();
        }
    }
}

/************************ (C) COPYRIGHT Tao-Link *****END OF FILE****/
