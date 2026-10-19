/**
 * @file         gpio_hal.h
 * @brief        GPIO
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

#ifndef __GPIO_HAL_H__
#define __GPIO_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

typedef enum {
    GPIO_PIN_A0 = 0, /*!< PA0索引为0 */
    GPIO_PIN_A1,     /*!< PA1索引为1 */
    GPIO_PIN_A2,     /*!< PA2索引为2 */
    GPIO_PIN_A3,     /*!< PA3索引为3 */
    GPIO_PIN_A4,     /*!< PA4索引为4 */
    GPIO_PIN_A5,     /*!< PA5索引为5 */
    GPIO_PIN_A6,     /*!< PA6索引为6 */
    GPIO_PIN_A7,     /*!< PA7索引为7 */
    GPIO_PIN_MAX     /*!< GPIO索引最大值 */
} gpio_pin_e;

typedef enum {
    GPIO_PULL_UP = 0, /*!< 引脚上拉模式 */
    GPIO_PULL_DOWN,   /*!< 引脚下拉模式 */
    GPIO_PULL_NONE,   /*!< 引脚悬空模式 */
    GPIO_PULL_MAX
} gpio_pull_e;

typedef enum {
    GPIO_DIR_IN = 0, /*!< 引脚输入模式 */
    GPIO_DIR_OUT,    /*!< 引脚输出模式 */
    GPIO_DIR_MAX
} gpio_dir_e;

typedef enum iomux_e { // PMUX func
    IOMUX_GPIO           = (0),
    IOMUX_UART0_TXD      = (1),
    IOMUX_UART0_RXD      = (2),
    IOMUX_UART_RTS       = (3),
    IOMUX_UART_CTS       = (4),
    IOMUX_I2C0_SCL       = (5),
    IOMUX_I2C0_SDA       = (6),
    IOMUX_SPI0_CLK       = (7),
    IOMUX_SPI0_RXD       = (8),
    IOMUX_SPI0_TXD       = (9),
    IOMUX_SPI0_CS        = (10),
    IOMUX_DSPI_CLK       = (11),
    IOMUX_DSPI_RXD       = (12),
    IOMUX_DSPI_TXD       = (13),
    IOMUX_DSPI_CS        = (14),
    IOMUX_SIR_IN_OUT     = (15),
    IOMUX_PWM            = (16),
    IOMUX_TS             = (17),
    IOMUX_BB_TEST_BUS    = (18),
    IOMUX_JTAG_OR_CLKOUT = (19),
    IOMUX_CAP_DATA       = (20),
    IOMUX_RESVED0        = (21),
    IOMUX_EXTINT         = (22),
    IOMUX_DIG_CFG        = (23),
    IOMUX_BBU_INTR       = (24),
    IOMUX_AUTO_TRX       = (25),
    IOMUX_MAX
} gpio_af_e;

typedef enum {
    GPIO_PIN_LOW = 0U, /*!< 引脚低电平 */
    GPIO_PIN_HIGH      /*!< 引脚高电平 */
} gpio_pin_state_e;

#define IS_GPIO_PERIPH(PERIPH) (((PERIPH) == GPIOA))
#define IS_GPIO_PIN(PIN)       (((PIN) < GPIO_PIN_MAX))
#define IS_GPIO_PULL(PULL)     (((PULL) < GPIO_PULL_MAX))
#define IS_GPIO_DIR(DIR)       (((DIR) < GPIO_DIR_MAX))
#define IS_GPIO_AF(AF)         (((AF) < IOMUX_MAX))
#define IS_GPIO_STATE(STATE)   (((STATE) == GPIO_PIN_LOW) || ((STATE) == GPIO_PIN_HIGH))

/**
 * @brief  GPIO Configuration Structure definition
 */
typedef struct {
    gpio_pin_e  pin;  /*!< GPIO引脚编号 */
    gpio_dir_e  dir;  /*!< GPIO引脚方向 */
    gpio_pull_e pull; /*!< GPIO引脚模式 */
} gpio_init_t;

void iomux_set(gpio_pin_e io_idx, gpio_af_e func);

gpio_af_e iomux_get(gpio_pin_e io_idx);

void gpio_init(gpio_module_t *gpiox, gpio_init_t *param);

void gpio_deinit(gpio_module_t *gpiox);

void gpio_pin_write(gpio_module_t *gpiox, gpio_pin_e pin, gpio_pin_state_e state);

gpio_pin_state_e gpio_pin_read(gpio_module_t *gpiox, gpio_pin_e pin);

#ifdef __cplusplus
}
#endif

#endif
