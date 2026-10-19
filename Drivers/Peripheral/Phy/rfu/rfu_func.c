#include "rfu_func.h"
#include "tk8620_soc.h"
#include "pwr_manager.h"
#include "tk_printf.h"
#include "bbu_operation.h" // todo: why need? 使用到了bbu_ctrl的参数信息！rf层的补丁是否有其他的统一的修改方式？

#define TX_GAIN_LUT_MAX 61

/** @brief VCO手动保存参数，频率校准用 */
struct rf_freq_vco_param_s {
    uint8_t  freq_id;              /**< 发送或者接收频率类型 */
    uint32_t vco_freq[2];          /**< 频率 */
    uint32_t vco_t_code[2];        /**< 寄存器缓存值 */
    uint32_t vco_p_code[2];        /**< 寄存器缓存值 */
    uint32_t vco_aac[2];           /**< 寄存器缓存值 */
    uint8_t  freq_div_n[2];        /**< 寄存器缓存值 */
    uint32_t rx_freq_reg_cache[8]; /**< 寄存器缓存值 */
    uint32_t tx_freq_reg_cache[8]; /**< 寄存器缓存值 */
};

/** @brief 发送功率 */
struct tx_gain_lut_s {
    uint16_t tx_paldo_trim;      /**< 84寄存器配置值 */
    uint16_t tx_pa_bias;         /**< 88寄存器配置值 */
    uint16_t tx_pa_gain_and_sel; /**< 90寄存器配置值 */
    int      tx_power;           /**< 功率值，-40~20dBm */
};

static struct tx_gain_lut_s tx_gain_lut[TX_GAIN_LUT_MAX] = {
    {0x1c, 0x4000, 0x0c0e, 20 },
    {0x1a, 0x2000, 0x0c0e, 19 },
    {0x1e, 0x1000, 0x0c0e, 18 },
    {0x1e, 0x8000, 0x0c0c, 17 },
    {0x14, 0x0200, 0x0c0f, 16 },
    {0x1d, 0x1000, 0x0c0c, 15 },
    {0x17, 0x0200, 0x0c0e, 14 },
    {0x10, 0x0800, 0x0c0c, 13 },
    {0x12, 0x0100, 0x0c0e, 12 },
    {0x1f, 0x0200, 0x0c0c, 11 },
    {0x16, 0x2000, 0x0c08, 10 },
    {0x13, 0x1000, 0x0c08, 9  },
    {0x1f, 0x0800, 0x0c08, 8  },
    {0x14, 0x0040, 0x0c0e, 7  },
    {0x1f, 0x0020, 0x0c0f, 6  },
    {0x16, 0x0200, 0x0c08, 5  },
    {0x1f, 0x0040, 0x0c0c, 4  },
    {0x12, 0x0100, 0x0c08, 3  },
    {0x08, 0x0100, 0x0c08, 2  },
    {0x1f, 0x0080, 0x0c08, 1  },
    {0x18, 0x0020, 0x0c0c, 0  },
    {0x08, 0x0020, 0x0c0c, -1 },
    {0x0f, 0x0040, 0x0c08, -2 },
    {0x06, 0x0040, 0x0c08, -3 },
    {0x04, 0x0040, 0x0c08, -4 },
    {0x10, 0x0010, 0x0c0c, -5 },
    {0x0d, 0x0020, 0x0c08, -6 },
    {0x08, 0x0020, 0x0c08, -7 },
    {0x06, 0x0008, 0x0c0f, -8 },
    {0x0f, 0x0008, 0x0c0e, -9 },
    {0x0a, 0x0008, 0x0c0e, -10},
    {0x10, 0x0010, 0x0c08, -11},
    {0x06, 0x0010, 0x0c08, -12},
    {0x03, 0x0010, 0x0c08, -13},
    {0x15, 0x0004, 0x0ccf, -14},
    {0x1f, 0x0004, 0x0c8f, -15},
    {0x18, 0x0004, 0x0c8f, -16},
    {0x1f, 0x0004, 0x0c0f, -17},
    {0x18, 0x0008, 0x0c08, -18},
    {0x12, 0x0008, 0x0c08, -19},
    {0x17, 0x0004, 0x0c0e, -20},
    {0x0b, 0x0004, 0x0c0e, -21},
    {0x07, 0x0004, 0x0c0e, -22},
    {0x00, 0x0008, 0x0c08, -23},
    {0x14, 0x0004, 0x0c0c, -24},
    {0x0c, 0x0004, 0x0c0c, -25},
    {0x05, 0x0004, 0x0c0c, -26},
    {0x00, 0x0004, 0x0c0c, -27},
    {0x17, 0x0002, 0x0fff, -28},
    {0x10, 0x0002, 0x0fff, -29},
    {0x14, 0x0004, 0x0c08, -30},
    {0x09, 0x0004, 0x0c08, -31},
    {0x03, 0x0004, 0x0c08, -32},
    {0x00, 0x0004, 0x0c08, -33},
    {0x1d, 0x0002, 0x0c8f, -34},
    {0x01, 0x0001, 0x0eff, -35},
    {0x05, 0x0001, 0x0cff, -36},
    {0x03, 0x0001, 0x0cef, -37},
    {0x03, 0x0001, 0x0ccf, -38},
    {0x01, 0x0001, 0x0c8f, -39},
    {0x0c, 0x0001, 0x0c8f, -40},
};

static struct rf_freq_vco_param_s rf_freq_vco_param;

struct rfu_ctrl_s rfu_ctrl = {
    .rf_pwr        = 20,
    .rf_tx_status  = 0,
    .offset_ppm    = 0,
    .pin1_num      = 1,
    .pin2_num      = 2,
    .pin1_tx_state = 1,
};

/**
 * @brief        rf 空闲，关掉，用于降低功耗
 */
__attribute__((unused)) static void rf_idle(void)
{
    union s_RG_RX_EN_CTRL  RG_RX_EN_CTRL  = {.data = 0};
    union s_RG_RX_ADC_CTRL RG_RX_ADC_CTRL = {.data = 0};
    sys_ctrl2_u            sys_ctrl2      = {.data = 0};

    tk2201_pa_ramp(PA_RAMP_DOWN);

    RG_RX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_RX_EN_CTRL);
    RG_RX_EN_CTRL.b.DA_RX_MIX_EN = 0;
    RG_RX_EN_CTRL.b.DA_RX_TIA_EN = 0;
    RG_RX_EN_CTRL.b.DA_CBPF_EN   = 0;
    RG_RX_EN_CTRL.b.DA_RX_LNA_EN = 0;
    register_write((uint32_t)&RF->RG_RX_EN_CTRL, RG_RX_EN_CTRL.data);

    RG_RX_ADC_CTRL.data               = register_read((uint32_t)&RF->RG_RX_ADC_CTRL);
    RG_RX_ADC_CTRL.b.RG_RX_ADC_LDO_EN = 0;
    register_write((uint32_t)&RF->RG_RX_ADC_CTRL, RG_RX_ADC_CTRL.data);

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

CODE_BACK_SECTION void tk2201_tx_gain_set(int32_t tx_power)
{
    uint32_t gain = 0;

    union s_RG_TX_BIAS_CTRL0 RG_TX_BIAS_CTRL0 = {.data = 0};
    union s_RG_TX_BIAS_CTRL1 RG_TX_BIAS_CTRL1 = {.data = 0};
    union s_RG_TX_PA_RAMP1   RG_TX_PA_RAMP1   = {.data = 0};

    for (gain = 0; gain < TX_GAIN_LUT_MAX; gain++) {
        if (tx_power >= tx_gain_lut[gain].tx_power) {
            break;
        }
    }

    if (gain == TX_GAIN_LUT_MAX) {
        gain -= 1;
    }

    RG_TX_BIAS_CTRL0.data               = register_read((uint32_t)&RF->RG_TX_BIAS_CTRL0);
    RG_TX_BIAS_CTRL0.b.DA_TX_PALDO_TRIM = tx_gain_lut[gain].tx_paldo_trim;
    register_write((uint32_t)&RF->RG_TX_BIAS_CTRL0, RG_TX_BIAS_CTRL0.data);

    RG_TX_BIAS_CTRL1.data         = register_read((uint32_t)&RF->RG_TX_BIAS_CTRL1);
    RG_TX_BIAS_CTRL1.b.RG_PA_BIAS = tx_gain_lut[gain].tx_pa_bias;
    register_write((uint32_t)&RF->RG_TX_BIAS_CTRL1, RG_TX_BIAS_CTRL1.data);

    RG_TX_PA_RAMP1.data = tx_gain_lut[gain].tx_pa_gain_and_sel;
    register_write((uint32_t)&RF->RG_TX_PA_RAMP1, RG_TX_PA_RAMP1.data);
}

/**
 * @brief        bg校准，属于RF校准步骤
 */
CODE_BACK_SECTION static void tk2201_calib_bg(void)
{
    union s_RG_TOP_CTRL     RG_TOP_CTRL     = {.data = 0};
    union s_RG_BG_RCAL_MAN  RG_BG_RCAL_MAN  = {.data = 0};
    union s_RG_BG_RCAL_CTRL RG_BG_RCAL_CTRL = {.data = 0};
    union s_RG_BG_RCAL_RD   RG_BG_RCAL_RD   = {.data = 0};

    RG_TOP_CTRL.data = 0x403; // DA_BG_EN = 1; RG_DVDD_LDO_EN = 1;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);

    RG_TOP_CTRL.data = 0x452; // DA_RF_LDO_RST = 0;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);

    RG_BG_RCAL_MAN.data = 0x0;
    register_write((uint32_t)&RF->RG_BG_RCAL_MAN, RG_BG_RCAL_MAN.data);

    RG_BG_RCAL_CTRL.data                  = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
    RG_BG_RCAL_CTRL.b.RG_BG_CMP_ENG       = 0;
    RG_BG_RCAL_CTRL.b.RG_BG_BIT           = 6;
    RG_BG_RCAL_CTRL.b.RG_BG_RCAL_WAITTIME = 0xff; // 100
    register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);

    RG_BG_RCAL_CTRL.data            = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
    RG_BG_RCAL_CTRL.b.RG_BG_RCAL_EN = 1;
    register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);

    for (int rg_bg_bit = 6; rg_bg_bit >= 0; rg_bg_bit--) {
        delay_us(10);
        RG_BG_RCAL_CTRL.data        = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
        RG_BG_RCAL_CTRL.b.RG_BG_BIT = rg_bg_bit;
        register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
        RG_BG_RCAL_CTRL.b.RG_BG_BIT_SET = 1;
        RG_BG_RCAL_CTRL.b.RG_BG_BIT     = rg_bg_bit;
        register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
        delay_us(10);
        // 先写bit，再写set

        RG_BG_RCAL_CTRL.data            = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
        RG_BG_RCAL_CTRL.b.RG_BG_BIT_SET = 0;
        register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
        delay_us(10);
    }

    RG_BG_RCAL_RD.data                       = register_read((uint32_t)&RF->RG_BG_RCAL_RD);
    RG_BG_RCAL_MAN.b.RG_BG_RCAL_PTAT_MAN_SEL = 0x1;
    RG_BG_RCAL_MAN.b.RG_BG_RCAL_PTAT_MAN_VAL = RG_BG_RCAL_RD.b.RO_BG_PTAT_CAL_I;
    register_write((uint32_t)&RF->RG_BG_RCAL_MAN, RG_BG_RCAL_MAN.data);

    RG_BG_RCAL_CTRL.data            = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
    RG_BG_RCAL_CTRL.b.RG_BG_RCAL_EN = 0;
    register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
    delay_us(10);

    RG_BG_RCAL_CTRL.data             = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
    RG_BG_RCAL_CTRL.b.RG_BG_RCAL_EN  = 1;
    RG_BG_RCAL_CTRL.b.RG_BG_IOUT_SEL = 1;
    register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);

    for (int rg_bg_bit = 6; rg_bg_bit >= 0; rg_bg_bit--) {
        RG_BG_RCAL_CTRL.data = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
        delay_us(10);
        RG_BG_RCAL_CTRL.b.RG_BG_BIT_SET = 1;
        RG_BG_RCAL_CTRL.b.RG_BG_BIT     = rg_bg_bit;
        register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
        RG_BG_RCAL_CTRL.data = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
        delay_us(10);
        RG_BG_RCAL_CTRL.b.RG_BG_BIT_SET = 0;
        register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
        delay_us(10);
    }

    RG_BG_RCAL_RD.data                     = register_read((uint32_t)&RF->RG_BG_RCAL_RD);
    RG_BG_RCAL_MAN.b.RG_BG_RCAL_ZT_MAN_SEL = 0x1;
    RG_BG_RCAL_MAN.b.RG_BG_RCAL_ZT_MAN_VAL = RG_BG_RCAL_RD.b.RO_BG_ZT_CAL_I;
    register_write((uint32_t)&RF->RG_BG_RCAL_MAN, RG_BG_RCAL_MAN.data);
    pwr_manager_wakeup_bg_param_set(RG_BG_RCAL_MAN.b.RG_BG_RCAL_PTAT_MAN_VAL, RG_BG_RCAL_MAN.b.RG_BG_RCAL_ZT_MAN_VAL);

    RG_BG_RCAL_CTRL.data             = register_read((uint32_t)&RF->RG_BG_RCAL_CTRL);
    RG_BG_RCAL_CTRL.b.RG_BG_IOUT_SEL = 0;
    RG_BG_RCAL_CTRL.b.RG_BG_RCAL_EN  = 0;
    RG_BG_RCAL_CTRL.b.RG_BG_TR       = 7;
    register_write((uint32_t)&RF->RG_BG_RCAL_CTRL, RG_BG_RCAL_CTRL.data);
}

/**
 * @brief        rxrc校准，属于RF校准步骤
 */
CODE_BACK_SECTION static void tk2201_calib_rxrc(void)
{
    uint32_t result = 0;

    union s_RG_RX_EN_CTRL   RG_RX_EN_CTRL   = {.data = 0};
    union s_RG_RX_CBPF_CTRL RG_RX_CBPF_CTRL = {.data = 0};
    union s_RG_TOP_CTRL     RG_TOP_CTRL     = {.data = 0};
    union s_RG_RXRC_CTRL0   RG_RXRC_CTRL0   = {.data = 0};
    union s_RG_RXRC_CTRL1   RG_RXRC_CTRL1   = {.data = 0};
    union s_RG_RXRC_CTRL2   RG_RXRC_CTRL2   = {.data = 0};
    union s_RG_RXRC_CTRL3   RG_RXRC_CTRL3   = {.data = 0};

    // pre config RXRC
    RG_RX_CBPF_CTRL.data                  = register_read((uint32_t)&RF->RG_RX_CBPF_CTRL);
    RG_RX_CBPF_CTRL.b.RG_CBPF_BIQUAD_C1   = 0x80;
    RG_RX_CBPF_CTRL.b.RG_RX_CBPF_C_MANUAL = 0x0;
    register_write((uint32_t)&RF->RG_RX_CBPF_CTRL, RG_RX_CBPF_CTRL.data);

    RG_RX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_RX_EN_CTRL);
    RG_RX_EN_CTRL.b.DA_RX_LNA_EN = 1;
    RG_RX_EN_CTRL.b.DA_RX_MIX_EN = 1;
    RG_RX_EN_CTRL.b.DA_RX_TIA_EN = 1;
    RG_RX_EN_CTRL.b.DA_CBPF_EN   = 1;
    register_write((uint32_t)&RF->RG_RX_EN_CTRL, RG_RX_EN_CTRL.data);

    RG_TOP_CTRL.data = 0x603;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);
    RG_TOP_CTRL.data = 0x602;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);
    RG_RXRC_CTRL0.b.RG_RX_RCK_EN = 0;
    RG_RXRC_CTRL0.b.RG_RXRC_T0   = 0x2bc;
    register_write((uint32_t)&RF->RG_RXRC_CTRL0, RG_RXRC_CTRL0.data);
    RG_RXRC_CTRL1.b.RG_RXRC_T2 = 0x28a;
    RG_RXRC_CTRL1.b.RG_RXRC_T1 = 0xc8;
    register_write((uint32_t)&RF->RG_RXRC_CTRL1, RG_RXRC_CTRL1.data);
    RG_RXRC_CTRL2.b.RG_RXRC_T4 = 0x262;
    RG_RXRC_CTRL2.b.RG_RXRC_T3 = 0x332;
    register_write((uint32_t)&RF->RG_RXRC_CTRL2, RG_RXRC_CTRL2.data);
    RG_RXRC_CTRL3.b.RG_RXRC_T6 = 0x272;
    RG_RXRC_CTRL3.b.RG_RXRC_T5 = 0xbf1;
    register_write((uint32_t)&RF->RG_RXRC_CTRL3, RG_RXRC_CTRL3.data);
    RG_RXRC_CTRL0.b.RG_RX_RCK_EN = 1;
    register_write((uint32_t)&RF->RG_RXRC_CTRL0, RG_RXRC_CTRL0.data);

    delay_us(100);
    result = register_read((uint32_t)&RF->RG_RXRC_RD);
    // tk_printf("rxrc:%lx\r\n", result);
    RG_RX_CBPF_CTRL.data                  = register_read((uint32_t)&RF->RG_RX_CBPF_CTRL);
    RG_RX_CBPF_CTRL.b.RG_RX_CBPF_C_MANUAL = 1;
    RG_RX_CBPF_CTRL.b.RG_CBPF_BIQUAD_C1   = ((24 == bbu_ctrl.slot_ctx[0].rate_mode) ? 0x55 : (result & 0xff));
    register_write((uint32_t)&RF->RG_RX_CBPF_CTRL, RG_RX_CBPF_CTRL.data);
}

/**
 * @brief        PA开关控制
 * @param[in]    ramp_type: 缓开或者缓关
 */
CODE_BACK_SECTION void tk2201_pa_ramp(enum pa_ramp_type_e ramp_type)
{
    union s_RG_TX_EN_CTRL RG_TX_EN_CTRL = {.data = 0};
    union s_DIG_CLK_CTRL  DIG_CLK_CTRL  = {.data = 0};

    if (ramp_type == PA_RAMP_UP) {
        RG_TX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_TX_EN_CTRL);
        RG_TX_EN_CTRL.b.DA_TX_LDO_EN = 0x1;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        delay_us(10); // DA_TX_LDO_EN need set before other signal 20us
        RG_TX_EN_CTRL.b.DA_TX_PALDO_EN = 0x1;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        delay_us(100); // if use paldo power,DA_TX_PA_LDO_EN open need 200us delay
        RG_TX_EN_CTRL.b.DA_TX_TOP_EN       = 0x1;
        RG_TX_EN_CTRL.b.DA_TX_TOP_IBIAS_EN = 0x1;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_DCA_EN       = 0x1;
        RG_TX_EN_CTRL.b.DA_TX_DCA_IBIAS_EN = 0x1;
        RG_TX_EN_CTRL.b.RG_TX_DCA_N_EN     = 0x1;
        RG_TX_EN_CTRL.b.RG_TX_DCA_P_EN     = 0x1;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PA_DRV_EN = 0x1;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PA_EN = 0x1;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PA_BIAS_EN = 0x1;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PA_VBCAS_EN = 0x1;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);

        DIG_CLK_CTRL.data                 = register_read((uint32_t)&RF->DIG_CLK_CTRL);
        DIG_CLK_CTRL.b.DA_CLK_TREE_ADC_EN = 0;
        register_write((uint32_t)&RF->DIG_CLK_CTRL, DIG_CLK_CTRL.data);
    } else if (ramp_type == PA_RAMP_DOWN) {
        RG_TX_EN_CTRL.data                = register_read((uint32_t)&RF->RG_TX_EN_CTRL);
        RG_TX_EN_CTRL.b.DA_TX_PA_VBCAS_EN = 0x0;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        delay_us(50); // 优化带外杂散
        RG_TX_EN_CTRL.b.DA_TX_PA_BIAS_EN = 0x0;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        delay_us(100); // 优化带外杂散
        RG_TX_EN_CTRL.b.DA_TX_PA_EN = 0x0;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PA_DRV_EN = 0x0;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_DCA_EN       = 0x0;
        RG_TX_EN_CTRL.b.DA_TX_DCA_IBIAS_EN = 0x0;
        RG_TX_EN_CTRL.b.RG_TX_DCA_N_EN     = 0x0;
        RG_TX_EN_CTRL.b.RG_TX_DCA_P_EN     = 0x0;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_TOP_EN       = 0x0;
        RG_TX_EN_CTRL.b.DA_TX_TOP_IBIAS_EN = 0x0;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_PALDO_EN = 0x0;
        // register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        RG_TX_EN_CTRL.b.DA_TX_LDO_EN = 0x0;
        register_write((uint32_t)&RF->RG_TX_EN_CTRL, RG_TX_EN_CTRL.data);
        delay_us(50); // 优化带外杂散

        DIG_CLK_CTRL.data                 = register_read((uint32_t)&RF->DIG_CLK_CTRL);
        DIG_CLK_CTRL.b.DA_CLK_TREE_ADC_EN = 1;
        register_write((uint32_t)&RF->DIG_CLK_CTRL, DIG_CLK_CTRL.data);
    }
}

CODE_BACK_SECTION void tk2201_freq_reg_cache_save(void)
{
    if (rf_freq_vco_param.freq_id == FREQ_TX) {
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_CTRL1]      = register_read((uint32_t)&RF->RG_SX_CTRL1);
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_EN_CTRL]    = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_CTRL0]      = register_read((uint32_t)&RF->RG_SX_CTRL0);
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_FCAL_CTRL1] = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1);
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_SDM_INT]    = register_read((uint32_t)&RF->RG_SX_SDM_INT);
        rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_SDM_FRAC]   = register_read((uint32_t)&RF->RG_SX_SDM_FRAC);
    } else if (rf_freq_vco_param.freq_id == FREQ_RX) {
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_CTRL1]      = register_read((uint32_t)&RF->RG_SX_CTRL1);
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_EN_CTRL]    = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_CTRL0]      = register_read((uint32_t)&RF->RG_SX_CTRL0);
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_FCAL_CTRL1] = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1);
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_SDM_INT]    = register_read((uint32_t)&RF->RG_SX_SDM_INT);
        rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_SDM_FRAC]   = register_read((uint32_t)&RF->RG_SX_SDM_FRAC);
    }
}

RAMCODE_SECTION uint8_t tk2201_freq_calculate(uint32_t freq, enum freq_set_type_e freq_set_mode)
{
    uint64_t s_val          = 0;
    uint64_t f_lo           = 0;
    uint32_t sx_sdm_frac    = 0;
    uint32_t sx_fcal_target = 0;
    uint32_t sx_sdm_int     = 0;
    uint32_t sx_sdm_frac_c  = 0;
    uint8_t  count_window   = 0;
    uint8_t  N              = 0;

    union s_RG_SX_EN_CTRL    RG_SX_EN_CTRL    = {.data = 0};
    union s_RG_SX_CTRL1      RG_SX_CTRL1      = {.data = 0};
    union s_RG_SX_CTRL0      RG_SX_CTRL0      = {.data = 0};
    union s_RG_SX_CTRL2      RG_SX_CTRL2      = {.data = 0};
    union s_RG_SX_FCAL_CTRL1 RG_SX_FCAL_CTRL1 = {.data = 0};
    union s_RG_SX_SDM_INT    RG_SX_SDM_INT    = {.data = 0};
    union s_RG_SX_SDM_FRAC   RG_SX_SDM_FRAC   = {.data = 0};
    union s_RG_SX_FCAL_CTRL2 RG_SX_FCAL_CTRL2 = {.data = 0};

    if (FREQ_SET_AUTO_CAL == freq_set_mode) {
        // read for RG_SX_FCAL_WINDOWTIME
        RG_SX_FCAL_CTRL2.data = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL2);
        count_window          = RG_SX_FCAL_CTRL2.b.RG_SX_FCAL_WINDOWTIME;

        for (uint8_t i = 0; i < 5; i++) {
            s_val = (uint64_t)freq * (2 << i);
            if (s_val > 1200000000 && s_val < 2880000000) {
                f_lo = s_val;
                N    = i;
            } else if (s_val >= 2880000000) {
                break;
            }
        }
        rf_freq_vco_param.freq_div_n[rf_freq_vco_param.freq_id] = N;

        if (f_lo > 1750000000) {
            RG_SX_EN_CTRL.data                     = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
            RG_SX_CTRL1.data                       = register_read((uint32_t)&RF->RG_SX_CTRL1);
            RG_SX_CTRL1.b.RG_SX_FREQ_BAND_SEL      = 0;
            RG_SX_EN_CTRL.b.RG_SX_VCO_HF_EN        = 1;
            RG_SX_EN_CTRL.b.RG_SX_VCO_LF_EN        = 0;
            RG_SX_EN_CTRL.b.RG_SX_VCO_HF_BUFFER_EN = 1;
            RG_SX_EN_CTRL.b.RG_SX_VCO_LF_BUFFER_EN = 0;
            register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);
            register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
        } else {
            RG_SX_EN_CTRL.data                     = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
            RG_SX_CTRL1.data                       = register_read((uint32_t)&RF->RG_SX_CTRL1);
            RG_SX_CTRL1.b.RG_SX_FREQ_BAND_SEL      = 1;
            RG_SX_EN_CTRL.b.RG_SX_VCO_HF_EN        = 0;
            RG_SX_EN_CTRL.b.RG_SX_VCO_LF_EN        = 1;
            RG_SX_EN_CTRL.b.RG_SX_VCO_HF_BUFFER_EN = 0;
            RG_SX_EN_CTRL.b.RG_SX_VCO_LF_BUFFER_EN = 1;
            register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);
            register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
        }

        RG_SX_CTRL1.data             = register_read((uint32_t)&RF->RG_SX_CTRL1);
        RG_SX_CTRL1.b.RG_SX_LDO_VDD  = 0xf; // force set to 7 to reduce power consumption
        RG_SX_CTRL1.b.RG_SX_LOG_BAND = (16 >> (4 - N));
        register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);

        RG_SX_CTRL0.data               = register_read((uint32_t)&RF->RG_SX_CTRL0);
        RG_SX_CTRL0.b.RG_SX_CP_DOWN    = 0x02;
        RG_SX_CTRL0.b.RG_SX_CP_OFFSET  = 0xf;
        RG_SX_CTRL0.b.RG_SX_LOG_DIV_EN = N == 0 ? 1 : (15 >> (4 - N)); // N == 4 ? 1 : (15 >>  N);
        register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);

        RG_SX_CTRL2.data = register_read((uint32_t)&RF->RG_SX_CTRL2);
        if (4 == N) {
            f_lo                           = f_lo / 2;
            RG_SX_CTRL2.b.RG_SX_PREDIV_SEL = 0;
        } else {
            RG_SX_CTRL2.b.RG_SX_PREDIV_SEL = 1;
        }
        register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);

        //	vco div
        sx_fcal_target = (f_lo * count_window + (1000000000)) / 128000000;

        RG_SX_FCAL_CTRL1.data                = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1);
        RG_SX_FCAL_CTRL1.b.RG_SX_FCAL_TARGET = sx_fcal_target;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, RG_SX_FCAL_CTRL1.data);

        sx_sdm_int                    = f_lo / (32000000);
        RG_SX_SDM_INT.data            = register_read((uint32_t)&RF->RG_SX_SDM_INT);
        RG_SX_SDM_INT.b.RG_SX_SDM_INT = sx_sdm_int;
        register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);

        sx_sdm_frac_c = f_lo - (sx_sdm_int * 32000000);
        sx_sdm_frac   = (uint64_t)sx_sdm_frac_c * 131072 / 125000;

        RG_SX_SDM_FRAC.data             = register_read((uint32_t)&RF->RG_SX_SDM_FRAC);
        RG_SX_SDM_FRAC.b.RG_SX_SDM_FRAC = sx_sdm_frac;
        register_write((uint32_t)&RF->RG_SX_SDM_FRAC, RG_SX_SDM_FRAC.data);

        // save cache
        tk2201_freq_reg_cache_save();
    } else {
        if (rf_freq_vco_param.freq_id == FREQ_TX) {
            register_write((uint32_t)&RF->RG_SX_CTRL1, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_CTRL1]);
            register_write((uint32_t)&RF->RG_SX_EN_CTRL, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_EN_CTRL]);
            register_write((uint32_t)&RF->RG_SX_CTRL0, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_CTRL0]);
            register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_FCAL_CTRL1]);
            register_write((uint32_t)&RF->RG_SX_SDM_INT, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_SDM_INT]);
            register_write((uint32_t)&RF->RG_SX_SDM_FRAC, rf_freq_vco_param.tx_freq_reg_cache[RF_FREQ_RG_SX_SDM_FRAC]);
        } else if (rf_freq_vco_param.freq_id == FREQ_RX) {
            register_write((uint32_t)&RF->RG_SX_CTRL1, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_CTRL1]);
            register_write((uint32_t)&RF->RG_SX_EN_CTRL, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_EN_CTRL]);
            register_write((uint32_t)&RF->RG_SX_CTRL0, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_CTRL0]);
            register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_FCAL_CTRL1]);
            register_write((uint32_t)&RF->RG_SX_SDM_INT, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_SDM_INT]);
            register_write((uint32_t)&RF->RG_SX_SDM_FRAC, rf_freq_vco_param.rx_freq_reg_cache[RF_FREQ_RG_SX_SDM_FRAC]);
        }
    }

    return rf_freq_vco_param.freq_div_n[rf_freq_vco_param.freq_id];
}

/**
 * @brief        VCO锁定
 * @param[in]    freq_set_mode: ？
 * @note         用于频率设置
 */
static RAMCODE_SECTION void tk2201_calib_vco(enum freq_set_type_e freq_set_mode)
{
    uint8_t  result_acc = 0;
    uint32_t read_data  = 0;

    union s_RG_TOP_CTRL      RG_TOP_CTRL      = {.data = 0};
    union s_RG_SX_EN_CTRL    RG_SX_EN_CTRL    = {.data = 0};
    union s_RG_SX_CTRL2      RG_SX_CTRL2      = {.data = 0};
    union s_RG_SX_FCAL_CTRL0 RG_SX_FCAL_CTRL0 = {.data = 0};
    union s_RG_SX_FCAL_CTRL1 RG_SX_FCAL_CTRL1 = {.data = 0};
    union s_RG_SX_FCAL_CTRL5 RG_SX_FCAL_CTRL5 = {.data = 0};
    union s_RG_SX_SDM_CTRL   RG_SX_SDM_CTRL   = {.data = 0};
    union s_RG_SX_FCAL_RD1   RG_SX_FCAL_RD1   = {.data = 0};

    RG_TOP_CTRL.data = register_read((uint32_t)&RF->RG_TOP_CTRL);
    // RG_TOP_CTRL.b.DA_RF_LDO_RST = 1;
    // RG_TOP_CTRL.b.DA_BG_EN = 1;
    // RG_TOP_CTRL.b.RG_RF_RXRF_LDO_EN = 1;
    // RG_TOP_CTRL.b.RG_RF_RXIF_LDO_EN = 1;
    // RG_TOP_CTRL.b.RG_DVDD_LDO_EN = 1;
    RG_TOP_CTRL.data |= 0x703;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);
    RG_TOP_CTRL.b.DA_RF_LDO_RST = 0;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);

    RG_SX_EN_CTRL.data = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
    // RG_SX_EN_CTRL.b.DA_SX_RST_N       = 0;
    // RG_SX_EN_CTRL.b.RG_SX_DAC_EN      = 0;
    // RG_SX_EN_CTRL.b.RG_SX_IBIAS_EN    = 1;
    // RG_SX_EN_CTRL.b.RG_SDM_EN         = 1;
    // RG_SX_EN_CTRL.b.RG_SX_LPF_COMP_EN = 1;
    // RG_SX_EN_CTRL.b.RG_SX_VAR_EN      = 1;
    // RG_SX_EN_CTRL.b.RG_SX_VCO_PD_EN   = 1;
    // RG_SX_EN_CTRL.b.DA_SX_CP_EN       = 1;
    // RG_SX_EN_CTRL.b.DA_SX_HF_LDO_EN   = 1;
    // RG_SX_EN_CTRL.b.DA_SX_LF_LDO_EN   = 1;
    // RG_SX_EN_CTRL.b.DA_PD_MMD         = 0;
    RG_SX_EN_CTRL.data |= 0x1e1e;
    RG_SX_EN_CTRL.data &= ~0x6001;
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
    RG_SX_EN_CTRL.b.DA_SX_RST_N = 1;
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);

    if (freq_set_mode == FREQ_SET_AUTO_CAL) {
        RG_SX_SDM_CTRL.data                      = register_read((uint32_t)&RF->RG_SX_SDM_CTRL);
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DELAY         = 0x16;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DITHER_SHIFT  = 0x4;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DATA_SEL      = 0;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DATA_TC       = 0;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DITHER_EN     = 1;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_INPUT_ZERO_EN = 1;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_CLK_SEL       = 1;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_FRAC_EN       = 1;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N         = 0;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_SDM_CTRL.b.RG_SX_SDM_FRAC_EN = 0;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N   = 1;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_FCAL_CTRL0.data                  = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL0);
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_T    = 0;
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_P    = 0;
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_MODE_SEL = 0;
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_EN       = 0;
        RG_SX_FCAL_CTRL0.b.DA_SX_VCO_CAL_RST_N = 0;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
        RG_SX_FCAL_CTRL0.b.DA_SX_VCO_CAL_RST_N = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        RG_SX_FCAL_CTRL5.data                = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL5);
        RG_SX_FCAL_CTRL5.b.RG_SX_VCO_ACAL_EN = 0;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);

        // VCO P CODE Calibration
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DELAY         = 0x1e;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_DITHER_SHIFT  = 0x3;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_INPUT_ZERO_EN = 0;
        RG_SX_SDM_CTRL.b.RG_SX_SDM_FRAC_EN       = 1;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_EN = 0;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_EN = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
        delay_us(50);
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_EN = 0;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        // AAC Calibration
        RG_SX_FCAL_CTRL5.b.RG_SX_VCO_ACAL_EN = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);
        read_data                   = register_read((uint32_t)&RF->RG_SX_FCAL_RD0) & 0xff;
        result_acc                  = read_data == 0xff ? 0 : read_data == 0xfe ? 1
                                                          : read_data == 0xfc   ? 2
                                                          : read_data == 0xf8   ? 3
                                                          : read_data == 0xf0   ? 4
                                                          : read_data == 0xe0   ? 5
                                                          : read_data == 0xc0   ? 6
                                                          : read_data == 0x80   ? 7
                                                                                : 7;
        RG_SX_CTRL2.data            = register_read((uint32_t)&RF->RG_SX_CTRL2);
        RG_SX_CTRL2.b.RG_SX_VCO_PWC = result_acc; // auto set val
        register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);

        // VCO T CODE Calibration
        RG_SX_FCAL_CTRL5.b.RG_SX_VCO_ACAL_EN = 0;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);

        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_MODE_SEL = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_EN = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        delay_us(60);
        RG_SX_FCAL_RD1.data                                     = register_read((uint32_t)&RF->RG_SX_FCAL_RD1);
        rf_freq_vco_param.vco_p_code[rf_freq_vco_param.freq_id] = RG_SX_FCAL_RD1.b.RO_DA_SX_VCOC_P;
        rf_freq_vco_param.vco_t_code[rf_freq_vco_param.freq_id] = RG_SX_FCAL_RD1.b.RO_DA_SX_VCOC_T;
        rf_freq_vco_param.vco_aac[rf_freq_vco_param.freq_id]    = result_acc;
        pwr_manager_wakeup_vco_param_set(RG_SX_FCAL_RD1.b.RO_DA_SX_VCOC_T, RG_SX_FCAL_RD1.b.RO_DA_SX_VCOC_P, result_acc);
    } else if (freq_set_mode == FREQ_SET_WAKEUP_MUAL_CAL) {
        RG_SX_SDM_CTRL.data              = register_read((uint32_t)&RF->RG_SX_SDM_CTRL);
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N = 0;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_SDM_CTRL.data              = register_read((uint32_t)&RF->RG_SX_SDM_CTRL);
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N = 1;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_FCAL_CTRL0.data               = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL0);
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_T = 1;
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_P = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        RG_SX_FCAL_CTRL1.data           = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1);
        RG_SX_FCAL_CTRL1.b.RG_SX_VCOC_T = pwr_manager_wakeup_vco_tcode_get();
        RG_SX_FCAL_CTRL1.b.RG_SX_VCOC_P = pwr_manager_wakeup_vco_pcode_get();
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, RG_SX_FCAL_CTRL1.data);

        RG_SX_CTRL2.data            = register_read((uint32_t)&RF->RG_SX_CTRL2);
        RG_SX_CTRL2.b.RG_SX_VCO_PWC = pwr_manager_wakeup_vco_aac_get();
        register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);
    } else if (freq_set_mode == FREQ_SET_MUAL_CAL) {
        RG_SX_SDM_CTRL.data              = register_read((uint32_t)&RF->RG_SX_SDM_CTRL);
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N = 0;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_SDM_CTRL.data              = register_read((uint32_t)&RF->RG_SX_SDM_CTRL);
        RG_SX_SDM_CTRL.b.RG_SX_SDM_RST_N = 1;
        register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

        RG_SX_FCAL_CTRL0.data               = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL0);
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_T = 1;
        RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_SEL_P = 1;
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

        RG_SX_FCAL_CTRL1.data           = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1);
        RG_SX_FCAL_CTRL1.b.RG_SX_VCOC_T = rf_freq_vco_param.vco_t_code[rf_freq_vco_param.freq_id];
        RG_SX_FCAL_CTRL1.b.RG_SX_VCOC_P = rf_freq_vco_param.vco_p_code[rf_freq_vco_param.freq_id];
        register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, RG_SX_FCAL_CTRL1.data);

        RG_SX_CTRL2.data            = register_read((uint32_t)&RF->RG_SX_CTRL2);
        RG_SX_CTRL2.b.RG_SX_VCO_PWC = rf_freq_vco_param.vco_aac[rf_freq_vco_param.freq_id];
        register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);
    }
}

/**
 * @brief        SDM校准，SDM -- 咨询牛进
 * @param[in]    target: 咨询牛进
 * @note         暂不使用
 */
__attribute__((unused)) static void tk2201_calib_sdm(uint32_t target)
{
    uint32_t fcal_target = 0;
    uint32_t p_code      = 0;
    uint8_t  t_code      = 0;
    uint8_t  result_acc  = 0;
    uint32_t read_data   = 0;
    uint32_t res1_temp = 0, res2_temp = 0;
    int16_t  res = 0, res1 = 0, res2 = 0, target_value = 0;
    uint8_t  bit_value = 0;
    uint8_t  gain      = 0;

    union s_RG_TOP_CTRL      RG_TOP_CTRL      = {.data = 0};
    union s_DIG_CLK_CTRL     DIG_CLK_CTRL     = {.data = 0};
    union s_RG_SX_EN_CTRL    RG_SX_EN_CTRL    = {.data = 0};
    union s_RG_SX_CTRL0      RG_SX_CTRL0      = {.data = 0};
    union s_RG_SX_CTRL1      RG_SX_CTRL1      = {.data = 0};
    union s_RG_SX_CTRL2      RG_SX_CTRL2      = {.data = 0};
    union s_RG_SX_FCAL_CTRL0 RG_SX_FCAL_CTRL0 = {.data = 0};
    union s_RG_SX_FCAL_CTRL1 RG_SX_FCAL_CTRL1 = {.data = 0};
    union s_RG_SX_FCAL_CTRL2 RG_SX_FCAL_CTRL2 = {.data = 0};
    union s_RG_SX_COUNT_CTRL RG_SX_COUNT_CTRL = {.data = 0};
    union s_RG_SX_SDM_INT    RG_SX_SDM_INT    = {.data = 0};
    union s_RG_SX_SDM_FRAC   RG_SX_SDM_FRAC   = {.data = 0};
    union s_RG_SX_FCAL_CTRL5 RG_SX_FCAL_CTRL5 = {.data = 0};
    union s_RG_SX_SDM_CTRL   RG_SX_SDM_CTRL   = {.data = 0};
    union s_RG_RF_REV        RG_RF_REV        = {.data = 0};
    union s_RG_SX_FCAL_RD1   RG_SX_FCAL_RD1   = {.data = 0};

    RG_TOP_CTRL.data = 0x603; // DA_BG_EN = 1; RG_DVDD_LDO_EN = 1;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);
    RG_TOP_CTRL.data = 0x602; // DA_RF_LDO_RST = 0;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);

    DIG_CLK_CTRL.data = 0x7; // SX REF CLK Enable
    register_write((uint32_t)&RF->DIG_CLK_CTRL, DIG_CLK_CTRL.data);
    RG_SX_EN_CTRL.data = 0x3ffe; // SX Enable
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
    RG_SX_CTRL0.data = 0x4843a4f8; // SX Enable
    register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);
    RG_SX_CTRL1.data = 0x0110884a;
    register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);

    RG_SX_CTRL2.data = 0x2cc44820;
    register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);
    RG_SX_FCAL_CTRL0.data = 0x64233204;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_FCAL_CTRL1.data = 0x4010029a;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL1, RG_SX_FCAL_CTRL1.data);
    RG_SX_FCAL_CTRL2.data = 0x20202040;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL2, RG_SX_FCAL_CTRL2.data);
    RG_SX_SDM_INT.data = 0x00801929;
    register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
    RG_SX_SDM_FRAC.data = 0x00400000;
    register_write((uint32_t)&RF->RG_SX_SDM_FRAC, RG_SX_SDM_FRAC.data);
    RG_SX_FCAL_CTRL5.data = 0x3100;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);
    RG_SX_COUNT_CTRL.data = 0x103e8;
    register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
    RG_SX_SDM_CTRL.data = 0x5c040016;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);
    RG_RF_REV.data = 0x00000001;
    register_write((uint32_t)&RF->RG_RF_REV, RG_RF_REV.data);
    delay_us(1);

    RG_SX_EN_CTRL.data = 0x7ffe;
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
    RG_SX_FCAL_CTRL0.data = 0x64233304;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_SDM_CTRL.data = 0x3c040016;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);
    RG_SX_FCAL_CTRL5.data = 0x1100;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);

    // VCO P CODE Calibration
    RG_SX_SDM_CTRL.data = 0x7c040016; // RG_SX_SDM_FRAC_EN = 1;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);
    RG_SX_FCAL_CTRL0.data = 0x64233304; // RG_SC_FCAL_EN = 0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_FCAL_CTRL0.data = 0x64233344; // RG_SC_FCAL_EN = 1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    delay_us(100);
    RG_SX_FCAL_CTRL0.data = 0x64233304; // RG_SC_FCAL_EN = 0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

    fcal_target = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL1) & 0xffff; //[15:0]
    p_code      = register_read((uint32_t)&RF->RG_SX_FCAL_RD1) & 0x7f;     //[6:0]
    tk_printf("target = %lx, pcode = %lx\n", fcal_target, p_code);
    delay_us(1);

    // AAC Calibration
    RG_SX_FCAL_CTRL5.data = 0x3100; // RG_SC_VCO_ACAL_EN = 0xb1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);
    delay_us(600);

    read_data  = register_read((uint32_t)&RF->RG_SX_FCAL_RD0) & 0xff;
    result_acc = read_data == 0xff ? 0 : read_data == 0xfe ? 1
                                     : read_data == 0xfc   ? 2
                                     : read_data == 0xf8   ? 3
                                     : read_data == 0xf0   ? 4
                                     : read_data == 0xe0   ? 5
                                     : read_data == 0xc0   ? 6
                                     : read_data == 0x80   ? 7
                                                           : 7;
    tk_printf("RG_SX_VCO_PWC = %x\n", result_acc);
    RG_SX_CTRL2.b.RG_SX_VCO_PWC = result_acc;
    register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);

    // VCO T CODE Calibration
    RG_SX_FCAL_CTRL5.data = 0x1100; // RG_SX_VCO_ACAL_EN = 0x0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);
    RG_SX_FCAL_CTRL0.data = 0x64233324; // RG_SC_FCAL_MODE_SEL = 0x1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_FCAL_CTRL0.data = 0x64233364; // RG_SX_FCAL_EN = 0x1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    delay_us(100);
    RG_SX_FCAL_RD1.data = register_read((uint32_t)&RF->RG_SX_FCAL_RD1);
    t_code              = RG_SX_FCAL_RD1.b.RO_DA_SX_VCOC_T;
    tk_printf("target = %lx, tcode = %d\n", fcal_target, t_code);

    // VCO AGC Gain Calibration
    RG_SX_FCAL_CTRL0.data = 0x64233324; // RG_SX_FCAL_EN = 0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_FCAL_CTRL0.data = 0x64233320; // RG_SX_FCFINISH = 0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
    RG_SX_SDM_CTRL.data = 0x7d040016; // RG_SX_SDM_INPUT_ZERO_EN = 1;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);
    RG_SX_CTRL0.data = 0x484204f8; // RG_SX_DAC_GAIN = 0x20;
    register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);

    // target_value = 75;
    target_value = target;
    gain         = 0x20;

    for (int bit_count = 5; bit_count >= 0; bit_count--) {
        RG_SX_SDM_INT.data = 0x00801929; // RG_SX_SDM_DATA = 0x80;
        register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
        delay_us(100);

        RG_SX_COUNT_CTRL.data = 0x003e8; // RG_COUNT_EN = 0;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        RG_SX_COUNT_CTRL.data = 0x103e8; // RG_COUNT_EN = 1;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        delay_us(1200);
        res1_temp          = register_read((uint32_t)&RF->RG_SX_COUNT_RD0);
        res1               = res1_temp;
        RG_SX_SDM_INT.data = 0x007f1929;
        register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
        delay_us(100);

        RG_SX_COUNT_CTRL.data = 0x003e8; // RG_COUNT_EN = 0;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        RG_SX_COUNT_CTRL.data = 0x103e8; // RG_COUNT_EN = 1;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        delay_us(1200);
        res2_temp = register_read((uint32_t)&RF->RG_SX_COUNT_RD0);
        res2      = res2_temp;
        res       = res1 - res2;
        tk_printf("target = %d, result = %d\n", target_value, res);
        bit_value = res < target_value ? 1 : 0;

        bit_value = ((~bit_value) ^ ((gain >> bit_count) & 0x1));
        if ((bit_value & 0x1) == 0) {
            CLEAR_BIT(gain, BIT(bit_count));
        } else {
            SET_BIT(gain, BIT(bit_count));
        }

        if (bit_count > 0) {
            SET_BIT(gain, BIT(bit_count - 1));
        }

        RG_SX_CTRL0.data             = register_read((uint32_t)&RF->RG_SX_CTRL0);
        RG_SX_CTRL0.b.RG_SX_DAC_GAIN = gain;
        register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);
    }

    tk_printf("DAC GAIN Calib = %x\n", RF->RG_SX_CTRL0.b.RG_SX_DAC_GAIN);
    delay_us(100);
    RG_SX_SDM_CTRL.data = 0x74040016; // RG_SX_SDM_INPUT_ZERO_EN = 1; RG_SX_SDM_DATA_SEL = 0;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);
    RG_SX_FCAL_CTRL0.data = 0x64233324; // RG_SX_FCFINISH = 1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);
}

CODE_BACK_SECTION int rf_calibration(void)
{
    tk2201_calib_bg();
    tk2201_calib_rxrc();

    return 0;
}

RAMCODE_SECTION uint8_t tk2201_freq_set(uint32_t freq, enum freq_type_e freq_type)
{
    uint8_t N = 0;
    freq      = (int32_t)freq + rfu_ctrl.offset_ppm * (int32_t)(freq / 1000000) / 16;

    //	vco calibration
    if (1 != pwr_manager_wakeup_rf_cal_mode_get()) {
        if (freq_type == FREQ_TX || freq_type == FREQ_RX) {
            if ((freq == rf_freq_vco_param.vco_freq[0] && freq_type == FREQ_TX) || (freq == rf_freq_vco_param.vco_freq[1] && freq_type == FREQ_RX)) {
                rf_freq_vco_param.freq_id = freq_type;
                N                         = tk2201_freq_calculate(freq, FREQ_SET_MUAL_CAL); // 141us
                tk2201_calib_vco(FREQ_SET_MUAL_CAL);                                        // 180us
            } else {
                rf_freq_vco_param.freq_id             = freq_type;
                rf_freq_vco_param.vco_freq[freq_type] = freq;

                N = tk2201_freq_calculate(freq, FREQ_SET_AUTO_CAL);
                tk2201_calib_vco(FREQ_SET_AUTO_CAL);
            }
        } else {
            rf_freq_vco_param.freq_id                 = freq_type - 2;
            rf_freq_vco_param.vco_freq[freq_type - 2] = freq;

            N = tk2201_freq_calculate(freq, FREQ_SET_AUTO_CAL);
            tk2201_calib_vco(FREQ_SET_AUTO_CAL);
        }
    } else {
        N = tk2201_freq_calculate(freq, FREQ_SET_AUTO_CAL);
        tk2201_calib_vco(FREQ_SET_WAKEUP_MUAL_CAL);
    }

    return N;
}

/**
 * @brief        AGC校准，AGC -- 咨询牛进
 * @note         暂不使用
 */
__attribute__((unused)) static void tk2201_calib_agc(void)
{
    uint32_t res1_temp    = 0;
    uint32_t res2_temp    = 0;
    int32_t  res          = 0;
    int32_t  res1         = 0;
    int32_t  res2         = 0;
    int32_t  target_value = 0;
    uint8_t  bit_value    = 0;
    uint8_t  gain         = 0;

    union s_RG_SX_CTRL0      RG_SX_CTRL0      = {.data = 0};
    union s_RG_SX_FCAL_CTRL0 RG_SX_FCAL_CTRL0 = {.data = 0};
    union s_RG_SX_SDM_INT    RG_SX_SDM_INT    = {.data = 0};
    union s_RG_SX_COUNT_CTRL RG_SX_COUNT_CTRL = {.data = 0};
    union s_RG_SX_SDM_CTRL   RG_SX_SDM_CTRL   = {.data = 0};
    // volatile union s_RG_SX_EN_CTRL RG_SX_EN_CTRL;

    tk2201_freq_set(800000000, FREQ_TX);

    // VCO AGC Gain Calibration
    RG_SX_FCAL_CTRL0.data = 0x64233324;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

    RG_SX_FCAL_CTRL0.data = 0x64233320;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

    RG_SX_SDM_CTRL.data = 0x7d040016;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

    RG_SX_CTRL0.data = 0x484204f8;
    register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);

    target_value = 75;
    gain         = 0x20;

    for (int bit_count = 5; bit_count >= 0; bit_count--) {
        RG_SX_SDM_INT.b.RG_SX_SDM_DATA = 0x80; // RG_SX_SDM_DATA = 0x80;
        register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
        delay_us(100);

        RG_SX_COUNT_CTRL.data          = register_read((uint32_t)&RF->RG_SX_COUNT_CTRL);
        RG_SX_COUNT_CTRL.b.RG_COUNT_EN = 0; // RG_COUNT_EN = 0;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);

        RG_SX_COUNT_CTRL.data          = register_read((uint32_t)&RF->RG_SX_COUNT_CTRL);
        RG_SX_COUNT_CTRL.b.RG_COUNT_EN = 1; // RG_COUNT_EN = 1;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        delay_us(1200);

        res1_temp = register_read((uint32_t)&RF->RG_SX_COUNT_RD0);
        res1      = res1_temp;

        RG_SX_SDM_INT.data             = register_read((uint32_t)&RF->RG_SX_SDM_INT);
        RG_SX_SDM_INT.b.RG_SX_SDM_DATA = 0x7f; // RG_SX_SDM_DATA = 0x7f;
        register_write((uint32_t)&RF->RG_SX_SDM_INT, RG_SX_SDM_INT.data);
        delay_us(100);

        RG_SX_COUNT_CTRL.data          = register_read((uint32_t)&RF->RG_SX_COUNT_CTRL);
        RG_SX_COUNT_CTRL.b.RG_COUNT_EN = 0; // RG_COUNT_EN = 0;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);

        RG_SX_COUNT_CTRL.data          = register_read((uint32_t)&RF->RG_SX_COUNT_CTRL);
        RG_SX_COUNT_CTRL.b.RG_COUNT_EN = 1; // RG_COUNT_EN = 1;
        register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);
        delay_us(1200);

        res2_temp = register_read((uint32_t)&RF->RG_SX_COUNT_RD0);
        res2      = res2_temp;
        res       = res1 - res2;
        bit_value = res < target_value ? 0 : 1;
        tk_printf("target = %ld, result = %ld, res1 = %ld, res2 = %ld\n", target_value, res, res1, res2);

        bit_value = ((~bit_value) ^ ((gain >> bit_count) & 0x1));
        if ((bit_value & 0x1) == 0) {
            CLEAR_BIT(gain, BIT(bit_count));
        } else {
            SET_BIT(gain, BIT(bit_count));
        }

        if (bit_count > 0) {
            SET_BIT(gain, BIT(bit_count - 1));
        }

        RG_SX_CTRL0.data             = register_read((uint32_t)&RF->RG_SX_CTRL0);
        RG_SX_CTRL0.b.RG_SX_DAC_GAIN = gain;
        register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);
    }
}

CODE_BACK_SECTION void tk2201_tx_gain_lut_get(uint16_t **tx_power_table)
{
    for (int i = 0; i < TX_GAIN_LUT_MAX; i++) {
        ((uint16_t *)tx_power_table)[i * 3]     = tx_gain_lut[i].tx_paldo_trim;
        ((uint16_t *)tx_power_table)[i * 3 + 1] = tx_gain_lut[i].tx_pa_bias;
        ((uint16_t *)tx_power_table)[i * 3 + 2] = tx_gain_lut[i].tx_pa_gain_and_sel;
    }
}

CODE_BACK_SECTION void tk2201_tx_gain_lut_set(uint16_t **tx_power_table)
{
    for (int i = 0; i < TX_GAIN_LUT_MAX; i++) {
        tx_gain_lut[i].tx_paldo_trim      = ((uint16_t *)tx_power_table)[i * 3];
        tx_gain_lut[i].tx_pa_bias         = ((uint16_t *)tx_power_table)[i * 3 + 1];
        tx_gain_lut[i].tx_pa_gain_and_sel = ((uint16_t *)tx_power_table)[i * 3 + 2];
    }
}

CODE_BACK_SECTION void tk2201_rf_switch_get(uint8_t *pin1_num, uint8_t *pin2_num, uint8_t *pin1_tx_state)
{
    *pin1_num      = rfu_ctrl.pin1_num;
    *pin2_num      = rfu_ctrl.pin2_num;
    *pin1_tx_state = rfu_ctrl.pin1_tx_state;
}

CODE_BACK_SECTION void tk2201_rf_switch_set(uint8_t pin1_num, uint8_t pin2_num, uint8_t pin1_tx_state)
{
    rfu_ctrl.pin1_num      = pin1_num;
    rfu_ctrl.pin2_num      = pin2_num;
    rfu_ctrl.pin1_tx_state = pin1_tx_state;
}
