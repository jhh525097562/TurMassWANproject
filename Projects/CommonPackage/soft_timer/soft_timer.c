
#include <stdio.h>
#include <string.h>

#include "tk86xx_mid.h"
#include "tk8620.h"
#include "timer_hal.h"
#include "eclic_hal.h"
#include "soft_timer.h"

static void soft_timer_callback(void);

soft_timer_event_t g_timer_event[MAX_TIMER_EVENT_NUM];

int soft_timer_init(uint8_t timer_index)
{
    timer_module_t *TIMERx[] = {TIMER0, TIMER1, TIMER2, TIMER3};
    timer_module_t *Timer    = NULL;
    timer_init_t    timer_init_param;
    if (timer_index > 3) {
        //tk_printf("ERR: unknown timer!\r\n");
        return -1;
    }

    Timer = TIMERx[timer_index];

    /*timer init*/
    timer_init_param.timer_mode = TIMER_CNTMODE_WRAPPING;
    timer_init_param.load = 2000;
    timer_init_param.prescaler = 1;
    timer_init(Timer, &timer_init_param);
    timer_callback_register(Timer, soft_timer_callback);
    timer_enable(Timer);

    eclic_irq_enable((TIMER0_IRQn + timer_index), 0, 1);
    eclic_global_interrupt_enable();

    for (int i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        g_timer_event[i].timer_value    = TIMER_INIT_VALUE;
        g_timer_event[i].timer_callback = NULL;
        g_timer_event[i].param          = NULL;
    }

    return 0;
}

static void soft_timer_callback(void)
{
    uint8_t i;
    for (i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        if (g_timer_event[i].timer_value != TIMER_INIT_VALUE && g_timer_event[i].timer_value > 0) {
            g_timer_event[i].timer_value--;
        }
    }
}

void soft_timer_handle(void)
{
    uint8_t i;
    for (i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        if (g_timer_event[i].timer_value == 0) {
            g_timer_event[i].timer_callback(g_timer_event[i].param);
            g_timer_event[i].timer_value    = TIMER_INIT_VALUE;
            g_timer_event[i].timer_callback = NULL;
            g_timer_event[i].param          = NULL;
        }
    }
}

uint8_t soft_timer_start(uint32_t timer_value, soft_timer_callback_f timer_callback, soft_timer_active_mode_e mode, void *param)
{
    uint8_t i;
    for (i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        if (g_timer_event[i].timer_callback == timer_callback) {
            if (mode == TIMER_RESET_ACTIVE) {
                g_timer_event[i].timer_value    = timer_value;
                g_timer_event[i].timer_callback = timer_callback;
                g_timer_event[i].param          = param;
            }
            return 1;
        }
    }

    for (i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        if (g_timer_event[i].timer_value == TIMER_INIT_VALUE) {
            g_timer_event[i].timer_value    = timer_value;
            g_timer_event[i].timer_callback = timer_callback;
            g_timer_event[i].param          = param;
            return 1;
        }
    }

    return 0;
}

void soft_timer_stop(soft_timer_callback_f timer_callback)
{
    uint8_t i;
    for (i = 0; i < MAX_TIMER_EVENT_NUM; i++) {
        if (g_timer_event[i].timer_callback == timer_callback) {
            g_timer_event[i].timer_value    = TIMER_INIT_VALUE;
            g_timer_event[i].timer_callback = NULL;
            g_timer_event[i].param          = NULL;
            return;
        }
    }
}
