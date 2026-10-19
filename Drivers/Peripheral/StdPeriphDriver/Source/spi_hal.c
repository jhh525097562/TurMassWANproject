
#include "tk8620_soc.h"

#ifdef DRIVER_MODULE_ENABLED_SPI

static void spi_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.spi_en = 1;
    } else {
        clk_ctrl.b.spi_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

/**
 * @brief        SPI初始化
 * @param[in]    spi: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    param: SPI初始化参数结构体
 * @retval       none
 */
void spi_init(spi_module_t *spix, spi_init_t *param)
{
    spi_sspcr0_u  spi_sspcr0  = {.data = 0};
    spi_sspcr1_u  spi_sspcr1  = {.data = 0};
    spi_sspcpsr_u spi_sspcpsr = {.data = 0};

    assert_param(IS_SPI_PERIPH(spix));
    assert_param(IS_SPI_MS_MODE(param->device_mode));
    assert_param(IS_SPI_FRAME_SIZE(param->frame_size));
    assert_param(IS_SPI_PHASE(param->clock_phase));
    assert_param(IS_SPI_POL(param->clock_polarity));
    assert_param(IS_SPI_PRESCALE(param->prescale));

    spi_clock_set(ENABLE);

    spi_sspcr0.b.scr = 0;
    spi_sspcr0.b.dss = param->frame_size;
    spi_sspcr0.b.sp0 = param->clock_polarity;
    spi_sspcr0.b.spH = param->clock_phase;
    register_write((uint32_t)&spix->sspcr0, spi_sspcr0.data);

    spi_sspcr1.b.lbm = 0;
    spi_sspcr1.b.sse = 0;
    spi_sspcr1.b.ms  = param->device_mode;
    spi_sspcr1.b.sod = 1;
    register_write((uint32_t)&spix->sspcr1, spi_sspcr1.data);

    spi_sspcpsr.b.cpcdvsr = param->prescale;
    register_write((uint32_t)&spix->sspcpsr, spi_sspcpsr.data);

    while (!spix->sspsr.b.tfe) {}; // transmit fifo is empty
    while (spix->sspsr.b.rne) {};  // transmit fifo is not full
}

void spi_deinit(spi_module_t *spix)
{
    assert_param(IS_SPI_PERIPH(spix));

    spi_clock_set(DISABLE);
}

/* enable SPI */
void spi_enable(spi_module_t *spix)
{
    spi_sspcr1_u spi_sspcr1 = {.data = 0};

    assert_param(IS_SPI_PERIPH(spix));
    spi_sspcr1.data  = register_read((uint32_t)&spix->sspcr1);
    spi_sspcr1.b.sse = 1;
    register_write((uint32_t)&spix->sspcr1, spi_sspcr1.data);
}

/* disable SPI */
void spi_disable(spi_module_t *spix)
{
    spi_sspcr1_u spi_sspcr1 = {.data = 0};

    assert_param(IS_SPI_PERIPH(spix));
    spi_sspcr1.data  = register_read((uint32_t)&spix->sspcr1);
    spi_sspcr1.b.sse = 0;
    register_write((uint32_t)&spix->sspcr1, spi_sspcr1.data);
}

/**
 * @brief        SPI写数据
 * @param[in]    SPIx: SPI设备
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    buf: 写数据的地址
 * @param[in]    size: 写数据的长度
 * @retval       none
 */
void spi_data_transmit(spi_module_t *spix, uint16_t *data, uint32_t len)
{
    assert_param(IS_SPI_PERIPH(spix));

    while (len) {
        /* Wait until TXE flag is set to send data */
        if (spix->sspsr.b.tnf) {
            spix->sspdr.data = (*data++);
            len--;
        }
    }
}

/**
 * @brief        SPI读取数据
 * @param[in]    SPIx: SPI外设
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    buf: 读取的数据空间地址
 * @param[in]    size: 读取的数据长度
 * @retval       none
 */
void spi_data_receive(spi_module_t *spix, uint16_t *data, uint32_t len)
{
    assert_param(IS_SPI_PERIPH(spix));

    while (len) {
        /* Wait until RNE flag is set to recv data */
        if (spix->sspsr.b.rne) {
            (*data++) = spix->sspdr.b.data;
            len--;
        }
    }
}

/**
 * @brief        SPI写一个字节数据的同时读取一个字节数据
 * @param[in]    SPIx: SPI外设
 *               只能选择以下一个参数：
 *      @arg      SPI0
 *      @arg      SPI1
 * @param[in]    byte: 写入的字节
 * @retval       uint8_t: 读取的字节
 */
uint8_t spi_transmit_receive_byte(spi_module_t *spix, uint8_t byte)
{
    assert_param(IS_SPI_PERIPH(spix));

    while (!spix->sspsr.b.tnf) {};
    spix->sspdr.data = byte;
    while (!spix->sspsr.b.rne) {};
    return spix->sspdr.data;
}

#endif
