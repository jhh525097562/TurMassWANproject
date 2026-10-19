#include "rfu_trx.h"
#include "rfu_func.h"
#include "timer_hal.h"

RAMCODE_SECTION static void rf_pin_state_init()
{
    sys_ctrl2_u sys_ctrl2 = {.data = 0};

    sys_ctrl2.data = register_read((uint32_t)&SYSCTRL->sys_ctrl2);
    if (rfu_ctrl.pin1_num == rfu_ctrl.pin2_num) {
        if (0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data &= (0xFFFFFFFF - 1);
        } else if (1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data &= (0xFFFFFFFF - 2);
        } else {
            sys_ctrl2.data &= (0xFFFFFFFF - 4);
        }
    } else {
        if (((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) && (1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num)) ||
            ((0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num) && (1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num))) {
            sys_ctrl2.data &= (0xFFFFFFFF - (1 + 2));
        } else if (((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) && (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) ||
                   ((0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num) && (2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num))) {
            sys_ctrl2.data &= (0xFFFFFFFF - (1 + 4));
        } else if (((1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) && (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) ||
                   ((1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num) && (2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num))) {
            sys_ctrl2.data &= (0xFFFFFFFF - (2 + 4));
        }
    }
    register_write((uint32_t)&SYSCTRL->sys_ctrl2, sys_ctrl2.data);
}

RAMCODE_SECTION void rf_rx_open(void)
{
    union s_RG_RX_EN_CTRL  RG_RX_EN_CTRL  = {.data = 0};
    union s_RG_RX_ADC_CTRL RG_RX_ADC_CTRL = {.data = 0};

    union mac_config_12_u mac_config_12 = {.data = 0};
    sys_ctrl2_u           sys_ctrl2     = {.data = 0};

    uint32_t pin1_rx_state, pin2_rx_state;

    RG_RX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_RX_EN_CTRL);
    RG_RX_EN_CTRL.b.DA_RX_MIX_EN = 1;
    RG_RX_EN_CTRL.b.DA_RX_TIA_EN = 1;
    RG_RX_EN_CTRL.b.DA_CBPF_EN   = 1;
    RG_RX_EN_CTRL.b.DA_RX_LNA_EN = 1;
    register_write((uint32_t)&RF->RG_RX_EN_CTRL, RG_RX_EN_CTRL.data);

    RG_RX_ADC_CTRL.data               = register_read((uint32_t)&RF->RG_RX_ADC_CTRL);
    RG_RX_ADC_CTRL.b.RG_RX_ADC_EN     = 1;
    RG_RX_ADC_CTRL.b.RG_RX_ADC_LDO_EN = 1;
    register_write((uint32_t)&RF->RG_RX_ADC_CTRL, RG_RX_ADC_CTRL.data);

    mac_config_12.data = register_read((uint32_t)&BBU_MAC->mac_config_12);
    sys_ctrl2.data     = register_read((uint32_t)&SYSCTRL->sys_ctrl2);
    if (mac_config_12.b.trx_inv) {
        if (rfu_ctrl.pin1_tx_state) {
            pin1_rx_state = 1;
            pin2_rx_state = 0;
        } else {
            pin1_rx_state = 0;
            pin2_rx_state = 1;
        }
    } else {
        if (rfu_ctrl.pin1_tx_state) {
            pin1_rx_state = 0;
            pin2_rx_state = 1;
        } else {
            pin1_rx_state = 1;
            pin2_rx_state = 0;
        }
    }
    if (rfu_ctrl.pin1_num == rfu_ctrl.pin2_num) {
        if (0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 1)) | pin1_rx_state;
        } else if (1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 2)) | (pin1_rx_state * 2);
        } else {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 4)) | (pin1_rx_state * 4);
        }
    } else {
        if ((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) &&
            (1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 2))) | (pin1_rx_state + pin2_rx_state * 2);
        } else if ((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) &&
                   (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 4))) | (pin1_rx_state + pin2_rx_state * 4);
        } else if ((1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) &&
                   (0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 2))) | (pin2_rx_state + pin1_rx_state * 2);
        } else if ((1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) &&
                   (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (2 + 4))) | (pin1_rx_state * 2 + pin2_rx_state * 4);
        } else if ((2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num) &&
                   (0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 4))) | (pin2_rx_state + pin1_rx_state * 4);
        } else if ((2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num) &&
                   (1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (2 + 4))) | (pin2_rx_state * 2 + pin1_rx_state * 4);
        }
    }
    register_write((uint32_t)&SYSCTRL->sys_ctrl2, sys_ctrl2.data);
}

RAMCODE_SECTION void rf_rx_close(void)
{
    union s_RG_RX_EN_CTRL  RG_RX_EN_CTRL  = {.data = 0};
    union s_RG_RX_ADC_CTRL RG_RX_ADC_CTRL = {.data = 0};

    RG_RX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_RX_EN_CTRL);
    RG_RX_EN_CTRL.b.DA_RX_MIX_EN = 0;
    RG_RX_EN_CTRL.b.DA_RX_TIA_EN = 0;
    RG_RX_EN_CTRL.b.DA_CBPF_EN   = 0;
    RG_RX_EN_CTRL.b.DA_RX_LNA_EN = 0;
    register_write((uint32_t)&RF->RG_RX_EN_CTRL, RG_RX_EN_CTRL.data);
    RG_RX_ADC_CTRL.data               = register_read((uint32_t)&RF->RG_RX_ADC_CTRL);
    RG_RX_ADC_CTRL.b.RG_RX_ADC_EN     = 0;
    RG_RX_ADC_CTRL.b.RG_RX_ADC_LDO_EN = 0;
    register_write((uint32_t)&RF->RG_RX_ADC_CTRL, RG_RX_ADC_CTRL.data);
    rf_pin_state_init();
}

RAMCODE_SECTION void rf_tx_open(void)
{
    union s_DIG_CLK_CTRL     DIG_CLK_CTRL  = {.data = 0};
    union mac_config_12_u    mac_config_12 = {.data = 0};
    sys_ctrl2_u              sys_ctrl2     = {.data = 0};
    volatile s_RG_TX_EN_CTRL RG_TX_EN_CTRL = {.data = 0};

    uint32_t pin1_tx_state, pin2_tx_state;

    // 优化带外杂散
    RG_TX_EN_CTRL.data = 0xfff;
    register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
    // tk2201_pa_ramp(PA_RAMP_UP);

    DIG_CLK_CTRL.data                 = register_read((uint32_t)&RF->DIG_CLK_CTRL);
    DIG_CLK_CTRL.b.DA_CLK_TREE_ADC_EN = 0;
    register_write((uint32_t)&RF->DIG_CLK_CTRL, DIG_CLK_CTRL.data);

    mac_config_12.data = register_read((uint32_t)&BBU_MAC->mac_config_12);
    sys_ctrl2.data     = register_read((uint32_t)&SYSCTRL->sys_ctrl2);
    if (mac_config_12.b.trx_inv) {
        if (rfu_ctrl.pin1_tx_state) {
            pin1_tx_state = 0;
            pin2_tx_state = 1;
        } else {
            pin1_tx_state = 1;
            pin2_tx_state = 0;
        }
    } else {
        if (rfu_ctrl.pin1_tx_state) {
            pin1_tx_state = 1;
            pin2_tx_state = 0;
        } else {
            pin1_tx_state = 0;
            pin2_tx_state = 1;
        }
    }
    if (rfu_ctrl.pin1_num == rfu_ctrl.pin2_num) {
        if (0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 1)) | pin1_tx_state;
        } else if (1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 2)) | (pin1_tx_state * 2);
        } else {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - 4)) | (pin1_tx_state * 4);
        }
    } else {
        if ((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) &&
            (1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 2))) | (pin1_tx_state + pin2_tx_state * 2);
        } else if ((0 == rfu_ctrl.pin1_num || 3 == rfu_ctrl.pin1_num || 6 == rfu_ctrl.pin1_num) &&
                   (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 4))) | (pin1_tx_state + pin2_tx_state * 4);
        } else if ((1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) &&
                   (0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 2))) | (pin2_tx_state + pin1_tx_state * 2);
        } else if ((1 == rfu_ctrl.pin1_num || 4 == rfu_ctrl.pin1_num || 7 == rfu_ctrl.pin1_num) &&
                   (2 == rfu_ctrl.pin2_num || 5 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (2 + 4))) | (pin1_tx_state * 2 + pin2_tx_state * 4);
        } else if ((2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num) &&
                   (0 == rfu_ctrl.pin2_num || 3 == rfu_ctrl.pin2_num || 6 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (1 + 4))) | (pin2_tx_state + pin1_tx_state * 4);
        } else if ((2 == rfu_ctrl.pin1_num || 5 == rfu_ctrl.pin1_num) &&
                   (1 == rfu_ctrl.pin2_num || 4 == rfu_ctrl.pin2_num || 7 == rfu_ctrl.pin2_num)) {
            sys_ctrl2.data = (sys_ctrl2.data & (0xFFFFFFFF - (2 + 4))) | (pin2_tx_state * 2 + pin1_tx_state * 4);
        }
    }
    register_write((uint32_t)&SYSCTRL->sys_ctrl2, sys_ctrl2.data);
}

RAMCODE_SECTION void rf_tx_close(void)
{
    tk2201_pa_ramp(PA_RAMP_DOWN);
    rf_pin_state_init();
}

RAMCODE_SECTION int rf_tx_freq_set(uint32_t freq)
{
    int                   ret           = 0;
    uint8_t               N             = 0; /* 具体含义？ */
    union s_RG_SX_SDM_INT RG_SX_SDM_INT = {.data = 0};
    union s_RG_SX_RD      RG_SX_RD      = {.data = 0};

    N = tk2201_freq_set(freq, FREQ_TX);

    /* 检查是否锁定成功 */
    RG_SX_RD.data = register_read((uint32_t)&RF->RG_SX_RD);
    if (RG_SX_RD.b.RO_SX_LPF_RANGE_STATE) {
        ret = 1;
    }

    /* RG_SX_SDM_DATA=(8,freq<75M),(4,freq<150M), (2,freq<300M), (1,freq<600M), (0,freq<=1200M)*/
    RG_SX_SDM_INT.data = register_read((uint32_t)&RF->RG_SX_SDM_INT);

    if (freq < 90000000) {
        RG_SX_SDM_INT.b.RG_SX_SDM_DATA = 1 << (N - 1);
    } else {
        RG_SX_SDM_INT.b.RG_SX_SDM_DATA = 1 << N;
    }

    register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
    // tk_printf("N:%d, rf[0xC0]0x%x\n", N, register_read((uint32_t)&RF->RG_SX_SDM_INT));

    return ret;
}

RAMCODE_SECTION int rf_rx_freq_set(uint32_t freq)
{
    int                 ret         = 0;
    union s_RG_SX_CTRL1 RG_SX_CTRL1 = {.data = 0};
    union s_RG_SX_CTRL2 RG_SX_CTRL2 = {.data = 0};
    union s_RG_SX_RD    RG_SX_RD    = {.data = 0};

    uint8_t N = 0;

    N = tk2201_freq_set(freq - RFU_TRX_FREQ_OFFSET, FREQ_RX);

    /* 检查是否锁定成功 */
    RG_SX_RD.data = register_read((uint32_t)&RF->RG_SX_RD);
    if (RG_SX_RD.b.RO_SX_LPF_RANGE_STATE) {
        ret = 1;
    }

    RG_SX_CTRL1.data            = register_read((uint32_t)&RF->RG_SX_CTRL1);
    RG_SX_CTRL1.b.RG_SX_LDO_VDD = (4 == N ? 2 : 0xf); // Rx force set to 0xf to reduce power consumption
    register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);
    RG_SX_CTRL2.data            = register_read((uint32_t)&RF->RG_SX_CTRL2);
    RG_SX_CTRL2.b.RG_SX_VCO_PWC = 5; // reduce rx current cosumption
    register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);

    return ret;
}

CODE_BACK_SECTION int rf_tx_gain(int32_t tx_power)
{
    tk2201_tx_gain_set(tx_power);

    return 0;
}

RAMCODE_SECTION int rftx_next_set(uint32_t freq_hz)
{
    int ret = 0;

    if (rfu_ctrl.rf_rx_status) {
        rf_rx_close();
        rfu_ctrl.rf_rx_status = 0;
    }

    if (0 == rfu_ctrl.rf_tx_status) {
        ret = rf_tx_freq_set(freq_hz);
        rf_tx_open();
        rfu_ctrl.rf_tx_status = 1;
        rfu_ctrl.rf_last_freq = freq_hz;
    } else {
        if (freq_hz != rfu_ctrl.rf_last_freq) {
            ret = rf_tx_freq_set(freq_hz);

            rfu_ctrl.rf_last_freq = freq_hz;
        }
    }

    return ret;
}

RAMCODE_SECTION int rfrx_next_set(uint32_t freq_hz)
{
    int ret = 0;

    if (rfu_ctrl.rf_tx_status) {
        rf_tx_close();
        rfu_ctrl.rf_tx_status = 0;
    }

    if (0 == rfu_ctrl.rf_rx_status) {
        ret = rf_rx_freq_set(freq_hz);
        rf_rx_open();
        rfu_ctrl.rf_rx_status = 1;
        rfu_ctrl.rf_last_freq = freq_hz;
    } else {
        if (freq_hz != rfu_ctrl.rf_last_freq) {
            ret = rf_rx_freq_set(freq_hz);

            rfu_ctrl.rf_last_freq = freq_hz;
        }
    }

    return ret;
}

RAMCODE_SECTION void rf_idle_next_set(void)
{
    if (rfu_ctrl.rf_rx_status) {
        rf_rx_close();
        rfu_ctrl.rf_rx_status = 0;
    }

    if (rfu_ctrl.rf_tx_status) {
        rf_tx_close();
        rfu_ctrl.rf_tx_status = 0;
    }
}
