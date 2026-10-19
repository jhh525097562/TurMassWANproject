#include "trace_drv.h"
#include "tk8620_soc.h"

static trace_manager_t trace_manager;

const static char *event_name[] = {
    "NULL",

    /* interrupts */
    "BBU START",
    "BBU END",
    "HDR START",
    "HDR END",
    "BCN START",
    "BCN END",
    "RX0 START",
    "RX1 START",
    "RX END",
    "TX0 START",
    "TX1 START",
    "TX END",
    "PER START",
    "PER END",
    "TIMESYNC",
    "UART ISR",
    "UART START",
    "UART END",

    /* soft events */
    "SCN_BCN",
    "SLOT SET",
    "RXDATA",
    "TXDATA",
    "ATSEND",
    "TX WAKEUP",
    "MEAS START",
    "MEAS END",
    "MAX",
};

void trace_drv_add_event(trace_event_e event)
{
    if (!trace_manager.trace_start)
        return;

    trace_manager.trace_info[trace_manager.current_idx].time_stamp = (SysTimer_GetLoadValue() >> 5); /* (SystemCoreClock / 1000000) */
    trace_manager.trace_info[trace_manager.current_idx].event      = event;
#ifdef TRACE_VALUE_ENABLE
    trace_manager.trace_info[trace_manager.current_idx].value = 0;
#endif
    trace_manager.current_idx++;

    if (trace_manager.current_idx >= TRACE_NUM)
        trace_manager.current_idx = 0;
}

void trace_drv_add_event_and_value(trace_event_e event, uint32_t value)
{
    if (!trace_manager.trace_start)
        return;

    trace_manager.trace_info[trace_manager.current_idx].time_stamp = (SysTimer_GetLoadValue() >> 5); /* (SystemCoreClock / 1000000) */
    trace_manager.trace_info[trace_manager.current_idx].event      = event;
#ifdef TRACE_VALUE_ENABLE
    trace_manager.trace_info[trace_manager.current_idx].value = value;
#endif
    trace_manager.current_idx++;

    if (trace_manager.current_idx >= TRACE_NUM) {
        trace_manager.current_idx = 0;
    }
}

void trace_drv_print_content(void)
{
    trace_event_e event;
    uint64_t      timestamp;
    uint64_t      time_diff;
    uint8_t       event_num = sizeof(event_name) / sizeof(event_name[0]);

    trace_drv_stop();
#ifndef TRACE_VALUE_ENABLE
    printf("idx:\ttime(s)\t\ttime_diff(s)\t\tevent\r\n");
#else
    printf("idx:\ttime(s)\t\ttime_diff(s)\t\tevent\t\tvalue\r\n");
#endif
    for (uint32_t i = 0; i < TRACE_NUM; i++) {
        timestamp = trace_manager.trace_info[trace_manager.current_idx].time_stamp;
        if (!i) {
            time_diff = 0;
        } else if (trace_manager.current_idx) {
            time_diff = timestamp - trace_manager.trace_info[trace_manager.current_idx - 1].time_stamp;
        } else {
            time_diff = timestamp - trace_manager.trace_info[TRACE_NUM - 1].time_stamp;
        }
        event = trace_manager.trace_info[trace_manager.current_idx].event;

#ifndef TRACE_VALUE_ENABLE
        printf("%d:\t", trace_manager.current_idx);
        printf("%ld.%06ld\t\t", (uint32_t)(timestamp / 1000000), (uint32_t)(timestamp % 1000000));
        printf("%ld.%06ld\t\t", (uint32_t)(time_diff / 1000000), (uint32_t)(time_diff % 1000000));
        printf("%s\r\n", (event < event_num) ? event_name[event] : "UNKNOWN");
#else
        printf("%d:\t", trace_manager.current_idx);
        printf("%ld.%06ld\t\t", (uint32_t)(timestamp / 1000000), (uint32_t)(timestamp % 1000000));
        printf("%ld.%06ld\t\t", (uint32_t)(time_diff / 1000000), (uint32_t)(time_diff % 1000000));
        printf("%s\t\t%lu\r\n", (event < event_num) ? event_name[event] : "UNKNOWN", trace_manager.trace_info[trace_manager.current_idx].value);
#endif
        trace_manager.current_idx++;
        if (trace_manager.current_idx >= TRACE_NUM) {
            trace_manager.current_idx = 0;
        }
    }

    trace_drv_start();
}

void trace_drv_start(void)
{
    for (uint32_t i = 0; i < TRACE_NUM; i++) {
        trace_manager.trace_info[i].event       = TRACE_EVENT_NULL;
        trace_manager.trace_info[i].time_stamp  = 0;
        trace_manager.trace_info[i].sleep_times = 0;
#ifdef TRACE_VALUE_ENABLE
        trace_manager.trace_info[i].value = 0;
#endif
    }

    trace_manager.current_idx = 0;
    trace_manager.trace_start = 1;
}

void trace_drv_stop(void)
{
    trace_manager.trace_start = 0;
}
