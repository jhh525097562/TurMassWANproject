#ifndef __TRACE_DRV_H__
#define __TRACE_DRV_H__
#include "stdint.h"

/* 打印trace的数量不要太多，否则耗时太长，造成看门狗重启 */
#define TRACE_NUM 100
#define TRACE_VALUE_ENABLE

typedef enum {
    TRACE_EVENT_NULL,

    /* interrupts */
    TRACE_EVENT_BBU_START,
    TRACE_EVENT_BBU_END,
    TRACE_EVENT_HDR_START,
    TRACE_EVENT_HDR_END,
    TRACE_EVENT_BCN_START,
    TRACE_EVENT_BCN_END,
    TRACE_EVENT_RX0_START,
    TRACE_EVENT_RX1_START,
    TRACE_EVENT_RX_END,
    TRACE_EVENT_TX0_START,
    TRACE_EVENT_TX1_START,
    TRACE_EVENT_TX_END,
    TRACE_EVENT_PRD_START,
    TRACE_EVENT_PRD_END,
    TRACE_EVENT_TIMESYNC,
    TRACE_EVENT_INTR_UART0,
    TRACE_EVENT_INTR_UART0_START,
    TRACE_EVENT_INTR_UART0_END,

    /* soft events */
    TRACE_EVENT_SCAN_BCN,
    TRACE_EVENT_SLOT_SET,
    TRACE_EVENT_RX_DATA,
    TRACE_EVENT_TX_DATA,
    TRACE_EVENT_AT_SEND,
    TRACE_EVENT_WAKEUP,
    TRACE_EVENT_MEAS_START,
    TRACE_EVENT_MEAS_END,
    TRACE_EVENT_MAX
} trace_event_e;

typedef struct __attribute__((packed)) {
    uint64_t time_stamp;
    uint8_t  event;
    uint8_t  sleep_times;
#ifdef TRACE_VALUE_ENABLE
    uint32_t value;
#endif
} trace_info_t;

typedef struct {
    trace_info_t trace_info[TRACE_NUM];
    uint8_t      current_idx;
    uint8_t      trace_start;
} trace_manager_t;

void trace_drv_add_event_and_value(trace_event_e event, uint32_t value);
void trace_drv_add_event(trace_event_e event);
void trace_drv_print_content(void);
void trace_drv_start(void);
void trace_drv_stop(void);

#endif
