#ifndef __REG_RF__
#define __REG_RF__

typedef union s_RG_TOP_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_RF_LDO_RST          : 1;
        uint32_t DA_BG_EN               : 1;
        uint32_t RG_TOP_RX_AC_TEST_Q_EN : 1;
        uint32_t RG_TOP_RX_AC_TEST_I_EN : 1;
        uint32_t RG_TOP_DC_TEST         : 3;
        uint32_t RESERVED_0             : 1;
        uint32_t RG_RF_RXRF_LDO_EN      : 1;
        uint32_t RG_RF_RXIF_LDO_EN      : 1;
        uint32_t RG_DVDD_LDO_EN         : 1;
        uint32_t RESERVED_1             : 21;
    } b;
} s_RG_TOP_CTRL;

typedef union s_RG_BG_RCAL_MAN {
    uint32_t data;
    struct
    {
        uint32_t RG_BG_RCAL_PTAT_MAN_VAL : 7;
        uint32_t RESERVED_0              : 1;
        uint32_t RG_BG_RCAL_PTAT_MAN_SEL : 1;
        uint32_t RESERVED_1              : 7;
        uint32_t RG_BG_RCAL_ZT_MAN_VAL   : 7;
        uint32_t RESERVED_2              : 1;
        uint32_t RG_BG_RCAL_ZT_MAN_SEL   : 1;
        uint32_t RESERVED_3              : 7;
    } b;
} s_RG_BG_RCAL_MAN;

typedef union s_RG_BG_RCAL_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_BG_TR            : 4;
        uint32_t RG_BG_BIT           : 3;
        uint32_t RESERVED_0          : 1;
        uint32_t RG_BG_BIT_SET       : 1;
        uint32_t RG_BG_CMP_ENG       : 1;
        uint32_t RESERVED_1          : 2;
        uint32_t RG_BG_RCAL_WAITTIME : 8;
        uint32_t RG_BG_RCAL_EN       : 1;
        uint32_t RG_BG_IOUT_SEL      : 1;
        uint32_t RESERVED_2          : 10;
    } b;
} s_RG_BG_RCAL_CTRL;

typedef union s_RG_BG_RCAL_RD {
    uint32_t data;
    struct
    {
        uint32_t RO_BG_PTAT_CAL_I   : 7;
        uint32_t RO_BIT_CMP_DONE    : 1;
        uint32_t RO_BG_ZT_CAL_I     : 7;
        uint32_t AD_BG_RCAL_CMP_OUT : 1;
        uint32_t RESERVED_0         : 16;
    } b;
} s_RG_BG_RCAL_RD;

typedef union s_RG_TS_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_TS_TEST_EN      : 1;
        uint32_t RG_TS_CAL_EN       : 1;
        uint32_t RG_TS_AFE_EN       : 1;
        uint32_t RG_TS_AFE_DEM      : 1;
        uint32_t RG_TS_AFE_CHOP     : 1;
        uint32_t RG_TS_ADC_EN       : 1;
        uint32_t RG_TS_ADC_DEM      : 1;
        uint32_t DA_TS_SOC          : 1;
        uint32_t RG_TS_CLK_DIV      : 2;
        uint32_t RESERVED_0         : 2;
        uint32_t RG_TS_CLK_180      : 1;
        uint32_t RESERVED_1         : 3;
        uint32_t RG_TS_FILTER_ALPHA : 4;
        uint32_t RESERVED_2         : 12;
    } b;
} s_RG_TS_CTRL;

typedef union s_RG_TS_RD0 {
    uint32_t data;
    struct
    {
        uint32_t AD_TS_LSB    : 8;
        uint32_t AD_TS_MSB    : 5;
        uint32_t RESERVED_0   : 3;
        uint32_t AD_TS_CLKOUT : 1;
        uint32_t AD_TS_SWAP   : 1;
        uint32_t AD_TS_STG2   : 1;
        uint32_t AD_TS_EOC    : 1;
        uint32_t AD_TS_COMPO  : 1;
        uint32_t RESERVED_1   : 11;
    } b;
} s_RG_TS_RD0;

typedef union s_RG_TS_RD1 {
    uint32_t data;
    struct
    {
        uint32_t RO_TS_RES  : 16;
        uint32_t RESERVED_0 : 16;
    } b;
} s_RG_TS_RD1;

typedef union s_RG_OSC32M_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_32MCLK_TREE_LDO_VDD      : 4;
        uint32_t RG_32MCLK_TREE_LDO_EN       : 1;
        uint32_t DA_32MCLK_TREE_LDO_HF_FC_EN : 1;
        uint32_t RG_OSC32M_FASTSTART_EN      : 1;
        uint32_t RG_OSC32M_RDYSEL            : 1;
        uint32_t RG_OSC32M_BIASTRIM          : 4;
        uint32_t RG_OSC32M_ALC_EN            : 1;
        uint32_t RESERVED_0                  : 3;
        uint32_t RG_OSC32M_ALC_SEL           : 3;
        uint32_t RESERVED_1                  : 13;
    } b;
} s_RG_OSC32M_CTRL0;

typedef union s_RG_OSC32M_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t RG_OSC32M_RESERVED : 16;
        uint32_t RG_OSC32M_CAPTRIM  : 8;
        uint32_t RG_OSC32M_DRIVE    : 8;
    } b;
} s_RG_OSC32M_CTRL1;

typedef union s_DIG_CLK_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_CLK_TREE_ADC_EN : 1;
        uint32_t DA_CLK_TREE_SX_EN  : 1;
        uint32_t DA_CLK_TREE_DIG_EN : 1;
        uint32_t RESERVED_0         : 29;
    } b;
} s_DIG_CLK_CTRL;

typedef union s_RG_OSC32M_RD {
    uint32_t data;
    struct
    {
        uint32_t RESERVED_0               : 6;
        uint32_t AD_OSC32M_FASTSTART_FLAG : 1;
        uint32_t AD_OSC32M_COUNT_DONE     : 1;
        uint32_t AD_OSC32M_COMP_OUT       : 1;
        uint32_t RESERVED_1               : 23;
    } b;
} s_RG_OSC32M_RD;

typedef union s_RG_OSC32K_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_OSC32K_CURRENT_CTRL : 8;
        uint32_t RG_OSC32K_BIAS_TRIM    : 4;
        uint32_t RG_OSC32K_ALC_EN       : 1;
        uint32_t RG_OSC32K_EN           : 1;
        uint32_t RESERVED_0             : 18;
    } b;
} s_RG_OSC32K_CTRL;

typedef union s_RG_RCO32K_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_RCO32K_FINE_TRIM   : 8;
        uint32_t DA_RCO32K_COARSE_TRIM : 4;
        uint32_t RESERVED_0            : 20;
    } b;
} s_RG_RCO32K_CTRL;

typedef union s_RG_OSC32K_RD {
    uint32_t data;
    struct
    {
        uint32_t AD_OSC32K_RDY : 1;
        uint32_t RESERVED_0    : 31;
    } b;
} s_RG_OSC32K_RD;

typedef union s_RG_RX_EN_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_CBPF_EN    : 1;
        uint32_t DA_RX_TIA_EN  : 1;
        uint32_t DA_RX_MIX_EN  : 1;
        uint32_t DA_RX_LNA_EN  : 1;
        uint32_t RG_RX_DIV2_EN : 1;
        uint32_t RESERVED_0    : 27;
    } b;
} s_RG_RX_EN_CTRL;

typedef union s_RG_RX_LDO_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_RX_BBLDO_TRIM : 4;
        uint32_t RESERVED_0       : 28;
    } b;
} s_RG_RX_LDO_CTRL;

typedef union s_RG_RX_DIV_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_RX_DIV2_CT : 4;
        uint32_t RESERVED_0    : 28;
    } b;
} s_RG_RX_DIV_CTRL;

typedef union s_RG_RX_LNA_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_LNA_PD_ICTRL        : 1;
        uint32_t RG_LNA_PD_GAIN         : 2;
        uint32_t RG_LNA_PD_EN           : 1;
        uint32_t RG_RX_LNA_RFB_CTRL     : 5;
        uint32_t RESERVED_0             : 3;
        uint32_t RG_RX_LNA_LDO_NDAC     : 4;
        uint32_t RG_RX_LNA_LDO_MODE_SEL : 1;
        uint32_t RESERVED_1             : 3;
        uint32_t RG_RX_LNA_PNMOS_CTRL   : 4;
        uint32_t RG_RX_LNA_CGS_CTRL     : 5;
        uint32_t RESERVED_2             : 3;
    } b;
} s_RG_RX_LNA_CTRL0;

typedef union s_RG_RX_LNA_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t DA_RX_LNA_GAIN      : 4;
        uint32_t RG_LNA_PD_VCTRL     : 6;
        uint32_t RESERVED_0          : 2;
        uint32_t DA_RX_LNA_HG_LG_SEL : 1;
        uint32_t RG_LNA_PD_VCM_EN    : 1;
        uint32_t RG_LNA_PD_OUT_EN    : 1;
        uint32_t RESERVED_1          : 17;
    } b;
} s_RG_RX_LNA_CTRL1;

typedef union s_RG_RX_MIXER_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_RX_MIX_LOBIAS_TRIM : 4;
        uint32_t RG_MIXER_TIA_C        : 4;
        uint32_t RG_MIXER_OPDGAIN      : 4;
        uint32_t DA_MIXER_GAIN         : 4;
        uint32_t RESERVED_0            : 16;
    } b;
} s_RG_RX_MIXER_CTRL;

typedef union s_RG_RX_TIA_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_RX_TIA_VCM_TRIM : 4;
        uint32_t RESERVED_0         : 28;
    } b;
} s_RG_RX_TIA_CTRL;

typedef union s_RG_RX_CBPF_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_CBPF_GAIN_SEL    : 3;
        uint32_t RESERVED_0          : 1;
        uint32_t RG_CBPF_ZIF_LIF     : 2;
        uint32_t RESERVED_1          : 2;
        uint32_t RG_CBPF_DRIVER      : 4;
        uint32_t RG_CBPF_BW          : 3;
        uint32_t RESERVED_2          : 5;
        uint32_t RG_CBPF_BIQUAD_C1   : 8;
        uint32_t RG_RX_CBPF_C_MANUAL : 1;
        uint32_t RESERVED_3          : 3;
    } b;
} s_RG_RX_CBPF_CTRL;

typedef union s_RG_RX_CBPF_RD {
    uint32_t data;
    struct
    {
        uint32_t AD_LNA_PD_OUT : 1;
        uint32_t RESERVED_0    : 31;
    } b;
} s_RG_RX_CBPF_RD;

typedef union s_RG_RXRC_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_RXRC_T0   : 14;
        uint32_t RESERVED_0   : 2;
        uint32_t RG_RX_RCK_EN : 1;
        uint32_t RESERVED_1   : 15;
    } b;
} s_RG_RXRC_CTRL0;

typedef union s_RG_RXRC_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t RG_RXRC_T2 : 12;
        uint32_t RESERVED_0 : 4;
        uint32_t RG_RXRC_T1 : 12;
        uint32_t RESERVED_1 : 4;
    } b;
} s_RG_RXRC_CTRL1;

typedef union s_RG_RXRC_CTRL2 {
    uint32_t data;
    struct
    {
        uint32_t RG_RXRC_T4 : 12;
        uint32_t RESERVED_0 : 4;
        uint32_t RG_RXRC_T3 : 12;
        uint32_t RESERVED_1 : 4;
    } b;
} s_RG_RXRC_CTRL2;

typedef union s_RG_RXRC_CTRL3 {
    uint32_t data;
    struct
    {
        uint32_t RG_RXRC_T6 : 12;
        uint32_t RESERVED_0 : 4;
        uint32_t RG_RXRC_T5 : 12;
        uint32_t RESERVED_1 : 4;
    } b;
} s_RG_RXRC_CTRL3;

typedef union s_RG_RXRC_RD {
    uint32_t data;
    struct
    {
        uint32_t RO_RX_RCK_OUT  : 8;
        uint32_t RO_RX_RCK_DONE : 1;
        uint32_t RESERVED_0     : 23;
    } b;
} s_RG_RXRC_RD;

typedef union s_RG_RX_ADC_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_RX_ADC_CLK_PHASE_SEL : 1;
        uint32_t RG_RX_ADC_SKIP_SEL      : 1;
        uint32_t RG_RX_ADC_NS_SHORT      : 1;
        uint32_t RG_RX_ADC_NS_EN         : 1;
        uint32_t RG_RX_ADC_MD_EN         : 1;
        uint32_t RG_RX_ADC_LDO_FILTER_EN : 1;
        uint32_t RG_RX_ADC_LDO_FC        : 1;
        uint32_t RG_RX_ADC_LDO_EN        : 1;
        uint32_t RG_RX_ADC_LDO_ADJ       : 5;
        uint32_t RESERVED_0              : 3;
        uint32_t RG_RX_ADC_EN            : 1;
        uint32_t RESERVED_1              : 15;
    } b;
} s_RG_RX_ADC_CTRL;

typedef union s_RG_TX_EN_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_TX_DCA_P_EN     : 1;
        uint32_t RG_TX_DCA_N_EN     : 1;
        uint32_t DA_TX_TOP_IBIAS_EN : 1;
        uint32_t DA_TX_TOP_EN       : 1;
        uint32_t DA_TX_PA_VBCAS_EN  : 1;
        uint32_t DA_TX_PA_EN        : 1;
        uint32_t DA_TX_PA_DRV_EN    : 1;
        uint32_t DA_TX_PA_BIAS_EN   : 1;
        uint32_t DA_TX_PALDO_EN     : 1;
        uint32_t DA_TX_LDO_EN       : 1;
        uint32_t DA_TX_DCA_IBIAS_EN : 1;
        uint32_t DA_TX_DCA_EN       : 1;
        uint32_t RESERVED_0         : 20;
    } b;
} s_RG_TX_EN_CTRL;

typedef union s_RG_TX_BIAS_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_TX_DCA_IBIAS_ADJ_P : 5;
        uint32_t RESERVED_0            : 3;
        uint32_t RG_TX_DCA_IBIAS_ADJ_N : 5;
        uint32_t RESERVED_1            : 3;
        uint32_t DA_TX_PALDO_TRIM      : 5;
        uint32_t RESERVED_2            : 3;
        uint32_t RG_TX_TOP_IBIAS       : 6;
        uint32_t RESERVED_3            : 2;
    } b;
} s_RG_TX_BIAS_CTRL0;

typedef union s_RG_TX_BIAS_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t RG_PA_BIAS              : 16;
        uint32_t RG_TX_PA_BIAS_PTAT_TUNE : 4;
        uint32_t RG_TX_DC_TEST           : 3;
        uint32_t RESERVED_0              : 1;
        uint32_t RG_TX_DRV_LDO_TRIM      : 2;
        uint32_t RESERVED_1              : 2;
        uint32_t RG_TX_PA_VBCAS_DELAY    : 3;
        uint32_t RESERVED_2              : 1;
    } b;
} s_RG_TX_BIAS_CTRL1;

typedef union s_RG_TX_PA_RAMP0 {
    uint32_t data;
    struct
    {
        uint32_t RG_PA_BIAS_STEP   : 8;
        uint32_t RG_PA_BIAS_OFFSET : 8;
        uint32_t RG_PA_GAIN_STEP   : 8;
        uint32_t RG_PA_GAIN_OFFSET : 8;
    } b;
} s_RG_TX_PA_RAMP0;

typedef union s_RG_TX_PA_RAMP1 {
    uint32_t data;
    struct
    {
        uint32_t RG_PA_GAIN     : 10;
        uint32_t RG_PA_BIAS_SEL : 1;
        uint32_t RG_PA_GAIN_SEL : 1;
        uint32_t RESERVED_0     : 20;
    } b;
} s_RG_TX_PA_RAMP1;

typedef union s_RG_TX_AUTO_DONE {
    uint32_t data;
    struct
    {
        uint32_t RO_PA_GAIN_AUTO_DONE : 1;
        uint32_t RO_PA_BIAS_AUTO_DONE : 1;
        uint32_t RESERVED_0           : 30;
    } b;
} s_RG_TX_AUTO_DONE;

typedef union s_RG_DCDC_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_LPLDOSEL       : 2;
        uint32_t RG_DCDC_OSC       : 1;
        uint32_t RG_VDET_EN        : 1;
        uint32_t RG_VDD12SEL       : 2;
        uint32_t RG_RF1V8_TR       : 2;
        uint32_t RG_DCDC_ZCD_TR    : 2;
        uint32_t RG_DCDC_VOUT_TR   : 2;
        uint32_t RG_DCDC_MFGAIN_TR : 2;
        uint32_t RG_DCDC_GCS_TR    : 2;
        uint32_t RG_DCDC_DCM       : 1;
        uint32_t RG_DCDC_CCM       : 1;
        uint32_t RESERVED_0        : 2;
        uint32_t RG_DCDC_BG_TR     : 4;
        uint32_t RG_BOR_EN         : 1;
        uint32_t RESERVED_1        : 7;
    } b;
} s_RG_DCDC_CTRL;

typedef union s_RG_PMU_RD {
    uint32_t data;
    struct
    {
        uint32_t AD_VDET_DOUT  : 20;
        uint32_t AD_VBATPOR1V2 : 1;
        uint32_t RESERVED_0    : 11;
    } b;
} s_RG_PMU_RD;

typedef union s_RG_SX_EN_CTRL {
    uint32_t data;
    struct
    {
        uint32_t DA_PD_MMD              : 1;
        uint32_t DA_SX_LF_LDO_EN        : 1;
        uint32_t DA_SX_HF_LDO_EN        : 1;
        uint32_t DA_SX_CP_EN            : 1;
        uint32_t RG_SX_VCO_PD_EN        : 1;
        uint32_t RG_SX_VCO_LF_EN        : 1;
        uint32_t RG_SX_VCO_LF_BUFFER_EN : 1;
        uint32_t RG_SX_VCO_HF_EN        : 1;
        uint32_t RG_SX_VCO_HF_BUFFER_EN : 1;
        uint32_t RG_SX_VAR_EN           : 1;
        uint32_t RG_SX_LPF_COMP_EN      : 1;
        uint32_t RG_SDM_EN              : 1;
        uint32_t RG_SX_IBIAS_EN         : 1;
        uint32_t RG_SX_DAC_EN           : 1;
        uint32_t DA_SX_RST_N            : 1;
        uint32_t RESERVED_0             : 17;
    } b;
} s_RG_SX_EN_CTRL;

typedef union s_RG_SX_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_LOG_MUX_PWC : 4;
        uint32_t RG_SX_LOG_DIV_EN  : 4;
        uint32_t RG_SX_DAC_FC_TRIM : 3;
        uint32_t RESERVED_0        : 1;
        uint32_t RG_SX_DAC_GAIN    : 6;
        uint32_t RESERVED_1        : 2;
        uint32_t RG_SX_CP_UP       : 4;
        uint32_t RG_SX_CP_OFFSET   : 4;
        uint32_t RG_SX_CP_DOWN     : 4;
    } b;
} s_RG_SX_CTRL0;

typedef union s_RG_SX_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_PFD_UP_SEL        : 1;
        uint32_t RG_SX_PFD_PD_FLAG_SWAP  : 1;
        uint32_t RG_SX_PFD_DLY_CTRL      : 2;
        uint32_t RG_SX_LPF_RANGE_CTRL    : 3;
        uint32_t RG_SX_LPF_RESAMPLE_MODE : 1;
        uint32_t RG_SX_LDO_VDD           : 4;
        uint32_t RG_SX_LOG_BUFFER_PWC    : 4;
        uint32_t RG_SX_LOG_BAND          : 5;
        uint32_t RESERVED_0              : 3;
        uint32_t RG_SX_FREQ_BAND_SEL     : 1;
        uint32_t RESERVED_1              : 7;
    } b;
} s_RG_SX_CTRL1;

typedef union s_RG_SX_CTRL2 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_VCO_PD_REF_SEL : 6;
        uint32_t RESERVED_0           : 2;
        uint32_t RG_SX_VCO_MUX_PWC    : 4;
        uint32_t RG_SX_VCO_PWC        : 4;
        uint32_t RG_SX_VCO_KVCO       : 3;
        uint32_t RESERVED_1           : 1;
        uint32_t RG_SX_VCO_KVCO_LF    : 3;
        uint32_t RESERVED_2           : 1;
        uint32_t RG_SX_VCO_BUFFER_PWC : 4;
        uint32_t RG_SX_VAR_DC         : 2;
        uint32_t RG_SX_PREDIV_SEL     : 1;
        uint32_t RESERVED_3           : 1;
    } b;
} s_RG_SX_CTRL2;

typedef union s_RG_SX_RD {
    uint32_t data;
    struct
    {
        uint32_t RESERVED_0            : 20;
        uint32_t RO_SX_LPF_RANGE_STATE : 1;
        uint32_t RO_SX_LPF_RANGE_L     : 1;
        uint32_t RO_SX_LPF_RANGE_H     : 1;
        uint32_t RESERVED_1            : 9;
    } b;
} s_RG_SX_RD;

typedef union s_RG_SX_FCAL_CTRL0 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_LDO_FC_MAN       : 1;
        uint32_t RG_SX_LDO_FC           : 1;
        uint32_t RG_SX_FCFINISH         : 1;
        uint32_t RG_SX_FCAL_SEL_T       : 1;
        uint32_t RG_SX_FCAL_SEL_P       : 1;
        uint32_t RG_SX_FCAL_MODE_SEL    : 1;
        uint32_t RG_SX_FCAL_EN          : 1;
        uint32_t RG_SX_VCO_CAL_SCANMODE : 1;
        uint32_t DA_SX_VCO_CAL_RST_N    : 1;
        uint32_t RG_SX_FCAL_DIV         : 1;
        uint32_t RESERVED_0             : 2;
        uint32_t RG_SX_R3_CTRL          : 4;
        uint32_t RG_SX_R1_CTRL          : 4;
        uint32_t RG_SX_C3_CTRL          : 3;
        uint32_t RESERVED_1             : 1;
        uint32_t RG_SX_C2_CTRL          : 3;
        uint32_t RESERVED_2             : 1;
        uint32_t RG_SX_C1_CTRL          : 4;
    } b;
} s_RG_SX_FCAL_CTRL0;

typedef union s_RG_SX_FCAL_CTRL1 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_FCAL_TARGET : 16;
        uint32_t RG_SX_VCOC_T      : 5;
        uint32_t RESERVED_0        : 3;
        uint32_t RG_SX_VCOC_P      : 7;
        uint32_t RESERVED_1        : 1;
    } b;
} s_RG_SX_FCAL_CTRL1;

typedef union s_RG_SX_FCAL_CTRL2 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_FCAL_WINDOWTIME : 8;
        uint32_t RG_SX_FCAL_WAITTIME   : 8;
        uint32_t RG_SX_FCAL_WAI4US     : 8;
        uint32_t RG_SX_FCAL_WAI1US     : 8;
    } b;
} s_RG_SX_FCAL_CTRL2;

typedef union s_RG_SX_SDM_INT {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_SDM_INT       : 8;
        uint32_t RG_SX_SDM_DATA_GAIN : 8;
        uint32_t RG_SX_SDM_DATA      : 8;
        uint32_t RESERVED_0          : 8;
    } b;
} s_RG_SX_SDM_INT;

typedef union s_RG_SX_SDM_FRAC {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_SDM_FRAC : 25;
        uint32_t RESERVED_0     : 7;
    } b;
} s_RG_SX_SDM_FRAC;

typedef union s_RG_SX_FCAL_CTRL5 {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_AGC_CAL_EN    : 1;
        uint32_t RG_SX_VCO_I         : 3;
        uint32_t RG_SX_ACAL_WAITTIME : 8;
        uint32_t RG_SX_VCO_I_SEL     : 1;
        uint32_t RG_SX_VCO_ACAL_EN   : 1;
        uint32_t RESERVED_0          : 18;
    } b;
} s_RG_SX_FCAL_CTRL5;

typedef union s_RG_SX_FCAL_RD0 {
    uint32_t data;
    struct
    {
        uint32_t RO_SX_VCO_ACAL_BUFF : 32;
    } b;
} s_RG_SX_FCAL_RD0;

typedef union s_RG_SX_FCAL_RD1 {
    uint32_t data;
    struct
    {
        uint32_t RO_DA_SX_VCOC_P         : 7;
        uint32_t RO_DA_SX_VCOC_T         : 5;
        uint32_t RO_VCO_CAL_ST           : 3;
        uint32_t RESERVED_1              : 1;
        uint32_t RO_SX_VCO_ACAL_FCFINISH : 1;
        uint32_t RESERVED_2              : 3;
        uint32_t RO_BIAS_STEP_MNT        : 4;
        uint32_t RO_GAIN_STEP_MNT        : 4;
        uint32_t RESERVED_3              : 4;
    } b;
} s_RG_SX_FCAL_RD1;

typedef union s_RG_SX_COUNT_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_COUNT_WINDOWTIME : 16;
        uint32_t RG_COUNT_EN         : 1;
        uint32_t RESERVED_0          : 15;
    } b;
} s_RG_SX_COUNT_CTRL;

typedef union s_RG_SX_COUNT_RD0 {
    uint32_t data;
    struct
    {
        uint32_t RO_COUNT_RESULT : 32;
    } b;
} s_RG_SX_COUNT_RD0;

typedef union s_RG_SX_COUNT_RD1 {
    uint32_t data;
    struct
    {
        uint32_t RO_CNT_WINDOW_NMT : 16;
        uint32_t RO_COUNT_FCFINISH : 1;
        uint32_t RESERVED_0        : 15;
    } b;
} s_RG_SX_COUNT_RD1;

typedef union s_RG_SX_SDM_CTRL {
    uint32_t data;
    struct
    {
        uint32_t RG_SX_SDM_DELAY         : 9;
        uint32_t RESERVED_0              : 7;
        uint32_t RG_SX_SDM_DITHER_SHIFT  : 3;
        uint32_t RESERVED_1              : 5;
        uint32_t RG_SX_SDM_DATA_SEL      : 1;
        uint32_t RG_SX_SDM_DATA_TC       : 1;
        uint32_t RG_SX_SDM_DITHER_EN     : 1;
        uint32_t RG_SX_SDM_INPUT_ZERO_EN : 1;
        uint32_t RG_SX_SDM_CLK_SEL       : 1;
        uint32_t RG_SX_SDM_RST_N         : 1;
        uint32_t RG_SX_SDM_FRAC_EN       : 1;
        uint32_t RESERVED_2              : 1;
    } b;
} s_RG_SX_SDM_CTRL;

typedef union s_RG_RF_REV {
    uint32_t data;
    struct
    {
        uint32_t RG_RF_REV : 32;
    } b;
} s_RG_RF_REV;

typedef struct RF_s {
    volatile union s_RG_TOP_CTRL      RG_TOP_CTRL;      // 0x0
    volatile union s_RG_BG_RCAL_MAN   RG_BG_RCAL_MAN;   // 0x4
    volatile union s_RG_BG_RCAL_CTRL  RG_BG_RCAL_CTRL;  // 0x8
    volatile union s_RG_BG_RCAL_RD    RG_BG_RCAL_RD;    // 0xc
    volatile union s_RG_TS_CTRL       RG_TS_CTRL;       // 0x10
    volatile union s_RG_TS_RD0        RG_TS_RD0;        // 0x14
    volatile union s_RG_TS_RD1        RG_TS_RD1;        // 0x18
    volatile uint32_t                 reserved_0[1];    // 0x1c
    volatile union s_RG_OSC32M_CTRL0  RG_OSC32M_CTRL0;  // 0x20
    volatile union s_RG_OSC32M_CTRL1  RG_OSC32M_CTRL1;  // 0x24
    volatile union s_DIG_CLK_CTRL     DIG_CLK_CTRL;     // 0x28
    volatile union s_RG_OSC32M_RD     RG_OSC32M_RD;     // 0x2c
    volatile union s_RG_OSC32K_CTRL   RG_OSC32K_CTRL;   // 0x30
    volatile union s_RG_RCO32K_CTRL   RG_RCO32K_CTRL;   // 0x34
    volatile union s_RG_OSC32K_RD     RG_OSC32K_RD;     // 0x38
    volatile uint32_t                 reserved_1[1];    // 0x3c
    volatile union s_RG_RX_EN_CTRL    RG_RX_EN_CTRL;    // 0x40
    volatile union s_RG_RX_LDO_CTRL   RG_RX_LDO_CTRL;   // 0x44
    volatile union s_RG_RX_DIV_CTRL   RG_RX_DIV_CTRL;   // 0x48
    volatile union s_RG_RX_LNA_CTRL0  RG_RX_LNA_CTRL0;  // 0x4c
    volatile union s_RG_RX_LNA_CTRL1  RG_RX_LNA_CTRL1;  // 0x50
    volatile union s_RG_RX_MIXER_CTRL RG_RX_MIXER_CTRL; // 0x54
    volatile union s_RG_RX_TIA_CTRL   RG_RX_TIA_CTRL;   // 0x58
    volatile union s_RG_RX_CBPF_CTRL  RG_RX_CBPF_CTRL;  // 0x5c
    volatile union s_RG_RX_CBPF_RD    RG_RX_CBPF_RD;    // 0x60
    volatile union s_RG_RXRC_CTRL0    RG_RXRC_CTRL0;    // 0x64
    volatile union s_RG_RXRC_CTRL1    RG_RXRC_CTRL1;    // 0x68
    volatile union s_RG_RXRC_CTRL2    RG_RXRC_CTRL2;    // 0x6c
    volatile union s_RG_RXRC_CTRL3    RG_RXRC_CTRL3;    // 0x70
    volatile union s_RG_RXRC_RD       RG_RXRC_RD;       // 0x74
    volatile union s_RG_RX_ADC_CTRL   RG_RX_ADC_CTRL;   // 0x78
    volatile uint32_t                 reserved_2[1];    // 0x7c
    volatile union s_RG_TX_EN_CTRL    RG_TX_EN_CTRL;    // 0x80
    volatile union s_RG_TX_BIAS_CTRL0 RG_TX_BIAS_CTRL0; // 0x84
    volatile union s_RG_TX_BIAS_CTRL1 RG_TX_BIAS_CTRL1; // 0x88
    volatile union s_RG_TX_PA_RAMP0   RG_TX_PA_RAMP0;   // 0x8c
    volatile union s_RG_TX_PA_RAMP1   RG_TX_PA_RAMP1;   // 0x90
    volatile union s_RG_TX_AUTO_DONE  RG_TX_AUTO_DONE;  // 0x94
    volatile union s_RG_DCDC_CTRL     RG_DCDC_CTRL;     // 0x98
    volatile union s_RG_PMU_RD        RG_PMU_RD;        // 0x9c
    volatile union s_RG_SX_EN_CTRL    RG_SX_EN_CTRL;    // 0xa0
    volatile union s_RG_SX_CTRL0      RG_SX_CTRL0;      // 0xa4
    volatile union s_RG_SX_CTRL1      RG_SX_CTRL1;      // 0xa8
    volatile union s_RG_SX_CTRL2      RG_SX_CTRL2;      // 0xac
    volatile union s_RG_SX_RD         RG_SX_RD;         // 0xb0
    volatile union s_RG_SX_FCAL_CTRL0 RG_SX_FCAL_CTRL0; // 0xb4
    volatile union s_RG_SX_FCAL_CTRL1 RG_SX_FCAL_CTRL1; // 0xb8
    volatile union s_RG_SX_FCAL_CTRL2 RG_SX_FCAL_CTRL2; // 0xbc
    volatile union s_RG_SX_SDM_INT    RG_SX_SDM_INT;    // 0xc0
    volatile union s_RG_SX_SDM_FRAC   RG_SX_SDM_FRAC;   // 0xc4
    volatile union s_RG_SX_FCAL_CTRL5 RG_SX_FCAL_CTRL5; // 0xc8
    volatile union s_RG_SX_FCAL_RD0   RG_SX_FCAL_RD0;   // 0xcc
    volatile union s_RG_SX_FCAL_RD1   RG_SX_FCAL_RD1;   // 0xd0
    volatile union s_RG_SX_COUNT_CTRL RG_SX_COUNT_CTRL; // 0xd4
    volatile union s_RG_SX_COUNT_RD0  RG_SX_COUNT_RD0;  // 0xd8
    volatile union s_RG_SX_COUNT_RD1  RG_SX_COUNT_RD1;  // 0xdc
    volatile union s_RG_SX_SDM_CTRL   RG_SX_SDM_CTRL;   // 0xe0
    volatile uint32_t                 reserved_3[6];    // 0xe4
    volatile union s_RG_RF_REV        RG_RF_REV;        // 0xfc
} rf_module_t;

#endif
