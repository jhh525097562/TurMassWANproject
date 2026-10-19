/**
 * @file         tk_printf.c
 * @brief        串口打印函数
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-25
 *
 * @copyright Copyright (c) 2022 Shanghai Taolink Technologies Co., Ltd  上海道生物联科技有限公司
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-25 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#define TK_PRINTF

#if defined(TK_PRINTF)
#include <stdarg.h>

#include "tk_printf.h"
#include "tiny_vsnprintf.h"
#include "uart_hal.h"

#define PRINT_BUFSIZE (1024)
char myprintf_buf[PRINT_BUFSIZE];

/**
 * @brief        格式化打印函数
 * @param[in]    fmt:
 *      %d : 十进制数据
 *      %x : 十六进制数据
 *      %f : 浮点数据
 *      %s : 字符串
 */
void tk_printf(const char *fmt, ...)
{
    va_list args;
    int     n;

    va_start(args, fmt);
    n = tiny_vsnprintf_like(myprintf_buf, PRINT_BUFSIZE, fmt, args);
    va_end(args);

#if 1
    for (int i = 0; i < n; i++) {
        uart_byte_transmit(UART0, myprintf_buf[i]);
    }
#else
    volatile uint8_t w_len = 0;
    uint8_t         *p     = (uint8_t *)myprintf_buf;

    while (n > 0) {
        w_len = (n < 16) ? n : 16;
        for (int i = 0; i < w_len; i++) {
            uart_byte_fifo_transmit(UART0, *p++);
        }
        n -= w_len;
    }
#endif
}
#endif
