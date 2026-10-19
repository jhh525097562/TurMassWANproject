/**
 * @file         uart_hal.h
 * @brief        UART
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-24
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-24 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#ifndef __UART_HAL_H__
#define __UART_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

/** @defgroup USART_Exported_Constants USART Exported Constants
 * @{
 */
#define IS_UART_PERIPH(PERIPH)                 (((PERIPH) == UART0))

/** @defgroup USART_Word_Length  USART Word Length
 * @{
 */
#define UART_WL_7B                             (7)
#define UART_WL_8B                             (8)
#define IS_USART_WORD_LENGTH(LENGTH)           (((LENGTH) == UART_WL_7B) || ((LENGTH) == UART_WL_8B))

/** @defgroup USART_Stop_Bits  USART Stop Bits
 * @{
 */
#define UART_STPB_1                            (0)
#define UART_STPB_2                            (1)
#define IS_USART_STOPBITS(STOPBITS)            (((STOPBITS) == UART_STPB_1) || ((STOPBITS) == UART_STPB_2))

/** @defgroup Parity  Parity
 * @{
 */
#define UART_PE_NO                             (0) /*!< 无校验 */
#define UART_PE_EVEN                           (2) /*!< 偶校验 */
#define UART_PE_ODD                            (1) /*!< 奇校验 */
#define IS_UART_PARITY(PARITY)                 (((PARITY) == UART_PE_NO) || ((PARITY) == UART_PE_EVEN) || ((PARITY) == UART_PE_ODD))

/** @defgroup UART_Hardware_Flow_Control  UART Hardware Flow Control
 * @{
 */
#define UART_HFCTRL_NONE                       ((uint16_t)0x0)
#define UART_HFCTRL_RTS                        ((uint16_t)0x1)
#define UART_HFCTRL_CTS                        ((uint16_t)0x2)
#define UART_HFCTRL_RTS_CTS                    ((uint16_t)0x3)
#define IS_UART_HARDWARE_FLOW_CONTROL(CONTROL) (((CONTROL) == UART_HFCTRL_NONE) || ((CONTROL) == UART_HFCTRL_RTS) || \
                                                ((CONTROL) == UART_HFCTRL_CTS) || ((CONTROL) == UART_HFCTRL_RTS_CTS))

#define BAUD_RATE_2400          (2400)    /*!< 2400Bd/s */
#define BAUD_RATE_4800          (4800)    /*!< 4800Bd/s */
#define BAUD_RATE_9600          (9600)    /*!< 9600Bd/s */
#define BAUD_RATE_19200         (19200)   /*!< 19200Bd/s */
#define BAUD_RATE_38400         (38400)   /*!< 38400Bd/s */
#define BAUD_RATE_57600         (57600)   /*!< 57600Bd/s */
#define BAUD_RATE_115200        (115200)  /*!< 115200Bd/s */
#define BAUD_RATE_230400        (230400)  /*!< 230400Bd/s */
#define BAUD_RATE_460800        (460800)  /*!< 460800Bd/s */
#define BAUD_RATE_921600        (921600)  /*!< 921600Bd/s */
#define BAUD_RATE_1000000       (1000000) /*!< 1000000Bd/s */
#define BAUD_RATE_2000000       (2000000) /*!< 2000000Bd/s */
#define IS_UART_BAUD_RATE(RATE) (((RATE) == BAUD_RATE_2400) || ((RATE) == BAUD_RATE_4800) ||     \
                                 ((RATE) == BAUD_RATE_9600) || ((RATE) == BAUD_RATE_19200) ||    \
                                 ((RATE) == BAUD_RATE_38400) || ((RATE) == BAUD_RATE_57600) ||   \
                                 ((RATE) == BAUD_RATE_115200) || ((RATE) == BAUD_RATE_230400) || \
                                 ((RATE) == BAUD_RATE_460800) || ((RATE) == BAUD_RATE_921600) || \
                                 ((RATE) == BAUD_RATE_1000000) || ((RATE) == BAUD_RATE_2000000))

#define UART_MAX_FIFO_SIZE 16 // Bytes

#define FLAG_TX_FIFO_EMPTY (1 << 7)
#define FLAG_RX_FIFO_FULL  (1 << 6)
#define FLAG_TX_FIFO_FULL  (1 << 5)
#define FLAG_RX_FIFO_EMPTY (1 << 4)

/* data uart数据存储空间 */
/* len  uart数据存储长度，最大为32 */
typedef void (*uart_isr_callback_t)(uint8_t *data, uint8_t len);

typedef enum {
    RXIM_ITNER = 0, /*!< rx 中断 */
    TXIM_ITNER,     /*!< tx 中断 */
    RTIM_ITNER,     /*!< rx 超时中断 */
} interflag_e;

typedef enum {
    UART_FF_1_8 = 0,
    UART_FF_1_4,
    UART_FF_1_2,
    UART_FF_3_4,
    UART_FF_7_8
} fifothreshold_e;

/**
 * @brief  UART Configuration Structure definition
 */
typedef struct {
    uint32_t baud_rate;             /*!< 波特率 */
    uint32_t word_length;           /*!< 数据位 */
    uint32_t stop_bits;             /*!< 停止位 */
    uint32_t parity;                /*!< 奇偶校验位 */
    uint32_t hardware_flow_control; /*!< 流控制 */
} uart_init_t;

#ifdef UART_RCV_SLIP
#define UART_BUF_SIZE (3500)

typedef struct {
    uint8_t  data_need_process;
    uint8_t  data_processing;
    uint16_t uart_begin;
    uint16_t uart_end;
    uint8_t  uart_buf[UART_BUF_SIZE];
} uart_rcv_buf_t;
#endif

/**
 * @brief        UART初始化
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    param: 配置结构体
 * @return       none
 */
void uart_init(uart_module_t *uartx, uart_init_t *param);

/**
 * @brief        UART反初始化
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @return       none
 */
void uart_deinit(uart_module_t *uartx);

/**
 * @brief        设置UART使能
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @return       none
 */
void uart_enable(uart_module_t *uartx);

/**
 * @brief        设置UART禁能
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @return       none
 */
void uart_disable(uart_module_t *uartx);

/**
 * @brief        UART上发送数据
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    data: 发送字节数据
 * @return       none
 */
void uart_byte_transmit(uart_module_t *uartx, uint8_t data);

/**
 * @brief        UART上FIFO方式发送数据
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    data: 发送字节数据
 * @return       none
 */
void uart_byte_fifo_transmit(uart_module_t *uartx, uint8_t data);

/**
 * @brief        UART上接收数据
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @return       uint8_t 串口接收的字节数据
 */
uint8_t uart_byte_receive(uart_module_t *uartx);

/**
 * @brief        获取UART状态值
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @return       uint8_t
 *               bit7: 发送fifo空， 0  发送fifo非空，1  发送fifo空
 *               bit6: 接收fifo满， 0  接收fifo非满，1  接收fifo满
 *               bit5: 发送fifo满， 0  发送fifo非满，1  发送fifo满
 *               bit4: 接收fifo空， 0  接收fifo非空，1  接收fifo空
 */
uint8_t uart_flag_status_get(uart_module_t *uartx);

/**
 * @brief        设置UART中断使能
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    intr_flag: 中断标志
 *      @arg      RXIM_ITNER : 接收FIFO满中断
 *      @arg      TXIM_ITNER : 发送完成中断
 *      @arg      RTIM_ITNER : FIFO接收超时中断
 * @return       none
 */
void uart_interrupt_enable(uart_module_t *uartx, interflag_e intr_flag);

/**
 * @brief        设置UART中断禁能
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    intr_flag: 中断标志
 *      @arg      RXIM_ITNER : 接收FIFO满中断
 *      @arg      TXIM_ITNER : 发送完成中断
 *      @arg      RTIM_ITNER : FIFO接收超时中断
 * @return       none
 */
void uart_interrupt_disable(uart_module_t *uartx, interflag_e intr_flag);

/**
 * @brief        设置接收中断FIFO级别
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    level: 接收中断的触发等级
 *      @arg      UART_FF_1_8 : 1/8  2字节
 *      @arg      UART_FF_1_4 : 1/4  4字节
 *      @arg      UART_FF_1_2 : 1/2  8字节
 *      @arg      UART_FF_3_4 : 3/4  12字节
 *      @arg      UART_FF_7_8 : 7/8  14字节
 * @return       none
 */
void uart_rx_fifo_level_set(uart_module_t *uartx, fifothreshold_e level);

/**
 * @brief        设置发送中断FIFO级别
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    level: 发送中断的触发等级
 *      @arg      UART_FF_1_8 : 1/8  2字节
 *      @arg      UART_FF_1_4 : 1/4  4字节
 *      @arg      UART_FF_1_2 : 1/2  8字节
 *      @arg      UART_FF_3_4 : 3/4  12字节
 *      @arg      UART_FF_7_8 : 7/8  14字节
 * @return       none
 */
void uart_tx_fifo_level_set(uart_module_t *uartx, fifothreshold_e level);

/**
 * @brief        注册UART中断回调函数
 * @param[in]    uartx: UART设备
 *               只能选择以下一个参数：
 *      @arg      UART0
 * @param[in]    intr_flag: 中断标志
 *      @arg      RXIM_ITNER : 接收FIFO满中断
 *      @arg      TXIM_ITNER : 发送完成中断
 *      @arg      RTIM_ITNER : FIFO接收超时中断
 * @param[in]    cb: 中断回调函数
 * @return       none
 */
void uart_isr_callback_register(uart_module_t *uartx, interflag_e intr_flag, uart_isr_callback_t cb);

#ifdef __cplusplus
}
#endif

#endif
