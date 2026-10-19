#include "bbu_func.h"
#include "bbu_operation.h"
#include "bbu_trx.h"
#include "misc.h"

CODE_BACK_SECTION void bbu_pn_init(uint8_t bcn_mode)
{
    union trx_bcn_share_0_u trx_bcn_share_0 = {.data = 0};
    union trx_bcn_share_1_u trx_bcn_share_1 = {.data = 0};

#if BCN_PN == 1
    uint32_t SegLen = bbu_bcn_seglen(bcn_mode);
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
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19: // for GW mode
            break;
        case 20: // for lbt mode1
            SegLen = 4096;
            break;
        case 21: // for lbt mode2
            SegLen = 2048;
            break;
        case 22: // for lbt mode3
            SegLen = 1024;
            break;
        case 23: // for lbt mode4
            SegLen = 512;
            break;
        case 24: // for lbt mode5
            SegLen = 256;
            break;
        default:
            break;
    }

    trx_bcn_share_0.data         = register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_0);
    trx_bcn_share_0.b.bcn_sh_clr = 1;
    register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_0, trx_bcn_share_0.data);
    trx_bcn_share_0.b.bcn_sh_clr = 0;
    register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_0, trx_bcn_share_0.data);

#if BCN_PN == 1
    if (bcn_mode <= 15) {
        bcn2_1_pn_gen(bcn_mode, SegLen / 4);
    } else if (bcn_mode == 19) {
        bcn2_1_pn_gen(4, 4096 / 4);
    } else {
        trx_bcn_share_1.data = register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1);
        for (int i = 0; i < 4096 / 4; i++) {
            trx_bcn_share_1.b.bcn_sh_d = 0;
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
        }
    }
#else
    uint32_t Value;
    if (bcn_mode == 5) {
        for (int i = 0; i < 512; i++) {
            Value                = ((bcn_data[2 * i + 1] & 0xff0000) << 8) + ((bcn_data[2 * i + 1] & 0xff) << 16) + ((bcn_data[2 * i] & 0xff0000) >> 8) + (bcn_data[2 * i] & 0xff);
            trx_bcn_share_1.data = Value;
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            // tk_printf("0x%x\n", bcn_data[i]);
            if (i < 2) {
                tk_printf("sw:0x%x, reg:0x%x\n", bcn_data[i], register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1));
            }
        }
    } else if (bcn_mode == 6) {
        for (int i = 0; i < 256; i++) {
            Value                = ((bcn_data[4 * i + 3] & 0xff) << 24) + ((bcn_data[4 * i + 2] & 0xff) << 16) + ((bcn_data[4 * i + 1] & 0xff) << 8) + (bcn_data[4 * i] & 0xff);
            trx_bcn_share_1.data = Value;
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            // tk_printf("0x%x\n", bcn_data[i]);
            if (i < 2) {
                tk_printf("sw:0x%x, reg:0x%x\n", bcn_data[i], register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1));
            }
        }
    } else if (bcn_mode == 7) {
        for (int i = 0; i < 128; i++) {
            Value                = ((bcn_data[8 * i + 6] & 0xff) << 24) + ((bcn_data[8 * i + 4] & 0xff) << 16) + ((bcn_data[8 * i + 2] & 0xff) << 8) + (bcn_data[8 * i] & 0xff);
            trx_bcn_share_1.data = Value;
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            // tk_printf("0x%x\n", bcn_data[i]);
            if (i < 2) {
                tk_printf("sw:0x%x, reg:0x%x\n", bcn_data[i], register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1));
            }
        }
    } else if (bcn_mode == 8) {
        for (int i = 0; i < 64; i++) {
            Value                = ((bcn_data[16 * i + 12] & 0xff) << 24) + ((bcn_data[16 * i + 8] & 0xff) << 16) + ((bcn_data[16 * i + 4] & 0xff) << 8) + (bcn_data[16 * i] & 0xff);
            trx_bcn_share_1.data = Value;
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            // tk_printf("0x%x\n", bcn_data[i]);
            if (i < 2) {
                tk_printf("sw:0x%x, reg:0x%x\n", bcn_data[i], register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1));
            }
        }
    } else {
        for (int i = 0; i < sizeof(bcn_data) / sizeof(bcn_data[0]); i++) {
            trx_bcn_share_1.data = bcn_data[i];
            register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            // tk_printf("0x%x\n", bcn_data[i]);
            if (i < 2) {
                tk_printf("sw:0x%x, reg:0x%x\n", bcn_data[i], register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1));
            }
        }
    }
#endif
}

CODE_BACK_SECTION void bbu_param_init(uint8_t data_mode)
{
    if (bbu_ctrl.tk8710_flag) {
        if (bbu_ctrl.bcn_mode == 0) { // 0: default
            if (data_mode >= 9) {
                bbu_param.bcn_mode = 9;
            } else if ((data_mode >= 5) && (data_mode <= 8)) {
                bbu_param.bcn_mode = data_mode;
            }
        } else {
            bbu_param.bcn_mode = (bbu_ctrl.bcn_mode % 10);
        }
    } else {
        if (bbu_ctrl.bcn_mode == 0) { // 0: default
            if (data_mode <= 10) {
                bbu_param.bcn_mode = data_mode;
            } else if (12 == data_mode) {
                bbu_param.bcn_mode = 6;
            } else if ((13 == data_mode) || (19 == data_mode) || (20 == data_mode)) {
                bbu_param.bcn_mode = 7;
            } else if ((14 == data_mode) || (21 == data_mode) || (22 == data_mode)) {
                bbu_param.bcn_mode = 8;
            } else if (15 == data_mode) {
                bbu_param.bcn_mode = 9;
            } else if ((11 == data_mode) || (16 == data_mode) || (18 == data_mode) || (24 == data_mode)) {
                bbu_param.bcn_mode = 10;
            } else if (17 == data_mode) {
                bbu_param.bcn_mode = 11;
            } else if (23 == data_mode) {
                bbu_param.bcn_mode = 3;
            }
        } else {
            bbu_param.bcn_mode = (bbu_ctrl.bcn_mode % 10);
        }
    }

    if (bbu_param.mode_record != data_mode) {
        bbu_param.mode_record = data_mode;
        bbu_pn_init(bbu_param.bcn_mode);
        bbu_txbcn_init(bbu_param.bcn_mode);
        bbu_rxbcn_init(bbu_param.bcn_mode);
    }
}

CODE_BACK_SECTION void bbu_data_loop_handle(void)
{
    bbu_mst_slv_mode_set(BBU_MODE_MASTER);
    bbu_gain_set(BBU_FIX_GAIN, 0x0f07);

    volatile union mac_config_12_u mac_config_12;
    volatile union rx_format_u     rx_format;

    mac_config_12.data        = register_read((uint32_t)&BBU_MAC->mac_config_12);
    mac_config_12.b.tx_end_en = 0;
    register_write((uint32_t)&BBU_MAC->mac_config_12, mac_config_12.data);
    /* the following configuration is only for the default loop mode(24) */
    // rx_sync_0.data = BBU_RXTOP->rx_sync_0.data;
    // rx_sync_0.b.len_freqcomp = 3;
    // BBU_RXTOP->rx_sync_0.data = rx_sync_0.data;
    rx_format.data   = register_read((uint32_t)&BBU_RXTOP->rx_format);
    rx_format.b.loop = 1;
    register_write((uint32_t)&BBU_RXTOP->rx_format, rx_format.data);
}
