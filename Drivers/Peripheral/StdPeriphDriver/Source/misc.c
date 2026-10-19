
/**
 * @file misc.c
 * @version v1.0.0
 *
 * @copyright
 */

#include <stdio.h>
#include "tk8620_soc.h"

/** @addtogroup
 * @{
 */

/** @defgroup MISC MISC
 * @brief MISC driver modules
 * @{
 */

#ifdef DRIVER_MODULE_ENABLED_MISC

/**
 * @brief  when driver Interface parameter check failed, it will call assert_failed .
 * @param  expr specifies The expression of parameter check.
 * @param  file specifies source file name of the expression.
 * @param  line specifies source line number of the expression.
 */
__WEAK void assert_failed(const uint8_t *expr, const uint8_t *file, uint32_t line)
{
    printf("assertion failed: `%s` at %s:%d\r\n", expr, file, (int)line);
    while (1) {
    }
}

/**
 * @brief  Function of delay nus.
 * @param  nus specifies Delay number of us.
 */
void delay_us(uint32_t nus)
{
    uint64_t temp     = 0;
    uint64_t cmpvalue = 0;

    cmpvalue = SysTimer_GetLoadValue() + nus * (SystemCoreClock / 1000000);

    do {
        temp = SysTimer_GetLoadValue();
    } while (temp < cmpvalue); // waiting time arrives
}

/**
 * @brief  Function of delay nms.
 * @param  nms specifies Delay number of ms.
 */
void delay_ms(uint32_t nms)
{
    uint64_t temp     = 0;
    uint64_t cmpvalue = 0;

    cmpvalue = SysTimer_GetLoadValue() + nms * (SystemCoreClock / 1000);

    do {
        temp = SysTimer_GetLoadValue();
    } while (temp < cmpvalue); // waiting time arrives
}

void timer_meas_start(void)
{
    ptc_ctrl_u ptc_ctrl = {.data = 0};
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data     = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    clk_ctrl.b.ptc_en = 1;
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);

    ptc_ctrl.data = register_read((uint32_t)&PTC3->ctrl);

    ptc_ctrl.b.en   = 1;
    ptc_ctrl.b.elck = 0;
    ptc_ctrl.b.nec  = 0;
    ptc_ctrl.b.oe   = 0;

    register_write((uint32_t)&PTC3->cntr, 0);
    register_write((uint32_t)&PTC3->hrc, 0xfffffffe);
    register_write((uint32_t)&PTC3->lrc, 0xffffffff);
    register_write((uint32_t)&PTC3->ctrl, ptc_ctrl.data);
}

uint32_t timer_meas_end(void)
{
    uint32_t   mus      = 0;
    ptc_ctrl_u ptc_ctrl = {.data = 0};

    mus           = register_read((uint32_t)&PTC3->cntr) / (SystemCoreClock / 1000000);
    ptc_ctrl.data = register_read((uint32_t)&PTC3->ctrl);
    ptc_ctrl.b.en = 0;
    register_write((uint32_t)&PTC3->ctrl, ptc_ctrl.data);
    return mus;
}

uint8_t pwr_manager_startup_mode_get(void)
{
    uint8_t startup_mode = 0;

    ao_ob_u     ao_ob     = {.data = 0};
    ao_ctrl10_u ao_ctrl10 = {.data = 0};
    ao_ctrl11_u ao_ctrl11 = {.data = 0};

    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);
    if ((ao_ctrl11.data >> 27) & 0x01) { // 执行过软复位，则直接返回0，代表normal start
        startup_mode = 0;
    } else {
        ao_ob.data     = register_read((uint32_t)&AO->ao_ob);
        ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);

        // 0 for noramal start, 1 for gpio startup, 2 for timer wakeup, 3 for wireless wakeup
        // 补充说明：该寄存器为硬件寄存器，只有上电或硬复位后才会是0，其他时候一直保存着最后的启动模式，无法通过软件修改
        startup_mode = ao_ob.b.wakeup_type;
        if (startup_mode == 0x2) {
            startup_mode += ao_ctrl10.data & 0x01; // 1 for wireless startup, 0 for others
        }
    }

    return startup_mode;
}

// output value set
void ioout_set(gpio_pin_e io_idx, uint8_t level)
{
    ao_ctrl5_u ao_ctrl5 = {.data = 0};

    if (io_idx >= GPIO_PIN_MAX) {
        return;
    }

    ao_ctrl5.data = register_read((uint32_t)&AO->ao_ctrl5);
    if (level) {
        ao_ctrl5.b.gpio_i |= (1 << io_idx);
    } else {
        ao_ctrl5.b.gpio_i &= ~(1 << io_idx);
    }
    register_write((uint32_t)&AO->ao_ctrl5, ao_ctrl5.data);
}

void gpio_keep_set(fun_state_e state)
{
    ao_ctrl7_u ao_ctrl7 = {.data = 0};

    ao_ctrl7.data = register_read((uint32_t)&AO->ao_ctrl7);
    if (ENABLE == state) {
        ao_ctrl7.b.gpio_keep = 0x1;
    } else {
        ao_ctrl7.b.gpio_keep = 0x0;
    }
    register_write((uint32_t)&AO->ao_ctrl7, ao_ctrl7.data);
}

static ProbeResult probe_results[MAX_PROBES];
static uint8_t     probe_index = 0;
static uint32_t    start_times[MAX_NESTING_LEVEL];
static uint8_t     current_nesting_level = 0;

void time_probe_start(const char *func_name)
{
    if (current_nesting_level < MAX_NESTING_LEVEL) {
        start_times[current_nesting_level] = (SysTimer_GetLoadValue() >> 5) & 0xFFFFFFFF;
        current_nesting_level++;
    } else {
        printf("Warning: Maximum nesting level reached. Cannot start new probe.\n");
    }
}

void time_probe_end(const char *func_name)
{
    if (current_nesting_level > 0) {
        current_nesting_level--;
        uint32_t end_time   = (SysTimer_GetLoadValue() >> 5) & 0xFFFFFFFF;
        uint32_t start_time = start_times[current_nesting_level];
        uint32_t duration   = (end_time >= start_time) ? (end_time - start_time) : (UINT32_MAX - start_time + end_time);

        if (probe_index < MAX_PROBES) {
            int i;
            for (i = 0; i < probe_index; i++) {
                if (strcmp(probe_results[i].function_name, func_name) == 0 &&
                    probe_results[i].nesting_level == current_nesting_level) {
                    break;
                }
            }

            if (i == probe_index) {
                strncpy(probe_results[i].function_name, func_name, MAX_FUNCTION_NAME_LENGTH - 1);
                probe_results[i].function_name[MAX_FUNCTION_NAME_LENGTH - 1] = '\0';
                probe_results[i].calls                                       = 0;
                probe_results[i].total_time                                  = 0;
                probe_results[i].min_time                                    = UINT32_MAX;
                probe_results[i].max_time                                    = 0;
                probe_results[i].nesting_level                               = current_nesting_level;
                probe_index++;
            }

            probe_results[i].calls++;
            probe_results[i].total_time += duration;
            probe_results[i].min_time = (duration < probe_results[i].min_time) ? duration : probe_results[i].min_time;
            probe_results[i].max_time = (duration > probe_results[i].max_time) ? duration : probe_results[i].max_time;
        } else {
            printf("Warning: MAX_PROBES reached. Increase MAX_PROBES or reset probes.\n");
        }
    } else {
        printf("Error: time_probe_end called without matching time_probe_start.\n");
    }
}

void print_all_probe_times(void)
{
    for (uint8_t i = 0; i < probe_index; i++) {
        printf("Function: %s (Level: %lu), Calls: %lu, Avg Time: %llu, Min Time: %lu, Max Time: %lu\n",
               probe_results[i].function_name,
               probe_results[i].nesting_level,
               probe_results[i].calls,
               probe_results[i].total_time / probe_results[i].calls,
               probe_results[i].min_time,
               probe_results[i].max_time);
    }
}

void reset_probe_times(void)
{
    probe_index           = 0;
    current_nesting_level = 0;
}

// 初始化等待定时器
void init_wait_timer(WaitTimer *timer, uint32_t duration_us)
{
    timer->start_time    = (SysTimer_GetLoadValue() >> 5) & 0xFFFFFFFF;
    timer->wait_duration = duration_us;
    timer->is_waiting    = true;
}

// 非阻塞等待函数
bool non_blocking_wait(WaitTimer *timer)
{
    if (!timer->is_waiting) {
        return true; // 没有正在进行的等待
    }

    uint32_t current_time = (SysTimer_GetLoadValue() >> 5) & 0xFFFFFFFF;
    uint32_t elapsed_time = current_time - timer->start_time;

    if (elapsed_time >= timer->wait_duration) {
        timer->is_waiting = false;
        return true; // 等待完成
    }

    return false; // 还在等待中
}

#endif
