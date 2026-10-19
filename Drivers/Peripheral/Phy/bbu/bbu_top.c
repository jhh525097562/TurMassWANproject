#include "bbu_top.h"
#include "bbu_trx.h"
#include "bbu_func.h"
#include "bbu_param.h"
#include "rfu_trx.h"
#include "rfu_func.h"
#include "tk8620_soc.h"

RAMCODE_SECTION void loopback_next_set(uint8_t data_mode)
{
    bbu_txdata_set(data_mode);
    bbu_rxdata_set(data_mode);
}

CODE_BACK_SECTION void bbu_disable(void)
{
    sys_ctrl14_u sys_ctrl14 = {.data = 0};

    sys_ctrl14.data         = register_read((uint32_t)&SYSCTRL->sys_ctrl14.data);
    sys_ctrl14.b.bbu_enable = 0;
    register_write((uint32_t)&SYSCTRL->sys_ctrl14.data, sys_ctrl14.data);
    ECLIC_DisableIRQ(BBU_IRQn);

    bbu_enable_flag = 0;
}

CODE_BACK_SECTION void bbu_enable(void)
{
    sys_ctrl14_u sys_ctrl14 = {.data = 0};

    if (!bbu_ctrl.frame_cnt) {
        tk_printf("%s err: frame cnt is 0\r\n", __func__);
        return;
    }

    rfu_ctrl.rf_last_freq     = 0;
    rfu_ctrl.tx_lock_fail_cnt = 0;
    rfu_ctrl.rx_lock_fail_cnt = 0;

    switch (bbu_ctrl.slot_ctx[0].slot_type) {
        case SLOT_TYPE_TX_WAKEUP:
            bbu_txbcn_bits_set((bbu_ctrl.bcn_bits & 0x00ff));
            {
                union dagc2_u            dagc2            = {.data = 0};
                union rx_agc_config_37_u rx_agc_config_37 = {.data = 0};

                dagc2.data          = register_read((uint32_t)&BBU_RXTOP->dagc2);
                dagc2.b.dagc2_alpha = 4;
                register_write((uint32_t)&BBU_RXTOP->dagc2, dagc2.data);

                rx_agc_config_37.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_37);
                rx_agc_config_37.b.gain_adj_tim = 250;
                register_write((uint32_t)&BBU_RXAGC->rx_agc_config_37, rx_agc_config_37.data);
            }
            bbu_txbcn_next_set(0);
            bbu_mst_slv_mode_set(BBU_MODE_MASTER);
            // bbu_intvlen_set(xxx); // 忽略，已在wakeup_bcn_set中配置

            rfu_ctrl.rf_tx_status = 0;
            rfu_ctrl.rf_rx_status = 1;
            rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[0].freq);
            break;

        case SLOT_TYPE_TX_BCN:
            bbu_txbcn_next_set(0);
            bbu_mst_slv_mode_set(BBU_MODE_SLAVE);

            if (bbu_param.bcn_mode < MAX_P2P_BCN_MODE) {
                bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
            } else {
                tk_printf("### the mode of txbcn can't be %d!\r\n", bbu_param.bcn_mode);
            }

            rfu_ctrl.rf_tx_status = 0;
            rfu_ctrl.rf_rx_status = 1;
            rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[0].freq);

            break;

        case SLOT_TYPE_RX_WAKEUP:
            register_write((uint32_t)&BBU_RXTOP->ddc, 0);
            {
                union rx_ds_flt_2_u rx_ds_flt_2 = {.data = 0};
                rx_ds_flt_2.data                = register_read((uint32_t)&BBU_RXTOP->rx_ds_flt_2.data);
                rx_ds_flt_2.b.rx_match_bypass   = 0x01;
                register_write((uint32_t)&BBU_RXTOP->rx_ds_flt_2, rx_ds_flt_2.data);

                union dagc2_u dagc2 = {.data = 0};
                dagc2.data          = register_read((uint32_t)&BBU_RXTOP->dagc2);
                dagc2.b.dagc2_alpha = 4;
                register_write((uint32_t)&BBU_RXTOP->dagc2, dagc2.data);

                union rx_agc_config_37_u rx_agc_config_37 = {.data = 0};
                rx_agc_config_37.data                     = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_37);
                rx_agc_config_37.b.gain_adj_tim           = 250;
                register_write((uint32_t)&BBU_RXAGC->rx_agc_config_37, rx_agc_config_37.data);
            }
            bbu_rxagc_timeout_set(1);
            bbu_nosyncin_set(0);
            bbu_rxbcn_next_set(0);
            // bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_SCAN); //忽略，已在bbu_rxbcn_init中调用
            bbu_mst_slv_mode_set(BBU_MODE_SLAVE);
            // bbu_intvlen_set(xxx); // 忽略，已在wakeup_bcn_set中配置

            rfu_ctrl.rf_tx_status = 1;
            rfu_ctrl.rf_rx_status = 0;
            rfu_ctrl.rx_lock_fail_cnt += rfrx_next_set(bbu_ctrl.slot_ctx[0].freq);
            break;

        case SLOT_TYPE_SCAN_BCN:
        case SLOT_TYPE_RX_BCN:
            if (bbu_param.bcn_mode < MAX_P2P_BCN_MODE) { // bcn for p2p
                union mac_config_6_u mac_config_6 = {.data = 0};
                mac_config_6.data                 = register_read((uint32_t)&BBU_MAC->mac_config_6);
                mac_config_6.b.tim_rec            = (4 == bbu_param.bcn_mode ? 2 : 1);
                register_write((uint32_t)&BBU_MAC->mac_config_6, mac_config_6.data);

                bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
            } else if (bbu_param.bcn_mode >= 20 && bbu_param.bcn_mode <= 24) { // p2p for listen
                bbu_intvlen_set(0);
            } else {
                tk_printf("### the mode of rxbcn/scanbcn can't be %d!\r\n", bbu_param.bcn_mode);
            }

            bbu_rxbcn_next_set(0);
            bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_SCAN);
            bbu_agc_init(0);

            if (bbu_ctrl.tk8710_flag) {
                union ddc_u ddc    = {.data = 0};
                ddc.b.ddc_freq_ini = 0;
                register_write((uint32_t)&BBU_RXTOP->ddc, ddc.data);
            }
            bbu_mst_slv_mode_set(BBU_MODE_SLAVE);

            rfu_ctrl.rf_tx_status = 1;
            rfu_ctrl.rf_rx_status = 0;
            rfu_ctrl.rx_lock_fail_cnt += rfrx_next_set(bbu_ctrl.slot_ctx[0].freq);
            break;

        case SLOT_TYPE_IDLE:
            bbu_intvlen_set(revisable_data_param[bbu_ctrl.slot_ctx[0].rate_mode].data_intv);
            bbu_idle_next_set(0);
            rfu_ctrl.rf_tx_status = 0;
            rfu_ctrl.rf_rx_status = 0;
            rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[0].freq);
            break;

#if 0
        /* debug mode */
        case SLOT_TYPE_TX_DATA:
            bbu_txdata_next_set();
            bbu_intvlen_set(revisable_data_param[bbu_ctrl.slot_ctx[0].rate_mode].data_intv);

            rfu_ctrl.rf_tx_status = 0;
            rfu_ctrl.rf_rx_status = 1;
            rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[0].freq);
            break;

        case SLOT_TYPE_RX_DATA:
            break;

        case SLOT_TYPE_TX_DATA_LOOP:
            rf_rx_freq_set(500000000);
            bbu_txdata_next_set();
            bbu_rxdata_next_set();
            bbu_trx_mode_next_set(BBU_TX_MODE_DATA_PACKET, BBU_RX_MODE_DATA_PACKET);
            bbu_data_loop_handle();
            rf_rx_open();
            loopback_next_set(bbu_ctrl.slot_ctx[0].rate_mode);
            bbu_intvlen_set(revisable_data_param[bbu_ctrl.slot_ctx[0].rate_mode].data_intv);
            break;
#endif

        default:
            break;
    }

    bbu_ctrl.dbg_ctrl.frame_idx          = 0;
    bbu_ctrl.dbg_ctrl.bcn_lost_cnt       = 0;
    bbu_ctrl.dbg_ctrl.tx_slot_missed_cnt = 0;
    bbu_ctrl.slot_idx                    = 0;
    bbu_ctrl.last_slot_idx               = 0xFF;
    bbu_ctrl.last_work_type              = SLOT_TYPE_MAX;

    bbu_intr_ctrl(INTR_TYPE_HDR, INTR_CTRL_EN);
    bbu_intr_ctrl(INTR_TYPE_BCN, INTR_CTRL_EN);
    bbu_intr_ctrl(INTR_TYPE_RXBUF0, INTR_CTRL_EN);
    bbu_intr_ctrl(INTR_TYPE_RXBUF1, INTR_CTRL_EN);
    bbu_intr_ctrl(INTR_TYPE_TXBUF0, INTR_CTRL_EN);
    bbu_intr_ctrl(INTR_TYPE_TXBUF1, INTR_CTRL_EN);
    sys_ctrl14.data         = register_read((uint32_t)&SYSCTRL->sys_ctrl14.data);
    sys_ctrl14.b.bbu_enable = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl14.data, sys_ctrl14.data);

    eclic_irq_enable(BBU_IRQn, 6, 0);

    bbu_enable_flag = 1;
}

CODE_BACK_SECTION int bbu_init(void)
{
    union mac_config_7_u  mac_config_7  = {.data = 0};
    union mac_config_9_u  mac_config_9  = {.data = 0};
    union mac_config_12_u mac_config_12 = {.data = 0};
    union dagc2_u         dagc2         = {.data = 0};
    rst_ctrl_u            rst_ctrl      = {.data = 0};
    clk_ctrl_u            clk_ctrl      = {.data = 0};
    sys_ctrl14_u          sys_ctrl14    = {.data = 0};
    ao_ctrl9_u            ao_ctrl9      = {.data = 0};

    clk_ctrl.data         = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    clk_ctrl.b.bbu_en     = 1;
    clk_ctrl.b.sysctrl_en = 1;
    // clk_ctrl.b.efuse_en   = 1;
    clk_ctrl.b.ao_en = 1;
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);

    rst_ctrl.data      = register_read((uint32_t)&SYSCTRL->rst_ctrl);
    rst_ctrl.b.bbu_rst = 1;
    register_write((uint32_t)&SYSCTRL->rst_ctrl, rst_ctrl.data);
    rst_ctrl.b.bbu_rst = 0;
    register_write((uint32_t)&SYSCTRL->rst_ctrl, rst_ctrl.data);

    sys_ctrl15_u sys_ctrl15 = {.data = 0};

    sys_ctrl15.data          = register_read((uint32_t)&SYSCTRL->sys_ctrl15);
    sys_ctrl15.b.adc_clk_sel = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl15, sys_ctrl15.data);

    mac_config_12.data          = register_read((uint32_t)&BBU_MAC->mac_config_12);
    mac_config_12.b.trx_inv     = 0; // high level for Tx when use auto trx function
    mac_config_12.b.head_offset = HDR_OFFSET;
    register_write((uint32_t)&BBU_MAC->mac_config_12, mac_config_12.data);

    mac_config_9.data         = register_read((uint32_t)&BBU_MAC->mac_config_9.data);
    mac_config_9.b.ts_st_num  = 1; // generate ts out signal after 1us from slot start position
    mac_config_9.b.tim_adj_en = 0; // enable timing adjust
    register_write((uint32_t)&BBU_MAC->mac_config_9.data, mac_config_9.data);

    ao_ctrl9.data                    = register_read((uint32_t)&AO->ao_ctrl9);
    ao_ctrl9.b.DA_RCO32K_FINE_TRIM   = 0x10;
    ao_ctrl9.b.DA_RCO32K_COARSE_TRIM = 0x8;
    register_write((uint32_t)&AO->ao_ctrl9, ao_ctrl9.data);

    sys_ctrl14.data         = register_read((uint32_t)&SYSCTRL->sys_ctrl14);
    sys_ctrl14.b.bbu_enable = 0;
    register_write((uint32_t)&SYSCTRL->sys_ctrl14, sys_ctrl14.data);

    mac_config_7.data       = register_read((uint32_t)&BBU_MAC->mac_config_7);
    mac_config_7.b.tx_delay = 9;
    register_write((uint32_t)&BBU_MAC->mac_config_7, mac_config_7.data);

    dagc2.data          = register_read((uint32_t)&BBU_RXTOP->dagc2);
    dagc2.b.dagc2_alpha = 4; // from qiaoming
    dagc2.b.stop_en     = bbu_ctrl.dbg_ctrl.rx_stop_ctrl;
    register_write((uint32_t)&BBU_RXTOP->dagc2, dagc2.data);

    bbu_agc_init(1);

    bbu_rf_init_mark |= (1 << 0); // Set bit0 mark bbu init

    return 0;
}
