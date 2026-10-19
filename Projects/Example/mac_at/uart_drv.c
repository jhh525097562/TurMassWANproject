#include <stdarg.h>
#include <stdio.h>
#include "tk8620_soc.h"
#include "ringbuffer.h"

static uint8_t              uart_tx_buf[4190] = {0};
static struct rt_ringbuffer rb;

void uart_drv_init(uint32_t baud)
{
    uart_init_t uart_cfg;

    uart_cfg.baud_rate             = baud;
    uart_cfg.word_length           = UART_WL_8B;
    uart_cfg.stop_bits             = UART_STPB_1;
    uart_cfg.parity                = UART_PE_NO;
    uart_cfg.hardware_flow_control = UART_HFCTRL_NONE;
    // uart_cfg.hardware_flow_control = UART_HFCTRL_RTS;
    /* 配置参数 */
    uart_init(UART0, &uart_cfg);
    uart_interrupt_enable(UART0, RXIM_ITNER);
    uart_interrupt_enable(UART0, RTIM_ITNER);
    uart_interrupt_enable(UART0, TXIM_ITNER);
    uart_tx_fifo_level_set(UART0, UART_FF_7_8);
    if (uart_cfg.baud_rate >= BAUD_RATE_921600) {
        uart_rx_fifo_level_set(UART0, UART_FF_1_2);
    } else {
        uart_rx_fifo_level_set(UART0, UART_FF_7_8);
    }
    uart_enable(UART0);

    rt_ringbuffer_init(&rb, uart_tx_buf, sizeof(uart_tx_buf));

    eclic_irq_enable(UART0_IRQn, 7, 0);
    eclic_global_interrupt_enable();
}

void uart_ringbuffer_put(const char *format, ...)
{
    int  len          = 0;
    char buffer[1024] = {0};

    va_list args;
    va_start(args, format);
    len = vsnprintf(buffer, sizeof(buffer) - 1, format, args);
    va_end(args);

    if (len > 0) {
        rt_ringbuffer_put_force(&rb, (uint8_t *)buffer, len);
    }
}

int uart_ringbuffer_data_put(uint8_t *data, uint32_t len)
{
    return rt_ringbuffer_put_force(&rb, data, len);
}

void uart_fifo_transmit(void)
{
    uint16_t rd_len      = 0;
    uint8_t  tx_data[16] = {0};
    uint16_t len         = rt_ringbuffer_data_len(&rb);

    if ((len > 0) && (uart_flag_status_get(UART0) & FLAG_TX_FIFO_EMPTY)) {
        rd_len = rt_ringbuffer_get(&rb, tx_data, 16);
        for (uint32_t i = 0; i < rd_len; i++) {
            uart_byte_fifo_transmit(UART0, tx_data[i]);
        }
    }
}
