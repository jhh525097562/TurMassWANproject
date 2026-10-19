#include "bbu_trx.h"
#include "bbu_operation.h"
#include "bbu_param.h"
#include "misc.h"

// 无线唤醒
#define WAKEUP_ID_NUM_PER_GROUP              (32)
#define WAKEUP_INTV_LEN                      (416)
#define WAKEUP_MASTER_TIME_DIFF_OFFSET       (12) // master, slave stage1: timediff = org + (offset + 3*group)
#define WAKEUP_SLAVE_STAGE1_TIME_DIFF_OFFSET WAKEUP_MASTER_TIME_DIFF_OFFSET
#define WAKEUP_SLAVE_STAGE2_TIME_DIFF        (28) // slave stage2: timediff = (28) + 3*group
#define GROUP_TIME_DIFF_STEP                 (16)

static uint8_t phy_tx_buf[BBU_TRX_MAX];
/**
 * @brief        发送数据配置初始化
 * @param[in]    slot_idx:
 */
CODE_BACK_SECTION void bbu_txdata_init(uint8_t slot_idx)
{
    union tx_config_0_u tx_config_0 = {.data = 0};
    union tx_config_1_u tx_config_1 = {.data = 0};
    union tx_config_2_u tx_config_2 = {.data = 0};
    union tx_config_4_u tx_config_4 = {.data = 0};
    union tx_config_5_u tx_config_5 = {.data = 0};

    uint8_t data_mode = bbu_ctrl.slot_ctx[slot_idx].rate_mode;

    if (data_mode > MAX_DATAMODE_NUM) {
        tk_printf("txdata init,mode overflow:%d\n", data_mode);
        return;
    }

    tx_config_0.data        = register_read((uint32_t)&BBU_TXTOP->tx_config_0);
    tx_config_0.b.crc_en    = 1;
    tx_config_0.b.gc_bypass = 1;
    register_write((uint32_t)&BBU_TXTOP->tx_config_0, tx_config_0.data);

    tx_config_4.data      = register_read((uint32_t)&BBU_TXTOP->tx_config_4.data);
    tx_config_4.b.agc_len = revisable_data_param[data_mode].txdata_agclen;
    tx_config_4.b.times   = immutable_data_param[data_mode].times;
    register_write((uint32_t)&BBU_TXTOP->tx_config_4.data, tx_config_4.data);

    tx_config_5.data    = register_read((uint32_t)&BBU_TXTOP->tx_config_5.data);
    tx_config_5.b.model = 1;
    register_write((uint32_t)&BBU_TXTOP->tx_config_5.data, tx_config_5.data);

    tx_config_1.data          = register_read((uint32_t)&BBU_TXTOP->tx_config_1);
    tx_config_1.b.lensymphase = immutable_data_param[data_mode].lensymphase;
    register_write((uint32_t)&BBU_TXTOP->tx_config_1, tx_config_1.data);

    tx_config_2.data          = register_read((uint32_t)&BBU_TXTOP->tx_config_2);
    tx_config_2.b.trans_ratio = 1;                                        // 1: 0.25; 2 : 0.5; 3 : 0.75;
    tx_config_2.b.dsss_num    = immutable_data_param[data_mode].dsss_num; // 0: DSSS = 1; 1 : DSSS=2;2 DSSS = 4 ; 3 DSSS = 8;
    if ((19 == data_mode) || (20 == data_mode)) {
        tx_config_2.b.trans_ratio = 2;
    } else if ((21 == data_mode) || (22 == data_mode)) {
        tx_config_2.b.trans_ratio = 3;
    }
    register_write((uint32_t)&BBU_TXTOP->tx_config_2, tx_config_2.data);
}

/**
 * @brief        发送数据配置初始化
 * @param[in]    slot_idx:
 */
CODE_BACK_SECTION void bbu_rxdata_init(uint8_t slot_idx)
{
    union rx_ds_flt_2_u rx_ds_flt_2 = {.data = 0};
    union rx_sync_0_u   rx_sync_0   = {.data = 0};
    union rx_sync_1_u   rx_sync_1   = {.data = 0};
    union rx_sync_2_u   rx_sync_2   = {.data = 0};
    union rx_demod_u    rx_demod    = {.data = 0};
    union rx_dfe1_u     rx_dfe1     = {.data = 0};
    union acf_u         acf         = {.data = 0};

    uint8_t data_mode = bbu_ctrl.slot_ctx[slot_idx].rate_mode;

    rx_ds_flt_2.data = register_read((uint32_t)&BBU_RXTOP->rx_ds_flt_2.data);
    rx_sync_0.data   = register_read((uint32_t)&BBU_RXTOP->rx_sync_0);
    rx_sync_1.data   = register_read((uint32_t)&BBU_RXTOP->rx_sync_1.data);
    rx_sync_2.data   = register_read((uint32_t)&BBU_RXTOP->rx_sync_2.data);
    rx_demod.data    = register_read((uint32_t)&BBU_RXTOP->rx_demod);
    rx_dfe1.data     = register_read((uint32_t)&BBU_RXTOP->rx_dfe1.data);
    acf.data         = register_read((uint32_t)&BBU_RXTOP->acf.data);
    bbu_gain_set(BBU_AUTO_GAIN, 0x0f07);

    rx_ds_flt_2.b.ds_flt_bypass = immutable_data_param[data_mode].ds_flt_bypass;
    rx_sync_0.b.len_freqcomp    = revisable_data_param[data_mode].len_freqcomp;
    rx_sync_0.b.drift_len       = immutable_data_param[data_mode].drift_len;
    rx_sync_0.b.len_dsss        = immutable_data_param[data_mode].dsss_num;
    rx_sync_0.b.toscope         = revisable_data_param[data_mode].toscope;
    rx_demod.b.fdc_num          = immutable_data_param[data_mode].fdc_num;
    rx_demod.b.fdc_delta        = immutable_data_param[data_mode].fdc_delta;
    rx_sync_2.b.drift_s         = immutable_data_param[data_mode].drift_s;
    rx_sync_2.b.drift_i         = immutable_data_param[data_mode].drift_i;
    acf.b.acf_bypass            = immutable_data_param[data_mode].acf_bypass;
    acf.b.src_norm_inrate       = immutable_data_param[data_mode].src_norm_inrate;
    rx_sync_1.b.freq_inter      = immutable_data_param[data_mode].freq_inter;
    rx_sync_1.b.freq_start      = immutable_data_param[data_mode].freq_start;
    rx_demod.b.fs               = immutable_data_param[data_mode].fs;
    rx_dfe1.b.rx_sft            = 0xaa;
    rx_dfe1.b.rx_cfg            = 0x1;

    register_write((uint32_t)&BBU_RXTOP->rx_ds_flt_2, rx_ds_flt_2.data);
    register_write((uint32_t)&BBU_RXTOP->rx_sync_0, rx_sync_0.data);
    register_write((uint32_t)&BBU_RXTOP->rx_sync_1, rx_sync_1.data);
    register_write((uint32_t)&BBU_RXTOP->rx_sync_2, rx_sync_2.data);
    register_write((uint32_t)&BBU_RXTOP->rx_demod, rx_demod.data);
    register_write((uint32_t)&BBU_RXTOP->rx_dfe1, rx_dfe1.data);
    register_write((uint32_t)&BBU_RXTOP->acf, acf.data);

    union rx_dfe0_u   rx_dfe0   = {.data = 0};
    union rx_format_u rx_format = {.data = 0};
    union rx_dfe2_u   rx_dfe2   = {.data = 0};

    rx_dfe2.data            = register_read((uint32_t)&BBU_RXTOP->rx_dfe2);
    rx_dfe2.b.rx_agc_gain_q = 0x200;
    rx_dfe2.b.rx_agc_gain_i = 0x200;
    register_write((uint32_t)&BBU_RXTOP->rx_dfe2, rx_dfe2.data);

    rx_dfe0.data             = register_read((uint32_t)&BBU_RXTOP->rx_dfe0);
    rx_dfe0.b.dfe_ddc_bypass = 0;
    rx_dfe0.b.dfe_ddc_phase  = 0x1f00000;
    register_write((uint32_t)&BBU_RXTOP->rx_dfe0, rx_dfe0.data);

    rx_format.data          = register_read((uint32_t)&BBU_RXTOP->rx_format);
    rx_format.b.iq_tc_or_us = 1;
    register_write((uint32_t)&BBU_RXTOP->rx_format, rx_format.data);
}

CODE_BACK_SECTION void bbu_agc_init(int mode)
{
    union rx_agc_config_0_u  rx_agc_config_0  = {.data = 0};
    union rx_agc_config_1_u  rx_agc_config_1  = {.data = 0};
    union rx_agc_config_5_u  rx_agc_config_5  = {.data = 0};
    union rx_agc_config_6_u  rx_agc_config_6  = {.data = 0};
    union rx_agc_config_7_u  rx_agc_config_7  = {.data = 0};
    union rx_agc_config_9_u  rx_agc_config_9  = {.data = 0};
    union rx_agc_config_10_u rx_agc_config_10 = {.data = 0};
    union rx_agc_config_37_u rx_agc_config_37 = {.data = 0};

    rx_agc_config_0.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_0);
    rx_agc_config_0.b.rfstable_thr = 0x40;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_0, rx_agc_config_0.data);

    rx_agc_config_1.data              = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_1);
    rx_agc_config_1.b.wait_af_sat_thr = 0x3;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_1, rx_agc_config_1.data);

    rx_agc_config_5.data              = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_5);
    rx_agc_config_5.b.pow_avglen1     = 0x4;
    rx_agc_config_5.b.gain_min_det_db = 0x0;
    rx_agc_config_5.b.gain_hi_db      = 0x108;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_5, rx_agc_config_5.data);

    rx_agc_config_6.data         = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_6);
    rx_agc_config_6.b.pow_avglen = 4;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_6, rx_agc_config_6.data);

    rx_agc_config_7.data          = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_7);
    rx_agc_config_7.b.dagc_avglen = 7;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_7, rx_agc_config_7.data);

    rx_agc_config_37.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_37);
    rx_agc_config_37.b.gain_adj_tim = 250;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_37, rx_agc_config_37.data);

    rx_agc_config_9.data            = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_9);
    rx_agc_config_9.b.rx_gain       = 0xf07;
    rx_agc_config_9.b.rx_set        = 0x0;
    rx_agc_config_9.b.fix_gain_trig = 0;
    rx_agc_config_9.b.rf_sel        = 0;
    rx_agc_config_9.b.ramp_en       = 0;
    rx_agc_config_9.b.pow_det_en    = 1;
    rx_agc_config_9.b.ramp_det_thr0 = 1;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_9, rx_agc_config_9.data);

    rx_agc_config_10.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_10);
    rx_agc_config_10.b.rx_gain_bias = 0;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_10, rx_agc_config_10.data);

    if (mode == 0) {
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_11, (0x0f1 << 16) + 0x0f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_12, (0x1f1 << 16) + 0x1f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_13, (0x3f1 << 16) + 0x3f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_14, (0x7f1 << 16) + 0x7f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_15, (0x771 << 16) + 0x770);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_16, (0x731 << 16) + 0x730);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_17, (0x711 << 16) + 0x710);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_18, (0x713 << 16) + 0x712);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_19, (0x715 << 16) + 0x714);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_20, (0x717 << 16) + 0x716);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_21, (0xf06 << 16) + 0xf17);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_22, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_23, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_24, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_25, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_26, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_27, (0x0f1 << 16) + 0x0f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_28, (0x1f1 << 16) + 0x1f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_29, (0x3f1 << 16) + 0x3f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_30, (0x7f1 << 16) + 0x7f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_31, (0x771 << 16) + 0x770);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_32, (0x731 << 16) + 0x730);
    } else {
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_11, (0xf14 << 16) + 0xf13);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_12, (0xf16 << 16) + 0xf15);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_13, (0xf06 << 16) + 0xf17);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_14, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_15, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_16, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_17, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_18, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_19, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_20, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_21, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_22, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_23, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_24, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_25, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_26, (0xf07 << 16) + 0xf07);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_27, (0x0f1 << 16) + 0x0f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_28, (0x1f1 << 16) + 0x1f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_29, (0x3f1 << 16) + 0x3f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_30, (0x7f1 << 16) + 0x7f0);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_31, (0x771 << 16) + 0x770);
        register_write((uint32_t)&BBU_RXAGC->rx_agc_config_32, (0x731 << 16) + 0x730);
    }

    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_39, (0x711 << 16) + 0x710);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_40, (0x713 << 16) + 0x712);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_41, (0x715 << 16) + 0x714);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_42, (0x717 << 16) + 0x716);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_43, (0x707 << 16) + 0x707);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_44, (0x707 << 16) + 0x707);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_45, (0x707 << 16) + 0x707);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_46, (0x707 << 16) + 0x707);
}

/**
 * @brief        发送BCN初始化，包括唤醒和发送BCN
 *
 */
CODE_BACK_SECTION void bbu_txbcn_init(uint8_t bcn_mode)
{
    union tx_bcn_0_u    tx_bcn_0    = {.data = 0};
    union tx_bcn_1_u    tx_bcn_1    = {.data = 0};
    union tx_bcn_2_u    tx_bcn_2    = {.data = 0};
    union tx_bcn_3_u    tx_bcn_3    = {.data = 0};
    union tx_bcn_4_u    tx_bcn_4    = {.data = 0};
    union tx_bcn_5_u    tx_bcn_5    = {.data = 0};
    union tx_bcn_6_u    tx_bcn_6    = {.data = 0};
    union tx_config_4_u tx_config_4 = {.data = 0};

    const uint16_t bcn_tx_para[16][17] = {
        // BCN模式 0 ~ 11
        {0x1, 0x0, 0x2,  0x0, 0x14, 0x10e, 0x0, 0x820, 0x0, 0x0, 0x0, 0x0, 0xd, 0x0, 0x0,    0x0,  0x0   },
        {0x2, 0x0, 0x0,  0x0, 0x14, 0x86,  0x0, 0x44c, 0x0, 0x0, 0x0, 0x0, 0xc, 0x0, 0x0,    0x0,  0x0   },
        {0x3, 0x0, 0x0,  0x0, 0x14, 0x96,  0x0, 0x215, 0x0, 0x0, 0x0, 0x0, 0xb, 0x0, 0x0,    0x0,  0x0   },
        {0x4, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x102, 0x0, 0x0, 0x0, 0x0, 0xa, 0x0, 0x0,    0x0,  0x0   },
        {0x5, 0x0, 0x5,  0x0, 0x8,  0x8c,  0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0xa, 0x0, 0x0,    0x0,  0x0   },
        {0x6, 0x0, 0x0,  0x0, 0x8,  0x12c, 0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0x7, 0x0, 0x13, 0x0, 0x6,  0x104, 0x0, 0x84,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0x8, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0x9, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0xa, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x41,  0x0, 0x0, 0x0, 0x0, 0x8, 0x8, 0xfff8, 0x19, 0xffe7},
        {0xb, 0x0, 0x0,  0x0, 0x3,  0x8e,  0x0, 0x23,  0x0, 0x0, 0x0, 0x0, 0x7, 0x0, 0x0,    0x0,  0x0   },
        {0xc, 0x0, 0x0,  0x0, 0x4,  0x88,  0x0, 0x11,  0x0, 0x0, 0x0, 0x0, 0x6, 0x0, 0x0,    0x0,  0x0   },
        // 唤醒模式 12 ~ 15
        {0x8, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0x9, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x81,  0x0, 0x0, 0x0, 0x0, 0x9, 0x0, 0x0,    0x0,  0x0   },
        {0xa, 0x0, 0x0,  0x0, 0x6,  0x8c,  0x0, 0x41,  0x0, 0x0, 0x0, 0x0, 0x8, 0x8, 0xfff8, 0x19, 0xffe7},
        {0xb, 0x0, 0x0,  0x0, 0x3,  0x8e,  0x0, 0x23,  0x0, 0x0, 0x0, 0x0, 0x7, 0x0, 0x0,    0x0,  0x0   },
    };

    uint8_t wakeup_flag = 0;

    if (bcn_mode >= 12 && bcn_mode <= 15) {
        wakeup_flag = 1;
    }

    bcn_2_1_mode = bcn_mode;

    tx_bcn_0.data            = register_read((uint32_t)&BBU_TXTOP->tx_bcn_0);
    tx_bcn_0.b.bcn_mode      = bcn_tx_para[bcn_mode][0];
    tx_bcn_0.b.work_mode     = bcn_tx_para[bcn_mode][1];
    tx_bcn_0.b.bcn_bits_mode = bcn_tx_para[bcn_mode][3];
    tx_bcn_0.b.add_offseten  = bcn_tx_para[bcn_mode][6];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_0, tx_bcn_0.data);
#ifdef PERFORMANCE_TEST
    bbu_txbcn_bits_set(bcn_tx_para[2]);
#endif

    tx_bcn_1.data             = register_read((uint32_t)&BBU_TXTOP->tx_bcn_1.data);
    tx_bcn_1.b.bin_diff_step  = bcn_tx_para[bcn_mode][4];
    tx_bcn_1.b.bin_diff_start = bcn_tx_para[bcn_mode][5];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_1.data, tx_bcn_1.data);

    tx_bcn_2.data          = register_read((uint32_t)&BBU_TXTOP->tx_bcn_2.data);
    tx_bcn_2.b.add_offset0 = bcn_tx_para[bcn_mode][13];
    tx_bcn_2.b.add_offset1 = bcn_tx_para[bcn_mode][14];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_2.data, tx_bcn_2.data);

    tx_bcn_3.data          = register_read((uint32_t)&BBU_TXTOP->tx_bcn_3.data);
    tx_bcn_3.b.add_offset2 = bcn_tx_para[bcn_mode][15];
    tx_bcn_3.b.add_offset3 = bcn_tx_para[bcn_mode][16];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_3.data, tx_bcn_3.data);

    tx_bcn_4.data = register_read((uint32_t)&BBU_TXTOP->tx_bcn_4.data);

    if (bbu_ctrl.bcn_id == 0)
        tx_bcn_4.b.time_bin_diff = bcn_tx_para[bcn_mode][7] + (wakeup_flag ? bbu_ctrl.time_diff : 0);
    else
        tx_bcn_4.b.time_bin_diff = bcn_tx_para[bcn_mode][7] + (wakeup_flag ? bbu_ctrl.time_diff : (((bbu_ctrl.bcn_id - 1) % 4) * 16));
    tx_bcn_4.b.freq_bin_diff = bcn_tx_para[bcn_mode][8];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_4.data, tx_bcn_4.data);

    tx_bcn_5.data = register_read((uint32_t)&BBU_TXTOP->tx_bcn_5.data);
#if 1
    // todo: 确认下这里的修改
    tx_bcn_5.b.bcn_tx_conti = 0; // 现在唤醒使用的bcnmode对照的是7~10
#else
    if (mode > 11) { // wakeup mode, send wakeup signal continuously
        tx_bcn_5.b.bcn_tx_conti = 1;
    } else {
        tx_bcn_5.b.bcn_tx_conti = 0;
    }
#endif
    tx_bcn_5.b.wakeup_freq_bin_offset = bcn_tx_para[bcn_mode][10];
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_5.data, tx_bcn_5.data);

    tx_bcn_6.data         = register_read((uint32_t)&BBU_TXTOP->tx_bcn_6.data);
    tx_bcn_6.b.wakeup_rep = 0;
    if (bcn_mode < 12) {
        tx_bcn_6.b.bcn_agc_len = revisable_bcn_param[bcn_mode].txbcn_agclen;
    } else if (bcn_mode >= 12 && bcn_mode <= 15) {
        uint8_t wakeup_mode    = bcn_mode - 12;
        tx_bcn_6.b.bcn_agc_len = wakeup_bcn_param[wakeup_mode].txbcn_agclen;
    } else {
        tk_printf("txbcn mode overflow:%d\n", bcn_mode);
    }
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_6, tx_bcn_6.data);

    tx_config_4.data        = register_read((uint32_t)&BBU_TXTOP->tx_config_4.data);
    tx_config_4.b.times_bcn = bcn_tx_para[bcn_mode][12];
    register_write((uint32_t)&BBU_TXTOP->tx_config_4.data, tx_config_4.data);
}

CODE_BACK_SECTION void bbu_rxbcn_init(uint8_t bcn_mode)
{
    union bcn_0_u         bcn_0         = {.data = 0};
    union bcn_2_u         bcn_2         = {.data = 0};
    union bcn_3_u         bcn_3         = {.data = 0};
    union bcn_4_u         bcn_4         = {.data = 0};
    union bcn_5_u         bcn_5         = {.data = 0};
    union bcn_6_u         bcn_6         = {.data = 0};
    union bcn_7_u         bcn_7         = {.data = 0};
    union bcn_10_u        bcn_10        = {.data = 0};
    union bcn_11_u        bcn_11        = {.data = 0};
    union bcn_12_u        bcn_12        = {.data = 0};
    union bcn_13_u        bcn_13        = {.data = 0};
    union bcn_14_u        bcn_14        = {.data = 0};
    union dagc3_0_u       dagc3_0       = {.data = 0};
    union dagc3_1_u       dagc3_1       = {.data = 0};
    union mac_config_13_u mac_config_13 = {.data = 0};

    uint32_t bcn_offset = 0;

    const uint16_t bcn_rx_para[25][22] = {
        // 0~11 P2P bcn 模式
        {0x1, 0x0, 0x0, 0x0, 0x14, 0x10e, 0x2,    0x0, 0x0,  0x0,  0x850, 0x7f0, 0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x2, 0x0, 0x0, 0x0, 0x14, 0x86,  0x0,    0x0, 0x0,  0x0,  0x45c, 0x43c, 0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x3, 0x0, 0x0, 0x0, 0x14, 0x96,  0x100,  0x0, 0x0,  0x0,  0x21d, 0x20d, 0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x4, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x300,  0x0, 0x0,  0x0,  0x104, 0x100, 0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x5, 0x0, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x6, 0x0, 0x0, 0x0, 0x8,  0x12c, 0xff00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x7, 0x0, 0x0, 0x0, 0x6,  0x104, 0xc13,  0x0, 0x0,  0x0,  0x85,  0x83,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x8, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0f00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x9, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0300, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xa, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0f00, 0x0, 0x0,  0x0,  0x42,  0x40,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x8,   0xfff8, 0x19,  0xffe7},
        {0xb, 0x0, 0x0, 0x0, 0x3,  0x8e,  0x0e00, 0x0, 0x0,  0x0,  0x24,  0x22,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xc, 0x0, 0x0, 0x0, 0x4,  0x88,  0x0700, 0x0, 0x0,  0x0,  0x12,  0x10,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        // 12~15 WAKEUP 模式
        {0x8, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0f00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x9, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0300, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xa, 0x0, 0x0, 0x0, 0x6,  0x8c,  0x0f00, 0x0, 0x0,  0x0,  0x42,  0x40,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x8,   0xfff8, 0x19,  0xffe7},
        {0xb, 0x0, 0x0, 0x0, 0x3,  0x8e,  0x0e00, 0x0, 0x0,  0x0,  0x24,  0x22,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        // not used
        {0x9, 0x2, 0x0, 0x0, 0x6,  0x104, 0xff00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x76, 0x0, 0x50, 128,  0,    0x0,   0x0,    0x0,   0x0   },
        {0xa, 0x2, 0x0, 0x0, 0x6,  0x104, 0xff00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x76, 0x0, 0x50, 128,  0,    0x0,   0x0,    0x0,   0x0   },
        {0xb, 0x2, 0x0, 0x0, 0x6,  0x104, 0xff00, 0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x76, 0x0, 0x50, 128,  0,    0x0,   0x0,    0x0,   0x0   },
        // 19 GW bcn模式
        {0x5, 0x0, 0x1, 0x0, 0x3,  0x8c,  0x300,  0x1, 0x8e, 0x8a, 0x0,   0x0,   0x76, 0x0,  0x0, 0x50, 0x8e, 0x8a, 0x1f4, 0xfe0c, 0x5dc, 0xfa24},
        // 20~24 LBT 模式
        {0x5, 0x1, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0x9, 0x1, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xa, 0x1, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xb, 0x1, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
        {0xc, 0x1, 0x0, 0x0, 0x8,  0x8c,  0x05,   0x0, 0x0,  0x0,  0x82,  0x80,  0x76, 0x0,  0x0, 0x50, 0x0,  0x0,  0x0,   0x0,    0x0,   0x0   },
    };

    /* clang-format off */
    const uint8_t  ds_flt_bypass_bcn[25]   = { 0x20, 0x20, 0x20, 0x20, 0x30, 0x30, 0x30, 0x30, 0x30, 0x38, 0x3c, 0x3e, 0x30, 0x30, 0x38, 0x3c, 0x30, 0x38, 0x3c, 0x30, 0x30, 0x30, 0x38, 0x3c, 0x3e };
    const uint8_t  src_norm_inrate_bcn[25] = { 0x8,  0x4,  0x2,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1,  0x1  };
    const uint16_t osr_rx[25]              = { 256,  128,  64,   32,   16,   16,   16,   16,   16,   8,    4,    2,    16,   16,   8,    4,    16,   8,    4,    16,   16,   16,   16,   16,   16   };
    /* clang-format on */

    uint8_t wakeup_flag = 0;
    uint8_t listen_flag = 0;

    if (bcn_mode >= 12 && bcn_mode <= 15) {
        wakeup_flag = 1;
    } else if (bcn_mode >= 20 && bcn_mode <= 24) {
        listen_flag = 1;
    }

    if (listen_flag) {
        volatile union mac_config_7_u mac_config_7;
        mac_config_7.data        = register_read((uint32_t)&BBU_MAC->mac_config_7);
        mac_config_7.b.wakeup_en = 1; // todo: wakeup_en 的作用？侦听也需要吗？
        register_write((uint32_t)&BBU_MAC->mac_config_7, mac_config_7.data);
    }

    bcn_2_1_mode = bcn_mode;

    bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_SCAN);

#if 1
    bbu_gain_set(BBU_AUTO_GAIN, 0x0f07); // 正常 p2p 以及 listen，使用autogain接收bcn
#else
    // wireless wakeup slave: =6
    // p2p comm             : =0
    // listen               : =9
    if (STARTUP_MODE_WIRELESS_WAKEUP == pwr_manager_startup_mode_get()) {
        bbu_gain_set(BBU_FIX_GAIN, 0x0f07); // 无线唤醒醒来，使用fixgain接收bcn
    } else {
        if (wakeup_mode && wakeup_mode < 8) {
            bbu_gain_set(BBU_FIX_GAIN, 0x0f07); // 无线唤醒侦听，使用fixgain接收bcn
        } else {
            bbu_gain_set(BBU_AUTO_GAIN, 0x0f07); // 正常p2p，使用autogain接收bcn
        }
    }
#endif

    switch (bcn_mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11: // 0~11 for p2p
        case 12: // for wakeup mode.1
        case 13: // for wakeup mode.2
        case 14: // for wakeup mode.3
        case 15: // for wakeup mode.4
            break;
        case 16:
        case 17:
            bcn_offset = 2069; // average value by 200 times master cnt // 0x11960;
            break;
        case 18:
            bcn_offset = 83514; // average value by 200 times master cnt // 0x11960;
            break;
        case 19:                 // for GW mode
            bcn_offset = 150244; // average value by 200 times master cnt // 0x11960;
            break;
        case 20:                 // for lbt mode1
            bcn_offset = 150244; // average value by 200 times master cnt // 0x11960;
            break;
        case 21:                // for lbt mode2
            bcn_offset = 83304; // average value by 200 times master cnt // 0x11960;
            break;
        case 22: // for lbt mode3
            bcn_offset = 50284;
            break;
        case 23:                // for lbt mode4
            bcn_offset = 37694; // average value by 200 times master cnt // 0x11960;
            break;
        case 24: // for lbt mode5
            bcn_offset = 25528;
            break;
        default:
            bcn_offset = 67944;
            break;
    }

    uint32_t intv_len;

    if (listen_flag) {
        intv_len = 10;
    } else if (wakeup_flag) {
        intv_len = 0;
    } else {
        intv_len = revisable_bcn_param[bcn_mode].bcn_intv;
    }

    /* 3,7,8,9 are time-based info */
    uint32_t bcn_offset_time_bin = 0;
    uint32_t bcn_time_bin_step   = 0;

    if (bcn_mode < 12) {
        bcn_offset = intv_len + revisable_bcn_param[bcn_mode].txbcn_agclen + immutable_bcn_param[bcn_mode].bcn_body;

        if (bbu_ctrl.bcn_id > 0) {
            if (bcn_mode >= 8 && bcn_mode <= 11)
                bcn_time_bin_step = 32;
            else if (bcn_mode == 7)
                bcn_time_bin_step = 64;
            else if (bcn_mode == 6)
                bcn_time_bin_step = 128;
            else if (bcn_mode == 5)
                bcn_time_bin_step = 256;
            else if (bcn_mode == 4)
                bcn_time_bin_step = 512;
            else if (bcn_mode == 3)
                bcn_time_bin_step = 1024;
            else if (bcn_mode == 2)
                bcn_time_bin_step = 2048;
            else if (bcn_mode == 1)
                bcn_time_bin_step = 4096;
            else if (bcn_mode == 0)
                bcn_time_bin_step = 8192;
            bcn_offset_time_bin = (((bbu_ctrl.bcn_id - 1) % 4) * 16) * bcn_time_bin_step;
            bcn_offset += bcn_offset_time_bin;
        }

        bcn_offset += revisable_bcn_param[bcn_mode].bcn_hwdelay;
    } else if (bcn_mode >= 12 && bcn_mode <= 15) { // 调整正常后，看是否可以与上面合并
        uint8_t wakeup_mode = bcn_mode - 12;
        bcn_offset          = intv_len + wakeup_bcn_param[wakeup_mode].txbcn_agclen + wakeup_bcn_param[wakeup_mode].bcn_body + (bbu_ctrl.time_diff << bbu_ctrl.time_diff_unit);
        bcn_offset += wakeup_bcn_param[wakeup_mode].bcn_hwdelay;
    } else if (bcn_mode >= 16 && bcn_mode <= 19) {
        tk_printf("unused bcn mode!\r\n");
    } else if (bcn_mode >= 20 && bcn_mode <= 24) {
        bcn_offset = intv_len + bcn_offset;
    }

    union rx_dfe0_u   rx_dfe0   = {.data = 0};
    union rx_format_u rx_format = {.data = 0};
    union rx_dfe2_u   rx_dfe2   = {.data = 0};

    rx_dfe2.data            = register_read((uint32_t)&BBU_RXTOP->rx_dfe2);
    rx_dfe2.b.rx_agc_gain_q = 0x200;
    rx_dfe2.b.rx_agc_gain_i = 0x200;
    register_write((uint32_t)&BBU_RXTOP->rx_dfe2, rx_dfe2.data);

    rx_dfe0.data             = register_read((uint32_t)&BBU_RXTOP->rx_dfe0);
    rx_dfe0.b.dfe_ddc_bypass = 0;
    rx_dfe0.b.dfe_ddc_phase  = 0x1f00000;
    register_write((uint32_t)&BBU_RXTOP->rx_dfe0, rx_dfe0.data);

    rx_format.data          = register_read((uint32_t)&BBU_RXTOP->rx_format);
    rx_format.b.iq_tc_or_us = 1;
    register_write((uint32_t)&BBU_RXTOP->rx_format, rx_format.data);

    bcn_6.data = register_read((uint32_t)&BBU_RXTOP->bcn_6);
#ifdef PERFORMANCE_TEST
    bcn_6.b.bcn_bit_mask = bcn_rx_para[6];
#else
    if (wakeup_flag) {
        bcn_6.b.bcn_bit_mask = bbu_ctrl.bcn_bits;
#ifdef BCN_BITS_FREE_CTRL
    } else if (bbu_ctrl.tk8710_flag && bbu_ctrl.dbg_ctrl.bcn_bits_filter_en) {
        bcn_6.b.bcn_bit_mask = bbu_ctrl.dbg_ctrl.bcn_bits_filter;
#endif
    } else {
        bcn_6.b.bcn_bit_mask = 0xff00;
    }
#if 0
    if (bcn_rx_para[2] == 1) {
        if (bcn_rx_para[0] == 4) {
            bcn_offset = bcn_offset - 3 * 512 * bcn_rx_para[4] + 512 * bcn_rx_para[4] * bbu_ctrl.bcn_bits;
        } else if (bcn_rx_para[0] == 8) {
            bcn_offset = bcn_offset - 15 * 64 * bcn_rx_para[4] + 64 * bcn_rx_para[4] * bbu_ctrl.bcn_bits;
        } else if (bcn_rx_para[0] == 9) {
            bcn_offset = bcn_offset - 3 * 32 * bcn_rx_para[4] + 32 * bcn_rx_para[4] * bbu_ctrl.bcn_bits;
        } else if (bcn_rx_para[0] == 10) {
            bcn_offset = bcn_offset - 15 * 32 * bcn_rx_para[4] + 32 * bcn_rx_para[4] * bbu_ctrl.bcn_bits;
        }
    }
#endif
#endif
    bcn_6.b.min_energy_hold = 7;
    bcn_6.b.min_energy_diff = 5;
    register_write((uint32_t)&BBU_RXTOP->bcn_6, bcn_6.data);

    dagc3_0.data = register_read((uint32_t)&BBU_RXTOP->dagc3_0);
    if (10 == bcn_mode || 11 == bcn_mode || 15 == bcn_mode) {
        dagc3_0.b.dagc3_upd_thr = 0xa008;
        dagc3_0.b.dagc3_alpha   = 2;
    } else {
        dagc3_0.b.dagc3_upd_thr = 0x1400d;
        dagc3_0.b.dagc3_alpha   = 0x4;
    }
    register_write((uint32_t)&BBU_RXTOP->dagc3_0, dagc3_0.data);

    dagc3_1.data                  = register_read((uint32_t)&BBU_RXTOP->dagc3_1);
    dagc3_1.b.ds_flt_bypass_bcn   = ds_flt_bypass_bcn[bcn_mode];
    dagc3_1.b.src_norm_inrate_bcn = src_norm_inrate_bcn[bcn_mode];
    dagc3_1.b.dagc3_manual_en     = 1;
    dagc3_1.b.dagc3_manual_sft    = 0;
    register_write((uint32_t)&BBU_RXTOP->dagc3_1, dagc3_1.data);

    mac_config_13.data         = register_read((uint32_t)&BBU_MAC->mac_config_13);
    mac_config_13.b.bcn_offset = bcn_offset;
    register_write((uint32_t)&BBU_MAC->mac_config_13, mac_config_13.data);

    bcn_13.data                 = register_read((uint32_t)&BBU_RXTOP->bcn_13);
    bcn_13.b.wakeup_freq_bin_hi = bcn_rx_para[bcn_mode][16];
    bcn_13.b.wakeup_freq_bin_lo = bcn_rx_para[bcn_mode][17];
    register_write((uint32_t)&BBU_RXTOP->bcn_13, bcn_13.data);

    bcn_14.data            = register_read((uint32_t)&BBU_RXTOP->bcn_14);
    bcn_14.b.wakeup_verify = WAKEUP_VERIFY_TIMES - 1;
    bcn_14.b.max_scope     = bcn_rx_para[bcn_mode][15];
    register_write((uint32_t)&BBU_RXTOP->bcn_14, bcn_14.data);

    bcn_5.data             = register_read((uint32_t)&BBU_RXTOP->bcn_5);
    bcn_5.b.bin_diff_step  = bcn_rx_para[bcn_mode][4];
    bcn_5.b.bin_diff_start = bcn_rx_para[bcn_mode][5];
    register_write((uint32_t)&BBU_RXTOP->bcn_5, bcn_5.data);

    bcn_11.data          = register_read((uint32_t)&BBU_RXTOP->bcn_11);
    bcn_11.b.add_offset0 = bcn_rx_para[bcn_mode][18];
    bcn_11.b.add_offset1 = bcn_rx_para[bcn_mode][19];
    register_write((uint32_t)&BBU_RXTOP->bcn_11, bcn_11.data);

    bcn_12.data          = register_read((uint32_t)&BBU_RXTOP->bcn_12);
    bcn_12.b.add_offset2 = bcn_rx_para[bcn_mode][20];
    bcn_12.b.add_offset3 = bcn_rx_para[bcn_mode][21];
    register_write((uint32_t)&BBU_RXTOP->bcn_12, bcn_12.data);

    bcn_4.data               = register_read((uint32_t)&BBU_RXTOP->bcn_4);
    bcn_4.b.freq_bin_diff_hi = bcn_rx_para[bcn_mode][8];
    bcn_4.b.freq_bin_diff_lo = bcn_rx_para[bcn_mode][9];
    register_write((uint32_t)&BBU_RXTOP->bcn_4, bcn_4.data);

    bcn_3.data = register_read((uint32_t)&BBU_RXTOP->bcn_3);

    if (bbu_ctrl.bcn_id == 0) {
        bcn_3.b.time_bin_diff_hi = bcn_rx_para[bcn_mode][10] + (wakeup_flag ? bbu_ctrl.time_diff : 0);
        bcn_3.b.time_bin_diff_lo = bcn_rx_para[bcn_mode][11] + (wakeup_flag ? bbu_ctrl.time_diff : 0);
    } else {
        bcn_3.b.time_bin_diff_hi = bcn_rx_para[bcn_mode][10] + (wakeup_flag ? bbu_ctrl.time_diff : (((bbu_ctrl.bcn_id - 1) % 4) * 16));
        bcn_3.b.time_bin_diff_lo = bcn_rx_para[bcn_mode][11] + (wakeup_flag ? bbu_ctrl.time_diff : (((bbu_ctrl.bcn_id - 1) % 4) * 16));
    }
    register_write((uint32_t)&BBU_RXTOP->bcn_3, bcn_3.data);

    bcn_2.data           = register_read((uint32_t)&BBU_RXTOP->bcn_2);
    bcn_2.b.bcn_bit_mode = bcn_rx_para[bcn_mode][2];
    bcn_2.b.norm_paral   = 0xc;
    bcn_2.b.wakeup_th    = bcn_rx_para[bcn_mode][13];
    register_write((uint32_t)&BBU_RXTOP->bcn_2, bcn_2.data);

    bcn_0.data        = register_read((uint32_t)&BBU_RXTOP->bcn_0);
    bcn_0.b.bcn_mode  = bcn_rx_para[bcn_mode][0];
    bcn_0.b.work_mode = bcn_rx_para[bcn_mode][1];
    bcn_0.b.delay_out = 3;
    bcn_0.b.osr       = osr_rx[bcn_mode] << 5;
    register_write((uint32_t)&BBU_RXTOP->bcn_0, bcn_0.data);

    bcn_10.data               = register_read((uint32_t)&BBU_RXTOP->bcn_10);
    bcn_10.b.add_offset_en    = bcn_rx_para[bcn_mode][7];
    bcn_10.b.threshold        = bcn_rx_para[bcn_mode][12];
    bcn_10.b.energy_hold_step = bcn_rx_para[bcn_mode][14];
    register_write((uint32_t)&BBU_RXTOP->bcn_10, bcn_10.data);

    bcn_7.data           = register_read((uint32_t)&BBU_RXTOP->bcn_7);
    bcn_7.b.min_energy_1 = 0x28;
    register_write((uint32_t)&BBU_RXTOP->bcn_7, bcn_7.data);
}

RAMCODE_SECTION void bbu_idle_next_set(uint8_t slot_idx)
{
    union mac_config_5_u mac_config_5 = {.data = 0};
    uint32_t             datalen_us   = bbu_ctrl.slot_ctx[slot_idx].time_len;

    // tk_printf("enter %s slot len:%d, data len:%d\n", __func__, BBU_MAC->mac_config_5.b.data_len, datalen_us);
    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = datalen_us;
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);
    bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_IDLE); // bcnpkt or datapkt(will genarate rxbuf isr) to enable period intr
    // tk_printf("exit %s slot len:%d\n", __func__, BBU_MAC->mac_config_5.b.data_len);
}

RAMCODE_SECTION void bbu_txbcn_next_set(uint8_t slot_idx)
{
    union mac_config_5_u mac_config_5 = {.data = 0};
    union mac_config_8_u mac_config_8 = {.data = 0};

    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = bbu_ctrl.slot_ctx[slot_idx].time_len;
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);

    mac_config_8.data          = register_read((uint32_t)&BBU_MAC->mac_config_8);
    mac_config_8.b.demod_delay = 1000;
    register_write((uint32_t)&BBU_MAC->mac_config_8, mac_config_8.data);
    bbu_trx_mode_next_set(BBU_TX_MODE_BCN_PACKET, BBU_RX_MODE_IDLE);
}

RAMCODE_SECTION void bbu_rxbcn_next_set(uint8_t slot_idx)
{
    union mac_config_5_u mac_config_5 = {.data = 0};
    union mac_config_6_u mac_config_6 = {.data = 0};
    union mac_config_8_u mac_config_8 = {.data = 0};

    mac_config_6.data      = register_read((uint32_t)&BBU_MAC->mac_config_6);
    mac_config_6.b.tim_rec = (4 == bbu_param.bcn_mode ? 2 : 1);
    register_write((uint32_t)&BBU_MAC->mac_config_6, mac_config_6.data);

    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = bbu_ctrl.slot_ctx[slot_idx].time_len;
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);

    mac_config_8.data = register_read((uint32_t)&BBU_MAC->mac_config_8);
#if 1
    if (bbu_param.bcn_mode == 24) {
        mac_config_8.b.demod_delay = 400;
    } else {
        mac_config_8.b.demod_delay = 200;
    }
#else
    if (bbu_ctrl.wakeup_mode) { // todo: 侦听时也要配置为10吗？
        mac_config_8.b.demod_delay = 10;
    } else {
        mac_config_8.b.demod_delay = 200;
    }
#endif
    register_write((uint32_t)&BBU_MAC->mac_config_8, mac_config_8.data);
}

RAMCODE_SECTION uint32_t txdata_send(uint32_t slot_idx, uint8_t *tx_buf, uint32_t tx_len)
{
    uint8_t  wr_bytes      = bbu_ctrl.slot_ctx[slot_idx].pkt_byte;
    uint32_t wr_pos        = 0;
    uint32_t remaining_len = 0;

    if ((0 == tx_len) || (tx_len > BBU_TRX_MAX)) {
        bbu_tx_clear(INTR_TYPE_TXBUF0, wr_bytes);
        bbu_tx_clear(INTR_TYPE_TXBUF1, wr_bytes);

        return 0;
    }

    // 最多先填入两个txbuf的数据量。其余的则缓存起来，在txbuf_isr中pingpong发送
    if (tx_len <= wr_bytes) {
        bbu_tx_write(INTR_TYPE_TXBUF0, tx_buf, tx_len);
        remaining_len = 0;
    } else if ((tx_len > wr_bytes) && (tx_len <= wr_bytes * 2)) {
        bbu_tx_write(INTR_TYPE_TXBUF0, tx_buf, wr_bytes);
        bbu_tx_write(INTR_TYPE_TXBUF1, tx_buf + wr_bytes, tx_len - wr_bytes);
        remaining_len = 0;
    } else {
        bbu_tx_write(INTR_TYPE_TXBUF0, tx_buf, wr_bytes);
        bbu_tx_write(INTR_TYPE_TXBUF1, tx_buf + wr_bytes, wr_bytes);
        wr_pos += wr_bytes * 2;
        remaining_len = tx_len - wr_pos;
    }

    if (remaining_len) {
        memcpy(phy_tx_buf, tx_buf + wr_pos, remaining_len);
    }

    return remaining_len;
}

RAMCODE_SECTION int txdata_send_post(uint8_t id, uint32_t wr_pos, uint32_t wr_len)
{
    bbu_tx_write((enum intr_type_e)id, phy_tx_buf + wr_pos, wr_len);

    return 0;
}

RAMCODE_SECTION void bbu_txdata_next_set(void)
{
    union mac_config_5_u mac_config_5 = {.data = 0};

    uint32_t datalen_us = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].time_len;

    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = datalen_us;
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);
    bbu_trx_mode_next_set(BBU_TX_MODE_DATA_PACKET, BBU_RX_MODE_IDLE);
}

RAMCODE_SECTION void bbu_rxdata_next_set(void)
{
    union mac_config_5_u mac_config_5 = {.data = 0};
    union mac_config_8_u mac_config_8 = {.data = 0};

    uint8_t  data_mode  = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].rate_mode;
    uint32_t datalen_us = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].time_len;

    bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_DATA_PACKET);
    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = datalen_us;
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);

    mac_config_8.data          = register_read((uint32_t)&BBU_MAC->mac_config_8);
    mac_config_8.b.demod_delay = revisable_data_param[data_mode].demod_dly + revisable_data_param[data_mode].txdata_agclen;
    register_write((uint32_t)&BBU_MAC->mac_config_8, mac_config_8.data);
}

RAMCODE_SECTION void bbu_data_monitor(void)
{
    union mac_mntr_5_u   mac_mntr_5   = {.data = 0};
    union rx_sync_0_u    rx_sync_0    = {.data = 0};
    union mac_config_8_u mac_config_8 = {.data = 0};

    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
        bbu_data_rssi_intr();
        return;
    }

    mac_mntr_5.data           = register_read((uint32_t)&BBU_MAC->mac_mntr_5.data);
    bbu_ctrl.dbg_ctrl.bcn_cnt = mac_mntr_5.b.bcn_cnt;
    bbu_ctrl.dbg_ctrl.bcn_suc = mac_mntr_5.b.bcn_suc;
    bbu_ctrl.dbg_ctrl.dem_cnt = mac_mntr_5.b.dem_cnt;
    bbu_ctrl.dbg_ctrl.dem_suc = mac_mntr_5.b.dem_suc;

    rx_sync_0.data                = register_read((uint32_t)&BBU_RXTOP->rx_sync_0.data);
    bbu_ctrl.dbg_ctrl.toscope     = rx_sync_0.b.toscope;
    mac_config_8.data             = register_read((uint32_t)&BBU_MAC->mac_config_8.data);
    bbu_ctrl.dbg_ctrl.demod_delay = mac_config_8.b.demod_delay;
    bbu_data_rssi_intr();
}

CODE_BACK_SECTION void bbu_wakeup_bcn_set(wakeup_role_e role, uint8_t mode, uint8_t id, uint32_t freq, uint32_t period)
{
    /* the wakeup flow:
     *
     *     -> wakeup master:                                                  *                                                                   *     *
     *     ___________________________________________________________________*___________________________________________________________________*     *
     *    |      |     |      |                |      |          |            *      |     |      |                |      |          |            *     *
     *    | intv | agc | bcn1 |   *time diff*  | bcn2 | hw_delay | *sw_delay* * intv | agc | bcn1 |   *time diff*  | bcn2 | hw_delay | *sw_delay* * *** * ***
     *    |______|_____|______|________________|______|__________|____________*______|_____|______|________________|______|__________|____________*     *
     *                 |                       |      |                       *            |      |                                               *     *
     *                 |----<time_bin_diff>----|      |                       *            |      |                                               *     *
     *                 |                       |      |                                    |      |
     *
     *                 -> wakeup slave stage.1:                                            |      |
     *                 | bcn1 |--*time_diff1*--| bcn2 |                                    |      |
     *
     *                                         -> wakeup slave stage.2:                    |      |
     *                                         | bcn2 |-----------*time_diff2*-------------| bcn1 |
     *
     *    note:
     *    1. the length of bcn1 and bcn2 are different under different mode;
     *    2. the length of "time diff" varies based on the group to which the id belongs;
     *    3. each group provides 32 ids(0 ~ 31) through bcn_bits mechanism;
     *    4. to scan the wakeup signal one by another, if and only if both of them are checked, the wakeup flow is successful.
     *    5. TimeDiff 实际拆成了两部分：一、bcn init的time_bin_diff配置去掉bcnbody的部分，即org；二、这里的 bbu_ctrl.time_diff
     */

    uint8_t time_unit[MAX_WAKEUP_MODE]     = {6, 5, 5, 5};
    uint8_t time_diff_org[MAX_WAKEUP_MODE] = {1, 1, 1, 3};

    uint8_t  group    = (id / WAKEUP_ID_NUM_PER_GROUP);
    uint32_t intv_len = 0;

    bbu_param.bcn_mode = mode + 11;

    bbu_ctrl.slot_ctx[0].rate_mode = 6; // 指定slot.0的速率模式，是为了让rf_init()按常规速率模式进行初始化
    bbu_ctrl.time_diff_unit        = time_unit[mode - 1];

    switch (role) {
        case WAKEUP_MASTER:
            intv_len = WAKEUP_INTV_LEN;

            // bbu_txbcn_init时使用到
            bbu_ctrl.time_diff = WAKEUP_MASTER_TIME_DIFF_OFFSET + (group * GROUP_TIME_DIFF_STEP);
            // bbu_enable时使用到
            bbu_ctrl.bcn_bits = (id % 32);

            // bbu_enable时使用到
            bbu_ctrl.slot_ctx[0].slot_type = SLOT_TYPE_TX_WAKEUP;
            bbu_ctrl.slot_ctx[0].freq      = freq;
            bbu_ctrl.slot_ctx[0].time_len  = wakeup_bcn_param[mode - 1].txbcn_agclen +
                                             (wakeup_bcn_param[mode - 1].bcn_body + (bbu_ctrl.time_diff << bbu_ctrl.time_diff_unit)) +
                                             0 /* wakeup_bcn_param[mode - 1].bcn_hwdelay */ +
                                             (wakeup_bcn_param[mode - 1].bcn_swdelay + ((group * GROUP_TIME_DIFF_STEP) << bbu_ctrl.time_diff_unit));

            // 时隙流转时使用到
            bbu_ctrl.slot_num  = 1;
            bbu_ctrl.frame_cnt = ((period * 1000) >= (bbu_ctrl.slot_ctx[0].time_len + intv_len))
                                     ? (((period * 1000) / (bbu_ctrl.slot_ctx[0].time_len + intv_len)) + 11)
                                     : 11; // todo:是否能覆盖超长周期

            TRACE_MSG(WAKEUP_PRT_SW, "=> wakeup_master: mode.%d, id.%d, freq.%d, period.%d | group.%d bcn_bits.%d\r\n",
                      mode, id, freq, period, group, bbu_ctrl.bcn_bits);
            TRACE_MSG(WAKEUP_PRT_SW, "  -> bcn_mode.%d: agc.%d bcn_body.%d time_diff.%d hwdelay.0 swdelay.%d | intv.%d time_len.%d frame_cnt.%d\r\n",
                      bbu_param.bcn_mode,
                      wakeup_bcn_param[mode - 1].txbcn_agclen,
                      wakeup_bcn_param[mode - 1].bcn_body,
                      ((bbu_ctrl.time_diff + time_diff_org[mode - 1]) << bbu_ctrl.time_diff_unit),
                      wakeup_bcn_param[mode - 1].bcn_swdelay,
                      intv_len, bbu_ctrl.slot_ctx[0].time_len, bbu_ctrl.frame_cnt);
            break;

        case WAKEUP_SLAVE_STAGE_ONE:
            intv_len = 0;

            // bbu_rxbcn_init 中使用到
            bbu_ctrl.time_diff = WAKEUP_SLAVE_STAGE1_TIME_DIFF_OFFSET + (group * GROUP_TIME_DIFF_STEP);
            bbu_ctrl.bcn_bits  = 0xff00; // 收一组内所有的id
            // bbu_ctrl.bcn_bits = (id % 32); // 收固定id

            // bbu_enable时使用到
            bbu_ctrl.slot_ctx[0].slot_type = SLOT_TYPE_RX_WAKEUP;
            bbu_ctrl.slot_ctx[0].freq      = freq;
            bbu_ctrl.slot_ctx[0].time_len  = WAKEUP_INTV_LEN +
                                             wakeup_bcn_param[mode - 1].txbcn_agclen +
                                             wakeup_bcn_param[mode - 1].bcn_body +
                                             ((WAKEUP_MASTER_TIME_DIFF_OFFSET + (group * GROUP_TIME_DIFF_STEP)) << bbu_ctrl.time_diff_unit) +
                                             0 /* wakeup_bcn_param[mode-1].bcn_hwdelay */ +
                                             (wakeup_bcn_param[mode - 1].bcn_swdelay + ((group * GROUP_TIME_DIFF_STEP) << bbu_ctrl.time_diff_unit));
            bbu_ctrl.slot_ctx[0].time_len <<= 1; // wakeup master 时隙总长的 2 倍

            // 时隙流转时使用到
            bbu_ctrl.frame_cnt = 1;
            bbu_ctrl.slot_num  = 1;

            TRACE_MSG(WAKEUP_PRT_SW, "=> wakeup_slave_stage_1: mode.%d, id.%d, freq.%d, period.%d | group.%d bcn_bits.%d\r\n",
                      mode, id, freq, period, group, (id % 32));
            TRACE_MSG(WAKEUP_PRT_SW, "  -> bcn_mode.%d: agc.%d bcn_body.%d time_diff.%d hwdelay.%d swdelay.%d | intv.%d time_len.%d\r\n",
                      bbu_param.bcn_mode,
                      wakeup_bcn_param[mode - 1].txbcn_agclen,
                      wakeup_bcn_param[mode - 1].bcn_body,
                      ((bbu_ctrl.time_diff + time_diff_org[mode - 1]) << bbu_ctrl.time_diff_unit),
                      wakeup_bcn_param[mode - 1].bcn_hwdelay,
                      wakeup_bcn_param[mode - 1].bcn_swdelay,
                      intv_len, bbu_ctrl.slot_ctx[0].time_len);
            break;

        case WAKEUP_SLAVE_STAGE_TWO:
            intv_len = 0;

            // bbu_rxbcn_init 中使用到
            bbu_ctrl.time_diff = WAKEUP_SLAVE_STAGE2_TIME_DIFF - time_diff_org[mode - 1] + (group * GROUP_TIME_DIFF_STEP);
            bbu_ctrl.bcn_bits  = (id % 32) ^ 0x01; // todo: why?

            // bbu_enable时使用到
            bbu_ctrl.slot_ctx[0].slot_type = SLOT_TYPE_RX_WAKEUP;
            bbu_ctrl.slot_ctx[0].freq      = freq;
            bbu_ctrl.slot_ctx[0].time_len  = WAKEUP_INTV_LEN +
                                             wakeup_bcn_param[mode - 1].txbcn_agclen +
                                             wakeup_bcn_param[mode - 1].bcn_body +
                                             ((WAKEUP_MASTER_TIME_DIFF_OFFSET + (group * GROUP_TIME_DIFF_STEP)) << bbu_ctrl.time_diff_unit) +
                                             0 /* wakeup_bcn_param[mode-1].bcn_hwdelay */ +
                                             (wakeup_bcn_param[mode - 1].bcn_swdelay + ((group * GROUP_TIME_DIFF_STEP) << bbu_ctrl.time_diff_unit));
            bbu_ctrl.slot_ctx[0].time_len <<= 2; // wakeup master 时隙总长的 4 倍

            // 时隙流转时使用到
            bbu_ctrl.frame_cnt = 1;
            bbu_ctrl.slot_num  = 1;

            TRACE_MSG(WAKEUP_PRT_SW, "=> wakeup_slave_stage_2: mode.%d, id.%d, freq.%d, period.%d | group.%d bcn_bits.%d\r\n",
                      mode, id, freq, period, group, bbu_ctrl.bcn_bits);
            TRACE_MSG(WAKEUP_PRT_SW, "  -> bcn_mode.%d: agc.%d bcn_body.%d time_diff.%d hwdelay.%d swdelay.%d | intv.%d time_len.%d\r\n",
                      bbu_param.bcn_mode,
                      wakeup_bcn_param[mode - 1].txbcn_agclen,
                      wakeup_bcn_param[mode - 1].bcn_body,
                      ((bbu_ctrl.time_diff + time_diff_org[mode - 1]) << bbu_ctrl.time_diff_unit),
                      wakeup_bcn_param[mode - 1].bcn_hwdelay,
                      wakeup_bcn_param[mode - 1].bcn_swdelay,
                      intv_len, bbu_ctrl.slot_ctx[0].time_len);
            break;

        default:
            intv_len = 10;
            break;
    }

    bbu_intvlen_set(intv_len);
}
