#ifndef __UART_DRV_H__
#define __UART_DRV_H__

#include <stdint.h>

void uart_drv_init(uint32_t baud);
void uart_ringbuffer_put(const char *format, ...);
int  uart_ringbuffer_data_put(uint8_t *data, uint32_t len);
void uart_fifo_transmit(void);

#endif
