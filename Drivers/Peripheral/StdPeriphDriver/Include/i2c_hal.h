/**
 * @file         i2c_hal.h
 * @brief        I2C
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-21
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-21 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#ifndef __I2C_HAL_H__
#define __I2C_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

#define I2C_WRITE        (0x00) /*!< I2C写控制 */
#define I2C_READ         (0x01) /*!< I2C读控制 */

#define I2C_CMD_IACK     (0x01)
#define I2C_CMD_ACK      (0x00)
#define I2C_CMD_NACK     (0x08)
#define I2C_CMD_WRITE    (0x10)
#define I2C_CMD_READ     (0x20)
#define I2C_CMD_STOP     (0x40)
#define I2C_CMD_START    (0x80)

#define I2C_STATUS_IF    (0x01)
#define I2C_STATUS_TIP   (0x02)
#define I2C_STATUS_AL    (0x20)
#define I2C_STATUS_BUSY  (0x40)
#define I2C_STATUS_RXACK (0x80)

typedef enum {
    I2C_ADDR_MODE_7BIT  = 0,
    I2C_ADDR_MODE_10BIT = 1,
} i2c_addr_mode_e;

typedef enum {
    I2C_SPEED_NORMAL = 100000, // 100Kbps
    I2C_SPEED_FAST   = 400000, // 400Kbps
} i2c_speed_e;

#define IS_I2C_PERIPH(PERIPH)   (((PERIPH) == I2C0))
#define IS_I2C_ADDR_MODE(MODE)  (((MODE) == I2C_ADDR_MODE_7BIT) || ((MODE) == I2C_ADDR_MODE_10BIT))
#define IS_I2C_ADDRESS(ADDR)    (((ADDR) <= 0X3FF))
#define IS_I2C_CLK_SPEED(SPEED) (((SPEED) == I2C_SPEED_NORMAL) || ((SPEED) == I2C_SPEED_FAST))
#define IS_I2C_WRITE_READ(CMD)  (((CMD) == I2C_WRITE) || ((CMD) == I2C_READ))

typedef struct {
    i2c_speed_e     clk_speed; /* I2C时钟频率，低于400KHz*/
    uint16_t        addr;      /* slave 地址 */
    i2c_addr_mode_e addr_mode; /* slave 地址类型 */
} i2c_init_t;

/* Exported macros -----------------------------------------------------------*/
/**
 * @brief        I2C初始化
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 * @param[in]    bps: 速率，单位：Hz
 * @retval       none
 */
void i2c_init(i2c_module_t *i2cx, i2c_init_t *param);

/**
 * @brief        I2C反初始化
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 *      @arg      I2C1
 * @retval       none
 */
void i2c_deinit(i2c_module_t *i2cx);

/**
 * @brief        设置I2C总线使能
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 *      @arg      I2C1
 * @retval       none
 */
void i2c_enable(i2c_module_t *i2cx);

/**
 * @brief        设置I2C总线禁能
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 *      @arg      I2C1
 * @retval       none
 */
void i2c_disable(i2c_module_t *i2cx);

/**
 * @brief        在I2C总线上生成起始位
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 * @param[in]    rw: 读写控制
 *      @arg      I2C_WRITE
 *      @arg      I2C_READ
 * @retval       int: 0 or -1
 */
int i2c_start(i2c_module_t *i2cx, uint8_t rw);

/**
 * @brief        在I2C总线上生成停止位
 * @param[in]    i2cx: I2C(x=0,1)
 *               只能选择以下一个参数：
 *      @arg      I2C0
 * @retval       int: 0 or -1
 */
int i2c_stop(i2c_module_t *i2cx);

/**
 * @brief        I2C发送一个字节数据
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 * @param[in]    byte: 发送的数据
 * @retval       int: 0 or -1
 */
int i2c_byte_transmit(i2c_module_t *i2cx, uint8_t byte);

/**
 * @brief        I2C读取数据
 * @param[in]    i2cx: I2C外设
 *               只能选择以下一个参数：
 *      @arg      I2C0
 * @param[in]    flag: 最后一个字节标志
 *      @arg      1: 非最后一个字节
 *      @arg      0: 最后一个字节
 * @retval       int: 0 or -1
 */
uint8_t i2c_byte_receive(i2c_module_t *i2cx, uint8_t flag);

#ifdef __cplusplus
}
#endif

#endif