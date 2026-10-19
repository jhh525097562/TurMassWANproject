#ifndef __MISC_H__
#define __MISC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620_soc.h"
#include "gpio_hal.h"

/** @addtogroup MISC_Exported_Functions
 * @{
 */
#define MAX_PROBES               10
#define MAX_FUNCTION_NAME_LENGTH 32
#define MAX_NESTING_LEVEL        10

typedef struct {
    char     function_name[MAX_FUNCTION_NAME_LENGTH];
    uint32_t calls;
    uint64_t total_time;
    uint32_t min_time;
    uint32_t max_time;
    uint32_t nesting_level;
} ProbeResult;

typedef struct {
    uint32_t start_time;
    uint32_t wait_duration;
    bool     is_waiting;
} WaitTimer;

__WEAK void assert_failed(const uint8_t *expr, const uint8_t *file, uint32_t line);

/* PTC2实现 */
void delay_us(uint32_t nus);
void delay_ms(uint32_t nms);

/* PTC3实现 */
void     timer_meas_start(void);
uint32_t timer_meas_end(void);

/**
 * @brief        获取启动模式。0-正常启动，1-GPIO唤醒，2-定时唤醒，3-无线唤醒
 */
uint8_t pwr_manager_startup_mode_get(void);

/**
 * @brief        设置休眠时的IO状态
 */
void ioout_set(gpio_pin_e io_idx, uint8_t level);

/**
 * @brief        休眠醒来后，保持IO状态，不受GPIO外设配置影响
 */
void gpio_keep_set(fun_state_e state);

void time_probe_start(const char *func_name);
void time_probe_end(const char *func_name);
void print_all_probe_times(void);
void init_wait_timer(WaitTimer *timer, uint32_t duration_us);
bool non_blocking_wait(WaitTimer *timer);
void reset_probe_times(void);

#ifdef __cplusplus
}
#endif

#endif
