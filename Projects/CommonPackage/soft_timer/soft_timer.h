#ifndef __SOFT_TIMER_H__
#define __SOFT_TIMER_H__

#include "timer_hal.h"

#define MAX_TIMER_EVENT_NUM 10
#define TIMER_INIT_VALUE    0xFFFFFFFF

typedef void (*soft_timer_callback_f)(void *param);

typedef enum
{
    TIMER_RESET_ACTIVE,
    TIMER_CONTINUE_ACTIVE,
} soft_timer_active_mode_e;

typedef struct
{
    uint32_t              timer_value;
    soft_timer_callback_f timer_callback;
    void                 *param;
} soft_timer_event_t;

int     soft_timer_init(uint8_t timer_index);
uint8_t soft_timer_start(uint32_t timer_value, soft_timer_callback_f timer_callback, soft_timer_active_mode_e mode, void *param);
void    soft_timer_stop(soft_timer_callback_f timer_callback);
void    soft_timer_handle(void);
#endif