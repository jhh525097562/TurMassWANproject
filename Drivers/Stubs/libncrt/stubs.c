#include <stdint.h>
#include <time.h>
#include "tk8620_soc.h"

int metal_tty_putc(int c)
{
    if (c == '\n') {
        uart_byte_transmit(UART0, '\r');
    }
    uart_byte_transmit(UART0, (uint8_t)c);
    return 0;
}

int metal_tty_getc(void)
{
    int c = (int)uart_byte_receive(UART0);
    return c;
}

void exit(int fd)
{
    while (1) {
        __WFI();
    }
}

// clock() function implementation is added in 0.4.0 sdk release
__WEAK clock_t clock(void)
{
    uint64_t cycles = __get_rv_cycle();
    clock_t clktm;

    clktm = (cycles * CLOCKS_PER_SEC) / SystemCoreClock;
    return clktm;
}
