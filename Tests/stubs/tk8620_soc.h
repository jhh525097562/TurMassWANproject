#ifndef TEST_TK8620_SOC_H
#define TEST_TK8620_SOC_H
#include <stdbool.h>
#include <stdint.h>

enum { TIMER1 = 1, TIMER2, TIMER_CNTMODE_ONESHOT };
typedef struct {
    unsigned prescaler;
    uint32_t load;
    unsigned timer_mode;
} timer_init_t;
uint64_t SysTimer_GetLoadValue(void);
void delay_ms(uint32_t ms);
void timer_disable(unsigned timer);
void timer_enable(unsigned timer);
void timer_init(unsigned timer, timer_init_t *config);
void timer_callback_register(unsigned timer, void (*callback)(void));
#endif
