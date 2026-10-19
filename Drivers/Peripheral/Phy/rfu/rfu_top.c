#include "rfu_top.h"
#include "rfu_trx.h"
#include "bbu_operation.h" // todo: why need? 使用到了bbu_ctrl的参数信息！rf层的补丁是否有其他的统一的修改方式？
#include "pwr_manager.h"

CODE_BACK_SECTION static void tk2201_init(void)
{
    union s_RG_RX_EN_CTRL    RG_RX_EN_CTRL    = {.data = 0};
    union s_RG_RX_ADC_CTRL   RG_RX_ADC_CTRL   = {.data = 0};
    union s_RG_OSC32M_CTRL0  RG_OSC32M_CTRL0  = {.data = 0};
    union s_RG_OSC32M_CTRL1  RG_OSC32M_CTRL1  = {.data = 0};
    union s_DIG_CLK_CTRL     DIG_CLK_CTRL     = {.data = 0};
    union s_RG_TOP_CTRL      RG_TOP_CTRL      = {.data = 0};
    union s_RG_SX_EN_CTRL    RG_SX_EN_CTRL    = {.data = 0};
    union s_RG_SX_CTRL0      RG_SX_CTRL0      = {.data = 0};
    union s_RG_SX_CTRL1      RG_SX_CTRL1      = {.data = 0};
    union s_RG_SX_CTRL2      RG_SX_CTRL2      = {.data = 0};
    union s_RG_RX_LNA_CTRL1  RG_RX_LNA_CTRL1  = {.data = 0};
    union s_RG_RX_MIXER_CTRL RG_RX_MIXER_CTRL = {.data = 0};
    union s_RG_RX_CBPF_CTRL  RG_RX_CBPF_CTRL  = {.data = 0};
    union s_RG_RX_TIA_CTRL   RG_RX_TIA_CTRL   = {.data = 0};
    union s_RG_RX_LNA_CTRL0  RG_RX_LNA_CTRL0  = {.data = 0};
    union s_RG_TX_BIAS_CTRL0 RG_TX_BIAS_CTRL0 = {.data = 0};
    union s_RG_TX_BIAS_CTRL1 RG_TX_BIAS_CTRL1 = {.data = 0};
    union s_RG_TX_PA_RAMP0   RG_TX_PA_RAMP0   = {.data = 0};
    union s_RG_SX_FCAL_CTRL0 RG_SX_FCAL_CTRL0 = {.data = 0};
    union s_RG_SX_FCAL_CTRL2 RG_SX_FCAL_CTRL2 = {.data = 0};
    union s_RG_SX_FCAL_CTRL5 RG_SX_FCAL_CTRL5 = {.data = 0};
    union s_RG_SX_COUNT_CTRL RG_SX_COUNT_CTRL = {.data = 0};
    union s_RG_SX_SDM_CTRL   RG_SX_SDM_CTRL   = {.data = 0};
    union s_RG_RF_REV        RG_RF_REV        = {.data = 0};
    union s_RG_TX_PA_RAMP1   RG_TX_PA_RAMP1   = {.data = 0};

    iomux_set(rfu_ctrl.pin1_num, IOMUX_DIG_CFG); // dig_cfg[1]
    iomux_set(rfu_ctrl.pin2_num, IOMUX_DIG_CFG); // dig_cfg[2]

    if (1 != pwr_manager_wakeup_rf_cal_mode_get()) {
        rf_calibration();
    }

    // top enable set
    RG_TOP_CTRL.data                     = register_read((uint32_t)&RF->RG_TOP_CTRL);
    RG_TOP_CTRL.b.RG_DVDD_LDO_EN         = 1;
    RG_TOP_CTRL.b.RG_RF_RXIF_LDO_EN      = 1;
    RG_TOP_CTRL.b.RG_RF_RXRF_LDO_EN      = 1;
    RG_TOP_CTRL.b.RG_TOP_DC_TEST         = 0; // enable while for test
    RG_TOP_CTRL.b.RG_TOP_RX_AC_TEST_I_EN = 0; // enable while for test
    RG_TOP_CTRL.b.RG_TOP_RX_AC_TEST_Q_EN = 0; // enable while for test
    RG_TOP_CTRL.b.DA_BG_EN               = 1;
    RG_TOP_CTRL.b.DA_RF_LDO_RST          = 0;
    register_write((uint32_t)&RF->RG_TOP_CTRL, RG_TOP_CTRL.data);

    // clk enable set
    RG_OSC32M_CTRL0.data                    = register_read((uint32_t)&RF->RG_OSC32M_CTRL0);
    RG_OSC32M_CTRL0.b.RG_32MCLK_TREE_LDO_EN = 1;
    register_write((uint32_t)&RF->RG_OSC32M_CTRL0, RG_OSC32M_CTRL0.data);

    // from qiaoming
    RG_OSC32M_CTRL1.data                = register_read((uint32_t)&RF->RG_OSC32M_CTRL1);
    RG_OSC32M_CTRL1.b.RG_OSC32M_CAPTRIM = 0x80;
    register_write((uint32_t)&RF->RG_OSC32M_CTRL1, RG_OSC32M_CTRL1.data);

    DIG_CLK_CTRL.data                 = register_read((uint32_t)&RF->DIG_CLK_CTRL);
    DIG_CLK_CTRL.b.DA_CLK_TREE_ADC_EN = 1;
    DIG_CLK_CTRL.b.DA_CLK_TREE_SX_EN  = 1;
    DIG_CLK_CTRL.b.DA_CLK_TREE_DIG_EN = 1;
    register_write((uint32_t)&RF->DIG_CLK_CTRL, DIG_CLK_CTRL.data);

    // sx enable set
    RG_SX_EN_CTRL.data                     = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
    RG_SX_EN_CTRL.b.DA_SX_RST_N            = 1;
    RG_SX_EN_CTRL.b.RG_SX_DAC_EN           = 0;
    RG_SX_EN_CTRL.b.RG_SX_IBIAS_EN         = 1;
    RG_SX_EN_CTRL.b.RG_SDM_EN              = 1;
    RG_SX_EN_CTRL.b.RG_SX_LPF_COMP_EN      = 1;
    RG_SX_EN_CTRL.b.RG_SX_VAR_EN           = 1;
    RG_SX_EN_CTRL.b.RG_SX_VCO_HF_BUFFER_EN = 0;
    RG_SX_EN_CTRL.b.RG_SX_VCO_HF_EN        = 0;
    RG_SX_EN_CTRL.b.RG_SX_VCO_LF_BUFFER_EN = 0;
    RG_SX_EN_CTRL.b.RG_SX_VCO_LF_EN        = 0;
    RG_SX_EN_CTRL.b.RG_SX_VCO_PD_EN        = 1;
    RG_SX_EN_CTRL.b.DA_SX_CP_EN            = 1;
    RG_SX_EN_CTRL.b.DA_SX_HF_LDO_EN        = 1;
    RG_SX_EN_CTRL.b.DA_SX_LF_LDO_EN        = 1;
    RG_SX_EN_CTRL.b.DA_PD_MMD              = 0;
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);

    RG_SX_CTRL0.data               = register_read((uint32_t)&RF->RG_SX_CTRL0);
    RG_SX_CTRL0.b.RG_SX_LOG_DIV_EN = 0x3;
    register_write((uint32_t)&RF->RG_SX_CTRL0, RG_SX_CTRL0.data);

    RG_SX_CTRL1.data            = register_read((uint32_t)&RF->RG_SX_CTRL1);
    RG_SX_CTRL1.b.RG_SX_LDO_VDD = 0x2;
    register_write((uint32_t)&RF->RG_SX_CTRL1, RG_SX_CTRL1.data);

    RG_SX_CTRL2.data                   = register_read((uint32_t)&RF->RG_SX_CTRL2);
    RG_SX_CTRL2.b.RG_SX_VAR_DC         = 0x2;
    RG_SX_CTRL2.b.RG_SX_VCO_BUFFER_PWC = 0xc;
    RG_SX_CTRL2.b.RG_SX_VCO_PWC        = 0x7;
    RG_SX_CTRL2.b.RG_SX_VCO_KVCO_LF    = 0x7;
    RG_SX_CTRL2.b.RG_SX_VCO_KVCO       = 0x7;
    register_write((uint32_t)&RF->RG_SX_CTRL2, RG_SX_CTRL2.data);

    RG_SX_COUNT_CTRL.data                  = register_read((uint32_t)&RF->RG_SX_COUNT_CTRL);
    RG_SX_COUNT_CTRL.b.RG_COUNT_WINDOWTIME = 0x3e8;
    RG_SX_COUNT_CTRL.b.RG_COUNT_EN         = 1;
    register_write((uint32_t)&RF->RG_SX_COUNT_CTRL, RG_SX_COUNT_CTRL.data);

    // set to 1 means divide by 2
    RG_SX_FCAL_CTRL0.data             = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL0);
    RG_SX_FCAL_CTRL0.b.RG_SX_FCAL_DIV = 0x0;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL0, RG_SX_FCAL_CTRL0.data);

    // read for RG_SX_FCAL_WINDOWTIME
    RG_SX_FCAL_CTRL2.data                    = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL2);
    RG_SX_FCAL_CTRL2.b.RG_SX_FCAL_WINDOWTIME = 0x80;
    RG_SX_FCAL_CTRL2.b.RG_SX_FCAL_WAITTIME   = 0x20;
    RG_SX_FCAL_CTRL2.b.RG_SX_FCAL_WAI4US     = 0x20;
    RG_SX_FCAL_CTRL2.b.RG_SX_FCAL_WAI1US     = 0x20;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL2, RG_SX_FCAL_CTRL2.data);

    RG_SX_FCAL_CTRL5.data                  = register_read((uint32_t)&RF->RG_SX_FCAL_CTRL5);
    RG_SX_FCAL_CTRL5.b.RG_SX_ACAL_WAITTIME = 0x10;
    RG_SX_FCAL_CTRL5.b.RG_SX_VCO_ACAL_EN   = 1;
    register_write((uint32_t)&RF->RG_SX_FCAL_CTRL5, RG_SX_FCAL_CTRL5.data);

    RG_SX_SDM_CTRL.data                      = register_read((uint32_t)&RF->RG_SX_SDM_CTRL); // 0x5c040016;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_DELAY         = 0x16;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_DITHER_SHIFT  = 0x4;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_DATA_SEL      = 0;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_DATA_TC       = 0;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_DITHER_EN     = 1;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_INPUT_ZERO_EN = 1;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_CLK_SEL       = 1;
    RG_SX_SDM_CTRL.b.RG_SX_SDM_FRAC_EN       = 1;
    register_write((uint32_t)&RF->RG_SX_SDM_CTRL, RG_SX_SDM_CTRL.data);

    RG_RX_EN_CTRL.data           = register_read((uint32_t)&RF->RG_RX_EN_CTRL);
    RG_RX_EN_CTRL.b.DA_RX_MIX_EN = 0;
    RG_RX_EN_CTRL.b.DA_RX_TIA_EN = 0;
    RG_RX_EN_CTRL.b.DA_CBPF_EN   = 0;
    register_write((uint32_t)&RF->RG_RX_EN_CTRL, RG_RX_EN_CTRL.data);

    RG_RX_ADC_CTRL.data               = register_read((uint32_t)&RF->RG_RX_ADC_CTRL);
    RG_RX_ADC_CTRL.b.RG_RX_ADC_LDO_EN = 0;
    register_write((uint32_t)&RF->RG_RX_ADC_CTRL, RG_RX_ADC_CTRL.data);

    // RX pre set
    RG_RX_LNA_CTRL1.data                  = register_read((uint32_t)&RF->RG_RX_LNA_CTRL1);
    RG_RX_LNA_CTRL1.b.DA_RX_LNA_GAIN      = 0xf;
    RG_RX_LNA_CTRL1.b.RG_LNA_PD_VCTRL     = 0x3f;
    RG_RX_LNA_CTRL1.b.RG_LNA_PD_OUT_EN    = 0x1;
    RG_RX_LNA_CTRL1.b.RG_LNA_PD_VCM_EN    = 0x1;
    RG_RX_LNA_CTRL1.b.DA_RX_LNA_HG_LG_SEL = 0x1;
    register_write((uint32_t)&RF->RG_RX_LNA_CTRL1, RG_RX_LNA_CTRL1.data);

    RG_RX_MIXER_CTRL.data                    = register_read((uint32_t)&RF->RG_RX_MIXER_CTRL);
    RG_RX_MIXER_CTRL.b.DA_MIXER_GAIN         = 0xf;
    RG_RX_MIXER_CTRL.b.RG_MIXER_OPDGAIN      = 0x6;
    RG_RX_MIXER_CTRL.b.RG_MIXER_TIA_C        = 0x4;
    RG_RX_MIXER_CTRL.b.RG_RX_MIX_LOBIAS_TRIM = 0x8;
    register_write((uint32_t)&RF->RG_RX_MIXER_CTRL, RG_RX_MIXER_CTRL.data);

    RG_RX_CBPF_CTRL.data = register_read((uint32_t)&RF->RG_RX_CBPF_CTRL);
    if (1 == pwr_manager_wakeup_rf_cal_mode_get()) {
        RG_RX_CBPF_CTRL.b.RG_RX_CBPF_C_MANUAL = 0x1;
        RG_RX_CBPF_CTRL.b.RG_CBPF_BIQUAD_C1   = 0x80;
    }
    RG_RX_CBPF_CTRL.b.RG_CBPF_BW       = (24 == bbu_ctrl.slot_ctx[0].rate_mode ? 0x1 : 0x4);
    RG_RX_CBPF_CTRL.b.RG_CBPF_DRIVER   = 0xf;
    RG_RX_CBPF_CTRL.b.RG_CBPF_ZIF_LIF  = 0x3;
    RG_RX_CBPF_CTRL.b.DA_CBPF_GAIN_SEL = 0x0;
    register_write((uint32_t)&RF->RG_RX_CBPF_CTRL, RG_RX_CBPF_CTRL.data);

    RG_RX_TIA_CTRL.data                 = register_read((uint32_t)&RF->RG_RX_TIA_CTRL);
    RG_RX_TIA_CTRL.b.RG_RX_TIA_VCM_TRIM = 0x3;
    register_write((uint32_t)&RF->RG_RX_TIA_CTRL, RG_RX_TIA_CTRL.data);

    RG_RX_LNA_CTRL0.data                     = register_read((uint32_t)&RF->RG_RX_LNA_CTRL0);
    RG_RX_LNA_CTRL0.b.RG_RX_LNA_CGS_CTRL     = 0x2;
    RG_RX_LNA_CTRL0.b.RG_RX_LNA_PNMOS_CTRL   = 0xc;
    RG_RX_LNA_CTRL0.b.RG_RX_LNA_LDO_MODE_SEL = 0x0;
    RG_RX_LNA_CTRL0.b.RG_RX_LNA_LDO_NDAC     = 0xf;
    RG_RX_LNA_CTRL0.b.RG_RX_LNA_RFB_CTRL     = 0x4;
    RG_RX_LNA_CTRL0.b.RG_LNA_PD_EN           = 0x0;
    RG_RX_LNA_CTRL0.b.RG_LNA_PD_GAIN         = 0x3;
    RG_RX_LNA_CTRL0.b.RG_LNA_PD_ICTRL        = 0x1;
    register_write((uint32_t)&RF->RG_RX_LNA_CTRL0, RG_RX_LNA_CTRL0.data);

    RG_TX_BIAS_CTRL0.data                    = register_read((uint32_t)&RF->RG_TX_BIAS_CTRL0);
    RG_TX_BIAS_CTRL0.b.RG_TX_DCA_IBIAS_ADJ_P = 0x0a;
    RG_TX_BIAS_CTRL0.b.RG_TX_DCA_IBIAS_ADJ_N = 0x0a;
    RG_TX_BIAS_CTRL0.b.RG_TX_TOP_IBIAS       = 0x08;
    register_write((uint32_t)&RF->RG_TX_BIAS_CTRL0, RG_TX_BIAS_CTRL0.data);

    RG_TX_BIAS_CTRL1.data                      = register_read((uint32_t)&RF->RG_TX_BIAS_CTRL1);
    RG_TX_BIAS_CTRL1.b.RG_TX_PA_BIAS_PTAT_TUNE = 8;
    RG_TX_BIAS_CTRL1.b.RG_TX_DC_TEST           = 0;
    RG_TX_BIAS_CTRL1.b.RG_TX_DRV_LDO_TRIM      = 0;
    RG_TX_BIAS_CTRL1.b.RG_TX_PA_VBCAS_DELAY    = 0x1;
    register_write((uint32_t)&RF->RG_TX_BIAS_CTRL1, RG_TX_BIAS_CTRL1.data);

    RG_TX_PA_RAMP0.data = 0xf004f004;
    register_write((uint32_t)&RF->RG_TX_PA_RAMP0, RG_TX_PA_RAMP0.data);

    RG_RF_REV.data = 0x0; // if tx offset to -500K, need set this to 0x1
    register_write((uint32_t)&RF->RG_RF_REV, RG_RF_REV.data);

    RG_TX_PA_RAMP1.data             = register_read((uint32_t)&RF->RG_TX_PA_RAMP1);
    RG_TX_PA_RAMP1.b.RG_PA_BIAS_SEL = 1; // fw control
    RG_TX_PA_RAMP1.b.RG_PA_GAIN_SEL = 1;
    register_write((uint32_t)&RF->RG_TX_PA_RAMP1, RG_TX_PA_RAMP1.data);

    rf_tx_gain(rfu_ctrl.rf_pwr);
}

CODE_BACK_SECTION int rf_init(void)
{
    tk2201_init();

	bbu_rf_init_mark |= (1 << 1); // Set bit1 mark rf init

    return 0;
}
