

#include "tk8620_soc.h"

#ifdef DRIVER_MODULE_ENABLED_I2C

#define RETRY_TIMES 1000

static i2c_init_t i2c_param = {
    .addr      = 0,
    .addr_mode = I2C_ADDR_MODE_7BIT,
    .clk_speed = I2C_SPEED_NORMAL,
};

static void i2c_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.i2c_en = 1;
    } else {
        clk_ctrl.b.i2c_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

void i2c_init(i2c_module_t *i2cx, i2c_init_t *param)
{
    uint32_t     bps_div    = 0;
    i2c_prerlo_u i2c_prerlo = {.data = 0};
    i2c_perrhi_u i2c_perrhi = {.data = 0};
    i2c_ctrl_u   i2c_ctrl   = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));
    assert_param(IS_I2C_ADDR_MODE(param->addr_mode));
    assert_param(IS_I2C_ADDRESS(param->addr));
    assert_param(IS_I2C_CLK_SPEED(param->clk_speed));

    i2c_clock_set(ENABLE);
    bps_div = SystemCoreClock / (param->clk_speed * 5) - 1;

    i2c_prerlo.data = register_read((uint32_t)&i2cx->prerlo);
    i2c_perrhi.data = register_read((uint32_t)&i2cx->perrhi);
    i2c_ctrl.data   = register_read((uint32_t)&i2cx->ctrl);

    i2c_prerlo.b.prerlo = bps_div & 0xFF;
    i2c_perrhi.b.prerhi = (bps_div >> 8) & 0xFF;
    i2c_ctrl.b.interen  = 0;

    register_write((uint32_t)&i2cx->prerlo, i2c_prerlo.data);
    register_write((uint32_t)&i2cx->perrhi, i2c_perrhi.data);
    register_write((uint32_t)&i2cx->ctrl, i2c_ctrl.data);
    i2c_param = *param;
}

void i2c_deinit(i2c_module_t *i2cx)
{
    assert_param(IS_I2C_PERIPH(i2cx));

    i2c_clock_set(DISABLE);
}

void i2c_enable(i2c_module_t *i2cx)
{
    i2c_ctrl_u i2c_ctrl = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));

    i2c_ctrl.data = register_read((uint32_t)&i2cx->ctrl);
    i2c_ctrl.b.en = 1;
    register_write((uint32_t)&i2cx->ctrl, i2c_ctrl.data);
}

void i2c_disable(i2c_module_t *i2cx)
{
    i2c_ctrl_u i2c_ctrl = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));

    i2c_ctrl.data = register_read((uint32_t)&i2cx->ctrl);
    i2c_ctrl.b.en = 0;
    register_write((uint32_t)&i2cx->ctrl, i2c_ctrl.data);
}

int i2c_start(i2c_module_t *i2cx, uint8_t rw)
{
    uint32_t      timeout     = 0;
    i2c_txr_rxr_u i2c_txr_rxr = {.data = 0};
    i2c_cr_sr_u   i2c_cr_sr   = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));
    assert_param(IS_I2C_WRITE_READ(rw));
    assert_param(IS_I2C_ADDR_MODE(i2c_param.addr_mode));
    assert_param(IS_I2C_ADDRESS(i2c_param.addr));

    if (I2C_ADDR_MODE_7BIT == i2c_param.addr_mode) {
        i2c_txr_rxr.b.txr_rxr = rw | ((i2c_param.addr << 1) & 0xFE);
        register_write((uint32_t)&i2cx->txr_rxr, i2c_txr_rxr.data);

        i2c_cr_sr.b.cr_sr = I2C_CMD_START | I2C_CMD_WRITE;
        register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);

    } else if (I2C_ADDR_MODE_10BIT == i2c_param.addr_mode) {
        i2c_txr_rxr.b.txr_rxr = ((0x78 + (i2c_param.addr >> 8)) << 1) | rw;
        register_write((uint32_t)&i2cx->txr_rxr, i2c_txr_rxr.data);

        i2c_cr_sr.b.cr_sr = I2C_CMD_START | I2C_CMD_WRITE;
        register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);
    }

    for (timeout = 0; timeout < RETRY_TIMES; timeout++) {
        i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
        if (!(i2c_cr_sr.b.cr_sr & I2C_STATUS_TIP)) {
            break;
        }
    }

    if (timeout >= RETRY_TIMES) {
        return -1;
    }

    i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
    if (i2c_cr_sr.b.cr_sr & I2C_STATUS_RXACK) {
        return -1;
    }

    if (I2C_ADDR_MODE_10BIT == i2c_param.addr_mode) {
        i2c_byte_transmit(i2cx, (uint8_t)i2c_param.addr);
    }
    return 0;
}

int i2c_stop(i2c_module_t *i2cx)
{
    uint32_t    timeout   = 0;
    i2c_cr_sr_u i2c_cr_sr = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));

    i2c_cr_sr.b.cr_sr = I2C_CMD_IACK;
    register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);

    i2c_cr_sr.b.cr_sr = I2C_CMD_STOP;
    register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);

    for (timeout = 0; timeout < RETRY_TIMES; timeout++) {
        i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
        if (i2c_cr_sr.b.cr_sr & I2C_STATUS_IF) {
            i2c_cr_sr.b.cr_sr = I2C_CMD_IACK;
            register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);
            break;
        }
    }

    if (timeout >= RETRY_TIMES) {
        return -1;
    }

    return 0;
}

int i2c_byte_transmit(i2c_module_t *i2cx, uint8_t byte)
{
    uint32_t      timeout     = 0;
    i2c_txr_rxr_u i2c_txr_rxr = {.data = 0};
    i2c_cr_sr_u   i2c_cr_sr   = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));

    i2c_txr_rxr.b.txr_rxr = byte;
    register_write((uint32_t)&i2cx->txr_rxr, i2c_txr_rxr.data);

    i2c_cr_sr.b.cr_sr = I2C_CMD_WRITE;
    register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);

    for (timeout = 0; timeout < RETRY_TIMES; timeout++) {
        i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
        if (!(i2c_cr_sr.b.cr_sr & I2C_STATUS_TIP)) {
            break;
        }
    }

    i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
    if (i2c_cr_sr.b.cr_sr & I2C_STATUS_RXACK) {
        return -1;
    }

    if (timeout >= RETRY_TIMES) {
        return -1;
    }

    return 0;
}

uint8_t i2c_byte_receive(i2c_module_t *i2cx, uint8_t flag)
{
    uint32_t      timeout     = 0;
    i2c_txr_rxr_u i2c_txr_rxr = {.data = 0};
    i2c_cr_sr_u   i2c_cr_sr   = {.data = 0};

    assert_param(IS_I2C_PERIPH(i2cx));

    if (flag == 1) {
        i2c_cr_sr.b.cr_sr = I2C_CMD_READ | I2C_CMD_ACK;
    } else {
        i2c_cr_sr.b.cr_sr = I2C_CMD_READ | I2C_CMD_NACK;
    }

    register_write((uint32_t)&i2cx->cr_sr, i2c_cr_sr.data);

    for (timeout = 0; timeout < RETRY_TIMES; timeout++) {
        i2c_cr_sr.data = register_read((uint32_t)&i2cx->cr_sr);
        if (!(i2c_cr_sr.b.cr_sr & I2C_STATUS_TIP)) {
            break;
        }
    }

    i2c_txr_rxr.data = register_read((uint32_t)&i2cx->txr_rxr);

    return i2c_txr_rxr.b.txr_rxr;
}

#endif
