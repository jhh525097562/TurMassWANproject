/**
 * @file         spi_hal.h
 * @brief        SPI
 * @version      v1.0
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2022-10-23
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * @par 修改日志:
 * <table>
 * <tr><th>Date       <th>Version <th>Author <th>Description
 * <tr><td>2022-10-23 <td>1.0     <td>liping <td>第一版
 * </table>
 */

#ifndef __SPI_HAL_H__
#define __SPI_HAL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tk8620.h"

/* Exported constants --------------------------------------------------------*/

/** SPI_Exported_Constants SPI Exported Constants */

/** SPI_BaudRate_Prescaler SPI BaudRate Prescaler */
#define SPI_BAUDRATEPRESCALER_2   ((uint32_t)0x00000000U)
#define SPI_BAUDRATEPRESCALER_4   ((uint32_t)0x00000800U)
#define SPI_BAUDRATEPRESCALER_8   ((uint32_t)0x00001000U)
#define SPI_BAUDRATEPRESCALER_16  ((uint32_t)0x00001800U)
#define SPI_BAUDRATEPRESCALER_32  ((uint32_t)0x00002000U)
#define SPI_BAUDRATEPRESCALER_64  ((uint32_t)0x00002800U)
#define SPI_BAUDRATEPRESCALER_128 ((uint32_t)0x00003000U)
#define SPI_BAUDRATEPRESCALER_256 ((uint32_t)0x00003800U)

#define SPI_FIFO_DEPTH            64
#define SPI_FIFO_HALF_DEPTH       32

/** SPI_Error_Code SPI Error Code */
#define SPI_ERROR_NONE            ((uint32_t)0x00000000U) /*!< No error                               */
#define SPI_ERROR_MODF            ((uint32_t)0x00000001U) /*!< MODF error                             */
#define SPI_ERROR_CRC             ((uint32_t)0x00000002U) /*!< CRC error                              */
#define SPI_ERROR_OVR             ((uint32_t)0x00000004U) /*!< OVR error                              */
#define SPI_ERROR_FRE             ((uint32_t)0x00000008U) /*!< FRE error                              */
#define SPI_ERROR_DMA             ((uint32_t)0x00000010U) /*!< DMA transfer error                     */
#define SPI_ERROR_FLAG            ((uint32_t)0x00000020U) /*!< Error on RXNE/TXE/BSY/FTLVL/FRLVL Flag */
#define SPI_ERROR_ABORT           ((uint32_t)0x00000040U) /*!< Error during SPI Abort procedure       */

/* Exported macros -----------------------------------------------------------*/

typedef enum spi_ms_mode {
    SPI_MS_MASTER,
    SPI_MS_SLAVE,
} spi_ms_mode_e;

typedef enum spi_frame_size {
    SPI_FRAME_4BIT = 3,
    SPI_FRAME_5BIT,
    SPI_FRAME_6BIT,
    SPI_FRAME_7BIT,
    SPI_FRAME_8BIT,
    SPI_FRAME_9BIT,
    SPI_FRAME_10BIT,
    SPI_FRAME_11BIT,
    SPI_FRAME_12BIT,
    SPI_FRAME_13BIT,
    SPI_FRAME_14BIT,
    SPI_FRAME_15BIT,
    SPI_FRAME_16BIT,
} spi_frame_size_e;

typedef enum spi_pol {
    SPI_POL_LOW,
    SPI_POL_HIGH,
} spi_pol_e;

typedef enum spi_phase {
    SPI_PHASE_1EDGE,
    SPI_PHASE_2EDGE,
} spi_phase_e;

#define IS_SPI_PERIPH(PERIPH)      (((PERIPH) == SPI0))
#define IS_SPI_MS_MODE(MS_MODE)    (((MS_MODE) == SPI_MS_MASTER) || ((MS_MODE) == SPI_MS_SLAVE))
#define IS_SPI_FRAME_SIZE(FR_SIZE) (((FR_SIZE) >= SPI_FRAME_4BIT) && ((FR_SIZE) <= SPI_FRAME_16BIT))
#define IS_SPI_POL(POL)            (((POL) == SPI_POL_LOW) || ((POL) == SPI_POL_HIGH))
#define IS_SPI_PHASE(PHASE)        (((PHASE) == SPI_PHASE_1EDGE) || ((PHASE) == SPI_PHASE_2EDGE))
#define IS_SPI_PRESCALE(PRESCALE)  (((PRESCALE) >= 2) && ((PRESCALE) <= 254))

/**< SPI参数结构体 */
typedef struct {
    spi_ms_mode_e    device_mode;    /*!< 主机或设备模式配置 */
    spi_frame_size_e frame_size;     /*!< 数据帧格式配置 */
    spi_pol_e        clock_polarity; /*!< 时钟极性配置 */
    spi_phase_e      clock_phase;    /*!< 时钟相位配置 */
    uint8_t          prescale;       /*!< 预分频器配置 */
} spi_init_t;

/**
 * @brief        SPI初始化
 * @param[in]    spix: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    param: SPI初始化参数结构体
 * @retval       none
 */
void spi_init(spi_module_t *spix, spi_init_t *param);

/**
 * @brief        SPI反初始化
 * @param[in]    spix: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @retval       none
 */
void spi_deinit(spi_module_t *spix);

/**
 * @brief        设置SPI使能
 * @param[in]    spix: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @retval       none
 */
void spi_enable(spi_module_t *spix);

/**
 * @brief        设置SPI禁能
 * @param[in]    spix: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @retval       none
 */
void spi_disable(spi_module_t *spix);

/**
 * @brief        SPI写数据
 * @param[in]    spix: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    data: 写数据的地址
 * @param[in]    len: 写数据的长度
 * @retval       none
 */
void spi_data_transmit(spi_module_t *spix, uint16_t *data, uint32_t len);

/**
 * @brief        SPI读数据
 * @param[in]    spix: SPI外设
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    data: 读取的数据空间地址
 * @param[in]    len: 读取的数据长度
 * @retval       none
 */
void spi_data_receive(spi_module_t *spix, uint16_t *data, uint32_t len);

/**
 * @brief        SPI写一个字节数据的同时读取一个字节数据
 * @param[in]    spix: SPI外设
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    byte: 写入的字节
 * @retval       uint8_t: 读取的字节
 */
uint8_t spi_transmit_receive_byte(spi_module_t *spix, uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif
