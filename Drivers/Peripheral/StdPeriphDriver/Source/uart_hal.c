
#include "tk8620_soc.h"

#ifdef TRACE_DEBUG
#include "trace_drv.h"
#endif

#ifdef DRIVER_MODULE_ENABLED_UART

#ifdef UART_RCV_SLIP
#include "slip_cmd.h"
uart_rcv_buf_t g_uart_rcv_buf = {0, 0, 0, 0, {0}};
#endif

uart_isr_callback_t uart0_rx_cb = NULL;
uart_isr_callback_t uart0_tx_cb = NULL;

static void uart_clock_set(int cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.uart_en = 1;
    } else {
        clk_ctrl.b.uart_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

__STATIC_INLINE void uart_tx_interrupt_clear(void)
{
    uart_icr_u uart_icr = {.data = 0};

    uart_icr.b.txic = 1;
    register_write((uint32_t)&UART0->icr, uart_icr.data);
}

__STATIC_INLINE void uart_rx_interrupt_clear(void)
{
    uart_icr_u uart_icr = {.data = 0};

    uart_icr.b.rxic = 1;
    register_write((uint32_t)&UART0->icr, uart_icr.data);
}

void uart_enable(uart_module_t *uartx)
{
    uart_cr_u uart_cr = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_cr.data     = register_read((uint32_t)&uartx->cr);
    uart_cr.b.uarten = 1;
    register_write((uint32_t)&uartx->cr, uart_cr.data);
}

void uart_disable(uart_module_t *uartx)
{
    uart_cr_u uart_cr = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_cr.data     = register_read((uint32_t)&uartx->cr);
    uart_cr.b.uarten = 0;
    register_write((uint32_t)&uartx->cr, uart_cr.data);
}

void uart_byte_transmit(uart_module_t *uartx, uint8_t data)
{
    uart_dr_u uart_dr = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    while (uartx->fr.b.txff) {};
    uart_dr.b_r.data = data;
    register_write((uint32_t)&uartx->dr, uart_dr.data);
}

void uart_byte_fifo_transmit(uart_module_t *uartx, uint8_t data)
{
    uart_dr_u uart_dr = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    // uart_dr.data     = register_read((uint32_t)&uartx->dr);
    uart_dr.b_r.data = data;
    register_write((uint32_t)&uartx->dr, uart_dr.data);
}

uint8_t uart_byte_receive(uart_module_t *uartx)
{
    uart_dr_u uart_dr = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_dr.data = register_read((uint32_t)&uartx->dr);
    return uart_dr.b_r.data;
}

uint8_t uart_flag_status_get(uart_module_t *uartx)
{
    assert_param(IS_UART_PERIPH(uartx));
    return uartx->fr.data;
}

void uart_interrupt_enable(uart_module_t *uartx, interflag_e intr_flag)
{
    uart_imsc_u uart_imsc = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_imsc.data = register_read((uint32_t)&uartx->imsc);
    if (RXIM_ITNER == intr_flag) {
        uart_imsc.b.rxim = 1;
    } else if (TXIM_ITNER == intr_flag) {
        uart_imsc.b.txim = 1;
    } else if (RTIM_ITNER == intr_flag) {
        uart_imsc.b.rtim = 1;
    }
    register_write((uint32_t)&uartx->imsc, uart_imsc.data);
}

void uart_interrupt_disable(uart_module_t *uartx, interflag_e intr_flag)
{
    uart_imsc_u uart_imsc = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_imsc.data = register_read((uint32_t)&uartx->imsc);
    if (RXIM_ITNER == intr_flag) {
        uart_imsc.b.rxim = 0;
    } else if (TXIM_ITNER == intr_flag) {
        uart_imsc.b.txim = 0;
    } else if (RTIM_ITNER == intr_flag) {
        uart_imsc.b.rtim = 0;
    }
    register_write((uint32_t)&uartx->imsc, uart_imsc.data);
}

void uart_isr_callback_register(uart_module_t *uartx, interflag_e intr_flag, uart_isr_callback_t cb)
{
    assert_param(IS_UART_PERIPH(uartx));

    if (UART0 == uartx) {
        if (RXIM_ITNER == intr_flag || RTIM_ITNER == intr_flag) {
            uart0_rx_cb = cb; //	通过这个函数 去处理字符
        } else if (TXIM_ITNER == intr_flag) {
            uart0_tx_cb = cb;
        }
    }
}
void uart_tx_fifo_level_set(uart_module_t *uartx, fifothreshold_e level)
{
    uart_ifls_u uart_ifls = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_ifls.data = register_read((uint32_t)&uartx->ifls);
    if (UART_FF_1_8 == level) {
        uart_ifls.b.txiflsel = 0;
    } else if (UART_FF_1_4 == level) {
        uart_ifls.b.txiflsel = 1;
    } else if (UART_FF_1_2 == level) {
        uart_ifls.b.txiflsel = 2;
    } else if (UART_FF_3_4 == level) {
        uart_ifls.b.txiflsel = 3;
    } else if (UART_FF_7_8 == level) {
        uart_ifls.b.txiflsel = 4;
    }
    register_write((uint32_t)&uartx->ifls, uart_ifls.data);
}

void uart_rx_fifo_level_set(uart_module_t *uartx, fifothreshold_e level)
{
    uart_ifls_u uart_ifls = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));

    uart_ifls.data = register_read((uint32_t)&uartx->ifls);
    if (UART_FF_1_8 == level) {
        uart_ifls.b.rxifsel = 0;
    } else if (UART_FF_1_4 == level) {
        uart_ifls.b.rxifsel = 1;
    } else if (UART_FF_1_2 == level) {
        uart_ifls.b.rxifsel = 2;
    } else if (UART_FF_3_4 == level) {
        uart_ifls.b.rxifsel = 3;
    } else if (UART_FF_7_8 == level) {
        uart_ifls.b.rxifsel = 4;
    }
    register_write((uint32_t)&uartx->ifls, uart_ifls.data);
}

void uart_init(uart_module_t *uartx, uart_init_t *param)
{
    uint32_t    integer    = 0;
    uint32_t    fractional = 0;
    uart_cr_u   uart_cr    = {.data = 0};
    uart_lcr_u  uart_lcr   = {.data = 0};
    uart_ibrd_u uart_ibrd  = {.data = 0};
    uart_fbrd_u uart_fbrd  = {.data = 0};

    assert_param(IS_UART_PERIPH(uartx));
    assert_param(IS_USART_WORD_LENGTH(param->word_length));
    assert_param(IS_USART_STOPBITS(param->stop_bits));
    assert_param(IS_UART_PARITY(param->parity));
    assert_param(IS_UART_HARDWARE_FLOW_CONTROL(param->hardware_flow_control));
    // assert_param(IS_UART_BAUD_RATE(param->baud_rate));

    uart_clock_set(ENABLE);

    iomux_set(GPIO_PIN_A4, IOMUX_UART0_TXD);
    iomux_set(GPIO_PIN_A5, IOMUX_UART0_RXD);
    if (UART_HFCTRL_RTS == param->hardware_flow_control) {
        iomux_set(GPIO_PIN_A6, IOMUX_UART_RTS);
    } else if (UART_HFCTRL_CTS == param->hardware_flow_control) {
        iomux_set(GPIO_PIN_A7, IOMUX_UART_CTS);
    } else if (UART_HFCTRL_RTS_CTS == param->hardware_flow_control) {
        iomux_set(GPIO_PIN_A6, IOMUX_UART_RTS);
        iomux_set(GPIO_PIN_A7, IOMUX_UART_CTS);
    }
    /* enable tx and rx module, enable fifo, set data width to 8 bits */
    uart_cr.data  = register_read((uint32_t)&uartx->cr); // 对地址进行检查
    uart_cr.b.txe = 1;
    uart_cr.b.rxe = 1;

    uart_lcr.data   = register_read((uint32_t)&uartx->lcr);
    uart_lcr.b.fen  = 1;
    uart_lcr.b.stp2 = param->stop_bits;
    if (UART_WL_7B == param->word_length) {
        uart_lcr.b.wlen = 2;
    } else if (UART_WL_8B == param->word_length) {
        uart_lcr.b.wlen = 3;
    }

    if (UART_PE_NO == param->parity) {
        uart_lcr.b.pen = 0;
    } else if (UART_PE_ODD == param->parity) {
        uart_lcr.b.eps = 0;
        uart_lcr.b.pen = 1;
    } else if (UART_PE_EVEN == param->parity) {
        uart_lcr.b.eps = 1;
        uart_lcr.b.pen = 1;
    }

    if (UART_HFCTRL_NONE == param->hardware_flow_control) {
        uart_cr.b.ctsen = 0;
        uart_cr.b.rtsen = 0;
    } else if (UART_HFCTRL_RTS == param->hardware_flow_control) {
        uart_cr.b.ctsen = 0;
        uart_cr.b.rtsen = 1;
    } else if (UART_HFCTRL_CTS == param->hardware_flow_control) {
        uart_cr.b.ctsen = 1;
        uart_cr.b.rtsen = 0;
    } else if (UART_HFCTRL_RTS_CTS == param->hardware_flow_control) {
        uart_cr.b.ctsen = 1;
        uart_cr.b.rtsen = 1;
    }
    /*
     * set baud rate
     * baud_div = uart_clk / (16 * baudrate)
     */
    integer          = SystemCoreClock / (16 * param->baud_rate);
    fractional       = SystemCoreClock % (16 * param->baud_rate);
    fractional       = (fractional * 64 + 8 * param->baud_rate) / (16 * param->baud_rate);
    uart_ibrd.data   = register_read((uint32_t)&uartx->ibrd.data);
    uart_ibrd.b.ibrd = integer;
    register_write((uint32_t)&uartx->ibrd, uart_ibrd.data);
    uart_fbrd.data   = register_read((uint32_t)&uartx->fbrd);
    uart_fbrd.b.fbrd = fractional;
    register_write((uint32_t)&uartx->fbrd, uart_fbrd.data);

    register_write((uint32_t)&uartx->lcr, uart_lcr.data);
    register_write((uint32_t)&uartx->cr, uart_cr.data);
}

void uart_deinit(uart_module_t *uartx)
{
    assert_param(IS_UART_PERIPH(uartx));

    uart_cr_u uart_cr = {.data = 0};
    uart_interrupt_disable(UART0, RXIM_ITNER);
    uart_interrupt_disable(UART0, RTIM_ITNER);
    uart_interrupt_disable(UART0, TXIM_ITNER);

    uart_cr.data     = register_read((uint32_t)&uartx->cr); // 对地址进行检查
    uart_cr.b.txe    = 0;
    uart_cr.b.rxe    = 0;
    uart_cr.b.uarten = 0;
    register_write((uint32_t)&uartx->cr, uart_cr.data);

    uart_clock_set(DISABLE);
}

#ifdef UART_RCV_SLIP
RAMCODE_SECTION void uart_irq_handler(void)
{
#ifdef TRACE_DEBUG
    trace_drv_add_event(TRACE_EVENT_INTR_UART0_START);
#endif
    if (UART0->mis.b.txmis) {
        uart_tx_interrupt_clear();
        if (uart0_tx_cb) {
            uart0_tx_cb(NULL, 0);
        } else {
            /* Disable the UART Transmit Data Register Empty Interrupt */
            uart_interrupt_disable(UART0, TXIM_ITNER);
        }
    }
    if (UART0->mis.b.rxmis || UART0->mis.b.rtmis) {
        uart_rx_interrupt_clear();
        while (!UART0->fr.b.rxfe) {
            g_uart_rcv_buf.uart_buf[g_uart_rcv_buf.uart_end] = (uint8_t)register_read((uint32_t)&UART0->dr);
            if ((END == g_uart_rcv_buf.uart_buf[g_uart_rcv_buf.uart_end]) && (g_uart_rcv_buf.uart_begin != g_uart_rcv_buf.uart_end)) {
                g_uart_rcv_buf.data_need_process = 1;
            }
            g_uart_rcv_buf.uart_end++;
            if (g_uart_rcv_buf.uart_end >= UART_BUF_SIZE) {
                g_uart_rcv_buf.uart_end -= UART_BUF_SIZE;
            }
        }
        if (g_uart_rcv_buf.data_need_process && !g_uart_rcv_buf.data_processing) {
            g_uart_rcv_buf.data_need_process = 0;
            g_uart_rcv_buf.data_processing   = 1;
            timer_init_t timer_config        = {.prescaler = 0, .load = 32, .timer_mode = TIMER_CNTMODE_ONESHOT};
            timer_init(TIMER0, &timer_config);
            timer_callback_register(TIMER0, slip_cmd_timer_process);
            timer_enable(TIMER0);
        }
    }
#ifdef TRACE_DEBUG
    trace_drv_add_event_and_value(TRACE_EVENT_INTR_UART0_END, cnt);
#endif
}
#else
RAMCODE_SECTION void uart_irq_handler(void)
{
    uint32_t cnt      = 0;
    uint8_t  data[32] = {0};
#ifdef TRACE_DEBUG
    trace_drv_add_event(TRACE_EVENT_INTR_UART0_START);
#endif
    if (UART0->mis.b.txmis) {
        uart_tx_interrupt_clear();
        if (uart0_tx_cb) {
            uart0_tx_cb(NULL, 0);
        } else {
            /* Disable the UART Transmit Data Register Empty Interrupt */
            uart_interrupt_disable(UART0, TXIM_ITNER);
        }
    }
    if (UART0->mis.b.rxmis || UART0->mis.b.rtmis) {
        uart_rx_interrupt_clear();
        while (!UART0->fr.b.rxfe) {
            data[cnt++] = (uint8_t)register_read((uint32_t)&UART0->dr);
            if (cnt >= sizeof(data)) {
                break;
            }
        }
        if ((uart0_rx_cb != NULL) && (cnt > 0)) {
            uart0_rx_cb(data, cnt);
        }
    }
#ifdef TRACE_DEBUG
    trace_drv_add_event_and_value(TRACE_EVENT_INTR_UART0_END, cnt);
#endif
}
#endif

#endif
