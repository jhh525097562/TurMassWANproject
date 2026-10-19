#include <math.h>
#include "bbu_operation.h"
#include "bbu_param.h"

#include "tk8620_soc.h"
#include "pwr_manager.h"

uint32_t g_print_mask = 0;
// uint32_t g_print_mask = 0xffffffff;
uint8_t bbu_rf_init_mark = 0;
uint8_t bbu_enable_flag  = 0;

// uint32_t           bcn_data1[2048];
struct bbu_param_s bbu_param;
int32_t            bcn_2_1_mode;
int16_t            lbt_bcn_rssi = -120;

struct bbu_ctrl_s bbu_ctrl = {
    .last_slot_idx   = 0xFF,
    .slot_idx        = 0,
    .ts_ctrl         = TS_CTRL_IN_DIS,
    .bcn_id          = 0,
    .slot_len_offset = 0,
    .dbg_ctrl        = {
                        .rx_stop_ctrl       = RX_STOP_NONE,
                        .cfo_track_en       = 1,
                        .frame_idx          = 0,
                        .rxbuf_select       = 0,
                        .tk8710_bcn_freq    = 470300000,
                        .tk8710_brd_cfo_ini = -60000,
                        .tk8710_rx_cfo_ini  = -60000,
                        .tk8710_tx_cfo_ini  = -60000,
                        },
};

#ifdef PERFORMANCE_TEST
static uint32_t slot_len_fix[][2] = {
    {2500000, 5000000}, // mode 0
    {1600000, 2700000}, // mode 1
    {1000000, 1500000}, // mode 2
    {500000,  1000000}, // mode 3
    {500000,  600000 }, // mode 4
    {500000,  600000 }, // mode 5
    {500000,  600000 }, // mode 6
    {500000,  600000 }, // mode 7
    {500000,  600000 }, // mode 8
    {500000,  600000 }, // mode 9
    {500000,  600000 }, // mode 10
    {500000,  600000 }, // mode 11
    {500000,  600000 }, // mode 12
    {500000,  600000 }, // mode 13
    {500000,  600000 }, // mode 14
    {500000,  600000 }, // mode 15
    {500000,  600000 }, // mode 16
    {500000,  600000 }, // mode 17
    {500000,  600000 }, // mode 18
    {500000,  600000 }, // mode 19
    {500000,  600000 }, // mode 20
    {500000,  600000 }, // mode 21
    {500000,  600000 }, // mode 22
    {500000,  600000 }, // mode 23
};
#endif

CODE_BACK_SECTION uint32_t bbu_bcn_seglen(uint8_t bcn_mode)
{
    uint32_t SegLen = 0;

    switch (bcn_mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            SegLen = 4096;
            break;
        case 5:
            SegLen = 2048;
            break;
        case 6:
            SegLen = 1024;
            break;
        case 7:
            SegLen = 512;
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            SegLen = 256;
            break;
        case 12:
            SegLen = 512;
            break;
        case 13:
            SegLen = 256;
            break;
        case 14:
            SegLen = 256;
            break;
        case 15:
            SegLen = 256;
            break;
        case 16:
        case 17:
        case 18:
            SegLen = 256;
            break;
        default:
            break;
    }

    return SegLen;
}

CODE_BACK_SECTION int bbu_pktlen_cal(uint8_t data_mode, uint16_t data_bytes, uint8_t *pkt_byte, uint8_t *pkt_block)
{
    if (!pkt_byte || !pkt_block) {
        tk_printf("pktlen cal param err: NULL point\n");
        return -1;
    }

#ifdef PERFORMANCE_TEST // fix slot time for FPGA performance test
    if ((data_mode <= 5) || (10 == data_mode) || (data_mode >= 12)) {
        *pkt_block = 1;
    } else if ((6 == data_mode) || (8 == data_mode)) {
        *pkt_block = 4;
    } else if (7 == data_mode) {
        *pkt_block = 2;
    } else if ((9 == data_mode) || (11 == data_mode)) {
        *pkt_block = 8;
    }

    if (data_mode <= 4) {
        *pkt_byte = 12;
    } else if ((data_mode == 5)) {
        *pkt_byte = 52;
    } else if (data_mode == 6) {
        *pkt_byte = 25;
    } else if ((data_mode >= 7) && (data_mode <= 12)) {
        *pkt_byte = 52;
    } else if (data_mode == 13) {
        *pkt_byte = 37;
    } else if ((data_mode >= 14) && (data_mode <= 22)) {
        *pkt_byte = 52;
    } else if (data_mode == 23) {
        *pkt_byte = 2;
    }
#else
    uint8_t remain_bytes;

    if (data_bytes > (immutable_data_param[data_mode].max_bytes_per_pkt * immutable_data_param[data_mode].max_pkt_num)) {
        *pkt_byte  = immutable_data_param[data_mode].max_bytes_per_pkt;
        *pkt_block = immutable_data_param[data_mode].max_pkt_num;
        TRACE_MSG(BBU_PRT_SW, "pktlen cal err total bytes:%d, max_pkt_len:%d, max_pkt:%d\n",
                  data_bytes, immutable_data_param[data_mode].max_bytes_per_pkt, immutable_data_param[data_mode].max_pkt_num);
        return -1;
    }

    if ((*pkt_block = data_bytes / immutable_data_param[data_mode].max_bytes_per_pkt) > 70) {
        *pkt_block = 70;
        TRACE_MSG(BBU_PRT_SW, "pktlen cal err, too large bytes:%d\n", data_bytes);
    }

    remain_bytes = data_bytes % immutable_data_param[data_mode].max_bytes_per_pkt;
    *pkt_byte    = immutable_data_param[data_mode].max_bytes_per_pkt;

    if (remain_bytes) {
        *pkt_block += 1;
        *pkt_byte = data_bytes / *pkt_block;
        if (data_bytes % *pkt_block) {
            *pkt_byte += 1;
        }

        if (*pkt_byte < immutable_data_param[data_mode].min_bytes_per_pkt) {
            *pkt_byte = immutable_data_param[data_mode].min_bytes_per_pkt;
        }

        remain_bytes = (*pkt_byte - immutable_data_param[data_mode].min_bytes_per_pkt) % immutable_data_param[data_mode].byte_steps;
        if (remain_bytes) {
            *pkt_byte += (immutable_data_param[data_mode].byte_steps - remain_bytes);
        }
    }

#endif

    return 0;
}

CODE_BACK_SECTION static uint32_t pkt_time_cal(uint8_t data_mode, uint8_t pkt_byte, uint8_t pkt_block)
{
    uint32_t tmp_pkt_time = 0;

    tmp_pkt_time = (pkt_byte + 2) * 8;
    if (50 == immutable_data_param[data_mode].cr) {
        tmp_pkt_time = tmp_pkt_time << 1; // *= 2;
    } else if (75 == immutable_data_param[data_mode].cr) {
        tmp_pkt_time = (tmp_pkt_time * 4) / 3;
    } else {
        tk_printf("### cr err!\r\n");
    }

    tmp_pkt_time = (tmp_pkt_time / 4 + 12) * immutable_data_param[data_mode].lensymphase * (1 << immutable_data_param[data_mode].dsss_num);
    tmp_pkt_time = (tmp_pkt_time * (1 << immutable_data_param[data_mode].times)) / 32;
    tmp_pkt_time *= pkt_block;

    return tmp_pkt_time;
}

CODE_BACK_SECTION static int bbu_p2p_pktlen_cal_by_time(uint8_t data_mode, uint32_t slot_time, uint8_t *pkt_byte, uint8_t *pkt_block)
{
    int               ret           = 0;
    volatile uint8_t  tmp_pkt_byte  = 0;
    volatile uint8_t  tmp_pkt_block = 0;
    volatile uint32_t tmp_pkt_time  = 0;

    if (NULL == pkt_byte || NULL == pkt_block) {
        tk_printf("p2p pktlen cal by time param err: NULL point\n");
        return -1;
    }

    /* 与 max_pkt_byte * 1 对应的包长进行对比 */
    tmp_pkt_byte = immutable_data_param[data_mode].max_bytes_per_pkt;
    tmp_pkt_time = pkt_time_cal(data_mode, tmp_pkt_byte, 1);
    // tk_printf("-> 0 total_pkt_time.%lu sigle_pkt_time_max.(%d-%lu)\r\n", slot_time, tmp_pkt_byte, tmp_pkt_time);
    if (slot_time == tmp_pkt_time) {
        *pkt_byte  = tmp_pkt_byte;
        *pkt_block = 1;
        // tk_printf("-> result1: pkt_byte.%d pkt_block.%d\r\n", *pkt_byte, *pkt_block);

        ret = 0;
    } else if (slot_time < tmp_pkt_time) { // 载荷量一定小于 max_bytes_per_pkt * 1 字节
        tmp_pkt_block = 1;
        tmp_pkt_byte -= immutable_data_param[data_mode].byte_steps;
        tmp_pkt_time = pkt_time_cal(data_mode, tmp_pkt_byte, 1);
        while (tmp_pkt_time > slot_time) {
            if (tmp_pkt_byte >= immutable_data_param[data_mode].min_bytes_per_pkt) {
                // tk_printf(" -> 2 single_pkt_time_tmp.[%d,%lu] VS pkt_time.%lu\r\n", tmp_pkt_byte,
                //        tmp_pkt_time, slot_time);

                tmp_pkt_byte -= immutable_data_param[data_mode].byte_steps;
                tmp_pkt_time = pkt_time_cal(data_mode, tmp_pkt_byte, 1);
            } else {
                tmp_pkt_byte = immutable_data_param[data_mode].min_bytes_per_pkt; // 设置的时间比最短包长还短
                // tk_printf(" -> 2 total_pkt_time is too short, use minimal bytes!\r\n");
                break;
            }
        }
        // tk_printf(" -> 2 single_pkt_time_tmp.[%d,%lu] VS pkt_time.%lu\r\n", tmp_pkt_byte,
        //        tmp_pkt_time, slot_time);

        *pkt_byte  = tmp_pkt_byte;
        *pkt_block = tmp_pkt_block;
        // tk_printf("-> result2: pkt_byte.%d pkt_block.%d\r\n", *pkt_byte, *pkt_block);

        ret = 0;
    } else { // 载荷量必定大于 max_bytes_per_pkt * 1 字节，但不排除配置的时间稍微多出，又不足以达到下一档包块及包块大小参数的情况
        tmp_pkt_block = (slot_time / tmp_pkt_time);

        if (0 == (slot_time % tmp_pkt_time)) { // 整除，则包块大小就是 max_bytes_per_pkt
            *pkt_byte  = tmp_pkt_byte;
            *pkt_block = tmp_pkt_block;
            // tk_printf("-> result3.a: pkt_byte.%d pkt_block.%d\r\n", *pkt_byte, *pkt_block);

            ret = 0;
        } else { // 非整除，向上取整后的值，则与实际包块数一致（通过多组验算发现的规律，暂无严格证明）
            uint32_t t1       = 0;
            uint32_t t2       = 0;
            uint32_t pkt_time = 0;

            /* 向上取整之前，对应的包体长度 */
            t1 = pkt_time_cal(data_mode, tmp_pkt_byte, tmp_pkt_block);

            /* 向上取整后，对应的包体长度 */
            pkt_time = slot_time / (tmp_pkt_block + 1); // +1 即向上取整
            tmp_pkt_byte -= immutable_data_param[data_mode].byte_steps;
            tmp_pkt_time = pkt_time_cal(data_mode, tmp_pkt_byte, 1);
            while (pkt_time < tmp_pkt_time) {
                // tk_printf(" -> 3 single_pkt_time_tmp.[%d,%lu] VS pkt_time.%lu\r\n", tmp_pkt_byte,
                //        tmp_pkt_time, pkt_time);

                tmp_pkt_byte -= immutable_data_param[data_mode].byte_steps;
                tmp_pkt_time = pkt_time_cal(data_mode, tmp_pkt_byte, 1);
            }
            // tk_printf(" -> 3 single_pkt_time_tmp.[%d,%lu] VS pkt_time.%lu\r\n", tmp_pkt_byte,
            //        tmp_pkt_time, pkt_time);

            t2 = pkt_time_cal(data_mode, tmp_pkt_byte, (tmp_pkt_block + 1)); // +1 即向上取整
            // tk_printf(" -> t1.%lu VS t2.%lu ?\r\n", t1, t2);

            /* 最终结果 */
            if (t1 >= t2) {
                *pkt_byte  = immutable_data_param[data_mode].max_bytes_per_pkt;
                *pkt_block = tmp_pkt_block;
                // tk_printf("-> result3.b: pkt_byte.%d pkt_block.%d\r\n", *pkt_byte, *pkt_block);
            } else {
                *pkt_byte  = tmp_pkt_byte;
                *pkt_block = tmp_pkt_block + 1;
                // tk_printf("-> result3.c: pkt_byte.%d pkt_block.%d\r\n", *pkt_byte, *pkt_block);
            }

            ret = 0;
        }
    }

    return ret;
}

CODE_BACK_SECTION int bbu_pktlen_cal_by_time(uint8_t slot_idx, uint32_t slot_time)
{
    uint8_t pkt_byte  = 0;
    uint8_t pkt_block = 0;

    uint8_t     rate_mode = bbu_ctrl.slot_ctx[slot_idx].rate_mode;
    slot_type_e slot_type = bbu_ctrl.slot_ctx[slot_idx].slot_type;

    // 仅留包体部分计算接近的包块配置
    slot_time -= revisable_data_param[rate_mode].txdata_agclen +
                 revisable_data_param[rate_mode].data_hwdelay +
                 revisable_data_param[rate_mode].data_swdelay;

    if (WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) {
        if ((SLOT_TYPE_TX_BCN == slot_type) || (SLOT_TYPE_RX_BCN == slot_type) ||
            (SLOT_TYPE_SCAN_BCN == slot_type) || (SLOT_TYPE_IDLE == slot_type)) { // 这几类不需要计算pkt参数
            pkt_byte  = 0;
            pkt_block = 0;
        } else {
            bbu_p2p_pktlen_cal_by_time(rate_mode, slot_time, &pkt_byte, &pkt_block);
        }
    } else {
        return -1;
    }

    bbu_ctrl.slot_ctx[slot_idx].pkt_block = pkt_block;
    bbu_ctrl.slot_ctx[slot_idx].pkt_byte  = pkt_byte;
    bbu_ctrl.slot_ctx[slot_idx].byte_len  = bbu_ctrl.slot_ctx[slot_idx].pkt_block * bbu_ctrl.slot_ctx[slot_idx].pkt_byte;

    return 0;
}

/* return val: slot length(us) */
CODE_BACK_SECTION uint32_t bbu_slotlen_cal(uint8_t slot_idx)
{
    uint32_t slot_len;
    uint32_t slot_len_channel = 0;
#ifdef PERFORMANCE_TEST // fix slot time for FPGA performance test
    uint8_t data_mode = bbu_ctrl.slot_ctx[slot_idx].rate_mode;
    if (slot_idx) {
        slot_len = slot_len_fix[data_mode][1] - INTV_LEN;
    } else {
        slot_len = slot_len_fix[data_mode][0] - INTV_LEN;
    }
#else
    slot_type_e slot_type = bbu_ctrl.slot_ctx[slot_idx].slot_type;
    uint8_t     data_mode = bbu_ctrl.slot_ctx[slot_idx].rate_mode;

    if ((SLOT_TYPE_TX_BCN == slot_type) || (SLOT_TYPE_RX_BCN == slot_type) ||
        (SLOT_TYPE_SCAN_BCN == slot_type)) {
        if (bbu_ctrl.bcn_id > 0 && bbu_param.bcn_mode <= 10) {
            if (bbu_param.bcn_mode == 10 || bbu_param.bcn_mode == 9 || bbu_param.bcn_mode == 8)
                slot_len_channel = 1536;
            else if (bbu_param.bcn_mode == 7)
                slot_len_channel = 3072;
            else if (bbu_param.bcn_mode == 6)
                slot_len_channel = 6144;
            else if (bbu_param.bcn_mode == 5)
                slot_len_channel = 12288;
            else if (bbu_param.bcn_mode == 4)
                slot_len_channel = 24576;
        }
        slot_len = immutable_bcn_param[bbu_param.bcn_mode].bcn_body +
                   revisable_bcn_param[bbu_param.bcn_mode].txbcn_agclen +
                   revisable_bcn_param[bbu_param.bcn_mode].bcn_hwdelay +
                   revisable_bcn_param[bbu_param.bcn_mode].bcn_swdelay + slot_len_channel;
        if (bbu_ctrl.tk8710_flag) {
            slot_len += bbu_ctrl.slot_len_offset;
        }
    } else {
        if (bbu_ctrl.tk8710_flag) {
            uint8_t  pkt_block = bbu_ctrl.slot_ctx[slot_idx].pkt_block;
            uint32_t data_hw_delay_value;

            data_hw_delay_value = revisable_data_param[data_mode].data_hwdelay + bbu_ctrl.slot_len_offset;
            slot_len            = pkt_block * revisable_data_param[data_mode].txdata_agclen * 2; // 包体长度
            slot_len += revisable_data_param[data_mode].txdata_agclen +
                        data_hw_delay_value + revisable_data_param[data_mode].data_swdelay;
            if (5 == data_mode) {
                slot_len += pkt_block * 2 + 1;
            }
            if (slot_idx % 3 == 2) {
                if (5 == data_mode) {
                    slot_len += 65000 - 21492;
                } else if (6 == data_mode) {
                    slot_len += 31500 - 19728;
                } else if (7 == data_mode) {
                    slot_len += 14500 - 12000;
                } else if (8 == data_mode) {
                    slot_len += 8000 - 5600;
                } else if (9 == data_mode) {
                    slot_len += 4500 - 2800;
                }
            }
        } else {
            uint8_t pkt_block = bbu_ctrl.slot_ctx[slot_idx].pkt_block;
            uint8_t pkt_byte  = bbu_ctrl.slot_ctx[slot_idx].pkt_byte;
            /* ((x+2)*8/CR/4 + 12)*tx_config_1.lensymphase * 2^tx_config_2.dsss_num * 2^onfig_4.times / 32 */
            slot_len = (pkt_byte + 2) * 8;
            if (50 == immutable_data_param[data_mode].cr) {
                slot_len *= 2;
            } else if (75 == immutable_data_param[data_mode].cr) {
                slot_len = (slot_len * 4) / 3;
            }
            slot_len = (slot_len / 4 + 12) * immutable_data_param[data_mode].lensymphase * (1 << immutable_data_param[data_mode].dsss_num);
            slot_len = (slot_len * (1 << immutable_data_param[data_mode].times)) / 32;
            slot_len *= pkt_block; // 包体长度
            slot_len += revisable_data_param[data_mode].txdata_agclen +
                        revisable_data_param[data_mode].data_hwdelay +
                        revisable_data_param[data_mode].data_swdelay;
        }
    }
#endif

    return slot_len;
}

#if BCN_PN
CODE_BACK_SECTION void bcn2_1_pn_gen(uint32_t Bcn_mode, uint32_t SegLen)
{
    int i;
    int localSample64tmp1[64]   = {0};
    int f_pulse_GaussianIn[256] = {0};

    int localSample64tmp1tmp = 0;
    int phi_phase_s[64];
    int Lpulse = 4;
    int T1     = 64;
    int Nbit   = 64;
    int st[4]  = {0, -1, -1, -1};
    // double phi_phase_off = -2.3562;
    int sign, accum, st_tmp;
    int shift[4];
    int midx = 2;
    // float h = 0.5;
    int8_t  bitArrIn[64];
    uint8_t PN_SEL = 0;
    int     j, k;
    int     tmpstep;

    union trx_bcn_share_1_u trx_bcn_share_1 = {.data = 0};
    trx_bcn_share_1.data                    = register_read((uint32_t)&BBU_TXTOP->trx_bcn_share_1);

    static int32_t f_pulse_Gaussian[256] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 21, 24, 27, 30, 34, 37, 42, 47, 52, 58, 64, 71, 78, 87,
        96, 106, 116, 128, 141, 154, 169, 186, 203, 222, 243, 265, 288, 314, 341, 371, 403, 437, 473, 512, 553, 597, 645, 695,
        748, 805, 865, 929, 997, 1069, 1144, 1224, 1309, 1398, 1491, 1590, 1693, 1801, 1915, 2034, 2159, 2290, 2426, 2568,
        2716, 2870, 3031, 3198, 3371, 3550, 3737, 3930, 4129, 4335, 4548, 4768, 4994, 5228, 5468, 5714, 5968, 6227, 6494,
        6767, 7046, 7332, 7624, 7922, 8226, 8535, 8850, 9171, 9497, 9828, 10164, 10505, 10850, 11199, 11552, 11909, 12269,
        12633, 13000, 13369, 13740, 14114, 14490, 14867, 15245, 15624, 16004, 16384, 16764, 17144, 17523, 17901, 18278,
        18654, 19028, 19399, 19768, 20135, 20499, 20859, 21216, 21569, 21918, 22263, 22604, 22940, 23271, 23597, 23918,
        24233, 24542, 24846, 25144, 25436, 25722, 26001, 26274, 26541, 26800, 27054, 27300, 27540, 27774, 28000, 28220,
        28433, 28639, 28838, 29031, 29218, 29397, 29570, 29737, 29898, 30052, 30200, 30342, 30478, 30609, 30734, 30853,
        30967, 31075, 31178, 31277, 31370, 31459, 31544, 31624, 31699, 31771, 31839, 31903, 31963, 32020, 32073, 32123,
        32171, 32215, 32256, 32295, 32331, 32365, 32397, 32427, 32454, 32480, 32503, 32525, 32546, 32565, 32582, 32599,
        32614, 32627, 32640, 32652, 32662, 32672, 32681, 32690, 32697, 32704, 32710, 32716, 32721, 32726, 32731, 32734,
        32738, 32741, 32744, 32747, 32749, 32751, 32753, 32755, 32757, 32758, 32759, 32760, 32761, 32762, 32763, 32764,
        32765, 32765, 32766, 32766, 32766, 32767, 32767, 32767, 32768, 32768};
    static uint32_t PN_16[4]   = {0x06270627, 0x20dd20dd, 0x0f970f97, 0xf753f753};
    static uint32_t PN_32[4]   = {0x01c49ffa, 0x20df6026, 0x32451059, 0x9719b5f0};
    static uint32_t PN_64_H[4] = {0x01c49ffa, 0x1145138D, 0x3E61A9CB, 0x071E85CC};
    static uint32_t PN_64_L[4] = {0x20df6026, 0x827E3F00, 0xF8421800, 0x5C31B9C0};

    uint32_t bcn_data_32;
    int16_t  phase_int1, phase_int2, phase_int3, phase_int4;
    uint16_t phase_int11, phase_int22, phase_int33, phase_int44;
    uint16_t phase_int11tmp, phase_int22tmp, phase_int33tmp, phase_int44tmp;
    uint32_t BitArrH, BitArrL = 0, BitArrNum = 0;

    /* mode 19 is only for rx LBT */
    if ((Bcn_mode <= 8) || (19 == Bcn_mode)) {
        BitArrH   = 0xf6097e0f;
        BitArrL   = 0x2c348939;
        BitArrNum = 64;
    } else if (Bcn_mode == 9) {
        BitArrH   = 0;
        BitArrL   = 0xf6097e0f;
        BitArrNum = 32;
    } else if (Bcn_mode == 10) {
        BitArrH   = 0;
        BitArrL   = 0xf6090000;
        BitArrNum = 16;
    } else if (Bcn_mode == 11) {
        BitArrH   = 0;
        BitArrL   = 0xf0000000;
        BitArrNum = 8;
    } else if (Bcn_mode == 12) {
        BitArrH   = 0xf6097e0f;
        BitArrL   = 0x2c348939;
        BitArrNum = 64;
    } else if (Bcn_mode == 13) {
        BitArrH   = 0xf6097e0f;
        BitArrL   = 0x2c348939;
        BitArrNum = 64;
    } else if (Bcn_mode == 14) {
        BitArrH   = 0;
        BitArrL   = 0xf6097e0f;
        BitArrNum = 32;
    } else if (Bcn_mode == 15) {
        BitArrH   = 0;
        BitArrL   = 0xf6090000;
        BitArrNum = 16;
    } else if (Bcn_mode == 17) {
        BitArrH   = 0;
        BitArrL   = 0xf0f0f0f0;
        BitArrNum = 32;
    } else if (Bcn_mode == 18) {
        BitArrH   = 0;
        BitArrL   = 0xcccc0000;
        BitArrNum = 16;
    }

    if (bbu_ctrl.bcn_id > 0 && Bcn_mode <= 10) {
        PN_SEL = (bbu_ctrl.bcn_id - 1) / 4;
        if (Bcn_mode == 10) {
            BitArrH = PN_16[PN_SEL];
            BitArrL = PN_16[PN_SEL];
        } else if (Bcn_mode == 9) {
            BitArrH = 0; // PN_32[PN_SEL];
            BitArrL = PN_32[PN_SEL];
        } else if (Bcn_mode <= 8) {
            BitArrH = PN_64_H[PN_SEL];
            BitArrL = PN_64_L[PN_SEL];
        }
    }

    if (BitArrNum > 32) {
        for (k = 0; k < BitArrNum; k++) {
            if (k < 32) {
                bitArrIn[k] = BitArrH >> (32 - k - 1) & 0x1;
            } else {
                bitArrIn[k] = BitArrL >> (64 - k - 1) & 0x1;
            }
        }
    } else {
        for (k = 0; k < BitArrNum; k++) {
            bitArrIn[k] = BitArrL >> (32 - k - 1) & 0x1;
        }
    }
    if (Bcn_mode <= 4) {
        T1   = 64;
        Nbit = 64;
    } else if (Bcn_mode == 5) {
        T1   = 32;
        Nbit = 64;
    } else if (Bcn_mode == 6) {
        T1   = 16;
        Nbit = 64;
    } else if (Bcn_mode == 7) {
        T1   = 8;
        Nbit = 64;
    } else if (Bcn_mode == 8) {
        T1   = 4;
        Nbit = 64;
    } else if (Bcn_mode == 9) {
        T1   = 8;
        Nbit = 32;
    } else if (Bcn_mode == 10) {
        T1   = 16;
        Nbit = 16;
    } else if (Bcn_mode == 11) {
        T1   = 32;
        Nbit = 8;
    } else if (Bcn_mode == 12) {
        T1   = 8;
        Nbit = 64;
    } else if (Bcn_mode == 13) {
        T1   = 4;
        Nbit = 64;
    } else if (Bcn_mode == 14) {
        T1   = 8;
        Nbit = 32;
    } else if (Bcn_mode == 15) {
        T1   = 16;
        Nbit = 16;
    } else if (Bcn_mode == 16) {
        T1   = 4;
        Nbit = 64;
    } else if (Bcn_mode == 17) {
        T1   = 8;
        Nbit = 32;
    } else if (Bcn_mode == 18) {
        T1   = 16;
        Nbit = 16;
    } else {
        T1   = 64;
        Nbit = 64;
    }

    tmpstep = 64 / T1;
    for (i = 0; i < 256 / tmpstep; i++) {
        f_pulse_GaussianIn[i] = f_pulse_Gaussian[tmpstep * i];
    }
    for (i = 0; i < 3; i++) {
        st[i + 1] = 2 * bitArrIn[Nbit - 3 + i] - 1;
    }
    for (i = 0; i < Nbit; i++) {
        sign     = 2 * bitArrIn[i] - 1;
        accum    = st[0];
        shift[0] = sign;
        shift[1] = st[3];
        shift[2] = st[2];
        shift[3] = st[1];

        for (k = 0; k < T1; k++) {
            phi_phase_s[k] = 0;
        }
        for (j = 0; j < Lpulse; j++) {
            for (k = 0; k < T1; k++) {
                phi_phase_s[k] += shift[j] * f_pulse_GaussianIn[k + j * T1];
            }
        }
        for (k = 0; k < T1; k++) {
            // phi_phase_s[k] = SystemPI * h * accum + 2 * SystemPI * h * phi_phase_s[k] - phi_phase_off;
            phi_phase_s[k] = 32767 * accum + phi_phase_s[k];
            // localSample64tmp1[k + i * T1] = phi_phase_s[k];
        }
        if (i == 0) {
            localSample64tmp1tmp = phi_phase_s[0];
        }
        for (k = 0; k < T1; k++) {
            localSample64tmp1[k] = phi_phase_s[k] - localSample64tmp1tmp;
        }

        st_tmp = st[0] + st[1];
        if (st_tmp >= 0) {
            st[0] = st_tmp % (2 * midx);
        } else {
            st[0] = (st_tmp + 2 * midx) % (2 * midx);
        }
        st[1] = st[2];
        st[2] = st[3];
        st[3] = sign;

        for (k = 0; k < T1 / 4; k++) {
            phase_int1 = (localSample64tmp1[4 * k] >> 7);
            phase_int2 = (localSample64tmp1[4 * k + 1] >> 7);
            phase_int3 = (localSample64tmp1[4 * k + 2] >> 7);
            phase_int4 = (localSample64tmp1[4 * k + 3] >> 7);

            phase_int11tmp = phase_int1 % 1022;
            phase_int22tmp = phase_int2 % 1022;
            phase_int33tmp = phase_int3 % 1022;
            phase_int44tmp = phase_int4 % 1022;

            phase_int11 = ((phase_int11tmp & 0x3ff) >> 2);
            phase_int22 = ((phase_int22tmp & 0x3ff) >> 2);
            phase_int33 = ((phase_int33tmp & 0x3ff) >> 2);
            phase_int44 = ((phase_int44tmp & 0x3ff) >> 2);

            // bcn_data_32 = (phase_int22  << 10) | phase_int11;
            bcn_data_32 = (phase_int44 << 24) | (phase_int33 << 16) | (phase_int22 << 8) | phase_int11;

            // bcn_data[i * T1 + 2 * k] = phase_int11;
            // bcn_data[i * T1 + 2 * k + 1] = phase_int22;

            // tk_printf("0x%x\n", phase_int11);
            // tk_printf("0x%x\n", phase_int22);
            if ((i * T1 / 4 + k) < SegLen) {
                trx_bcn_share_1.b.bcn_sh_d = bcn_data_32;
                register_write((uint32_t)&BBU_TXTOP->trx_bcn_share_1, trx_bcn_share_1.data);
            }

            // BBU_TXTOP->trx_bcn_share_1.b.bcn_sh_d = bcn_data_32;
            // tk_printf("0x%x\n", bcn_data_32);
        }
    }
}
#endif

/**
 * @brief
 * @param[in]    slave_mode:
 * @note         bbu关闭后才可以切换
 */
CODE_BACK_SECTION void bbu_mst_slv_mode_set(enum bbu_mode_e slave_mode)
{
    union mac_config_3_u mac_config_3 = {.data = 0};

    mac_config_3.data = register_read((uint32_t)&BBU_MAC->mac_config_3);
    if (slave_mode < BBU_MODE_NUM) {
        mac_config_3.b.slave_mode = slave_mode;
    }
    register_write((uint32_t)&BBU_MAC->mac_config_3, mac_config_3.data);
}

RAMCODE_SECTION void bbu_trx_mode_next_set(enum bbu_tx_mode_e tx_mode, enum bbu_rx_mode_e rx_mode)
{
    union mac_config_3_u mac_config_3 = {.data = 0};

    mac_config_3.data = register_read((uint32_t)&BBU_MAC->mac_config_3);
    if (tx_mode < BBU_TX_MODE_MAX) {
        mac_config_3.b.tx_mode = tx_mode;
    }
    if (rx_mode < BBU_RX_MODE_MAX) {
        mac_config_3.b.rx_mode = rx_mode;
    }
    register_write((uint32_t)&BBU_MAC->mac_config_3, mac_config_3.data);
}

CODE_BACK_SECTION void bbu_gain_set(enum bbu_fix_gain_e en, uint16_t fix_gain_val)
{
    union rx_agc_config_1_u rx_agc_config_1 = {.data = 0};
    union rx_agc_config_9_u rx_agc_config_9 = {.data = 0};

    if (en >= BBU_GAIN_MAX) {
        tk_printf("gain set err:%d\r\n", en);
        return;
    }

    rx_agc_config_1.data     = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_1);
    rx_agc_config_9.data     = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_9);
    rx_agc_config_9.b.rx_set = en;

    if (en == BBU_FIX_GAIN) {
        rx_agc_config_1.b.sat_cnt_limit = 0;
        rx_agc_config_9.b.rx_gain       = fix_gain_val;
    } else {
        rx_agc_config_1.b.sat_cnt_limit = 4;
    }

    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_1, rx_agc_config_1.data);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_9, rx_agc_config_9.data);
}

CODE_BACK_SECTION void bbu_nosyncin_set(uint8_t val)
{
    union rx_agc_config_10_u rx_agc_config_10 = {.data = 0};

    rx_agc_config_10.data         = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_10);
    rx_agc_config_10.b.no_sync_in = val;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_10, rx_agc_config_10.data);
}

RAMCODE_SECTION int bbu_intr_ctrl(enum intr_type_e intr_type, enum intr_ctrl_e en)
{
    union mac_config_2_u mac_config_2 = {.data = 0};

    if (intr_type >= INTR_TYPE_MAX) {
        tk_printf("err:%d\n", intr_type);
        return -1;
    }

    mac_config_2.data = register_read((uint32_t)&BBU_MAC->mac_config_2);
    if (INTR_CTRL_EN == en) {
        mac_config_2.data &= ~(1 << intr_type);
        mac_config_2.data &= ~(1 << (intr_type + 16));
    } else if (INTR_CTRL_DIS == en) {
        mac_config_2.data |= (1 << intr_type);
        mac_config_2.data |= (1 << (intr_type + 16));
    }
    register_write((uint32_t)&BBU_MAC->mac_config_2, mac_config_2.data);

    return 0;
}

CODE_BACK_SECTION void bbu_intr_clear(enum intr_type_e intr)
{
    union mac_config_2_u mac_config_2 = {.data = 0};

    mac_config_2.data = register_read((uint32_t)&BBU_MAC->mac_config_2);
    mac_config_2.data |= intr;
    register_write((uint32_t)&BBU_MAC->mac_config_2, mac_config_2.data);
    mac_config_2.data &= ~intr;
    register_write((uint32_t)&BBU_MAC->mac_config_2, mac_config_2.data);
}

CODE_BACK_SECTION enum intr_type_e bbu_intr_type(void)
{
    union mac_mntr_3_u mac_mntr_3 = {.data = 0};

    mac_mntr_3.data = register_read((uint32_t)&BBU_MAC->mac_mntr_3);
    return (enum intr_type_e)(mac_mntr_3.data & 0xff);
}

RAMCODE_SECTION void bbu_rxagc_timeout_set(uint8_t en)
{
    uint32_t timeout_us = 0;
    for (int i = 0; i < bbu_ctrl.slot_num; i++) {
        if ((SLOT_TYPE_TX_BCN == bbu_ctrl.slot_ctx[i].slot_type) || (SLOT_TYPE_RX_BCN == bbu_ctrl.slot_ctx[i].slot_type) ||
            (SLOT_TYPE_SCAN_BCN == bbu_ctrl.slot_ctx[i].slot_type)) {
            timeout_us += (bbu_ctrl.slot_ctx[i].time_len + revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
        } else {
            timeout_us += (bbu_ctrl.slot_ctx[i].time_len + revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_intv);
        }
    }
    timeout_us *= 5;
    if (timeout_us < 1000000) {
        timeout_us = 1000000;
    }

    if ((en) && (STARTUP_MODE_WIRELESS_WAKEUP == pwr_manager_startup_mode_get())) {
        wakeup_config_t wakeup_config;
        ao_wakeup_param_get(&wakeup_config);

        timeout_us += wakeup_config.period * 1000;
    }

    union rx_agc_config_0_u rx_agc_config_0 = {.data = 0};
    union rx_agc_config_1_u rx_agc_config_1 = {.data = 0};
    union rx_agc_config_2_u rx_agc_config_2 = {.data = 0};

    rx_agc_config_1.data = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_1);
    if (en) {
        rx_agc_config_1.b.detwait_timeout_thr = timeout_us / 512 + 1;
    } else {
        rx_agc_config_1.b.detwait_timeout_thr = 0xa000;
    }

    rx_agc_config_0.data             = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_0);
    rx_agc_config_0.b.rx_timeout_thr = timeout_us / 16 + 1;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_0, rx_agc_config_0.data);
    rx_agc_config_2.data            = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_2);
    rx_agc_config_2.b.rx_to_en      = en;
    rx_agc_config_2.b.fine_tgt_db   = 0x1d4;
    rx_agc_config_2.b.powsat_tgt_db = 0x1d4;
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_2, rx_agc_config_2.data);
    register_write((uint32_t)&BBU_RXAGC->rx_agc_config_1, rx_agc_config_1.data);
}

CODE_BACK_SECTION int bbu_period_len_set(uint32_t us)
{
    int                   ret           = HAL_SUCCESS;
    union mac_config_14_u mac_config_14 = {.data = 0};

    if (us > 0xffffff) {
        tk_printf("%s err:%d\r\n", __func__, us);
        return HAL_PARAM_LEN_ERR;
    }

    mac_config_14.data              = register_read((uint32_t)&BBU_MAC->mac_config_14);
    mac_config_14.b.period_intr_len = us;
    register_write((uint32_t)&BBU_MAC->mac_config_14, mac_config_14.data);

    return ret;
}

RAMCODE_SECTION void bbu_tx_write(enum intr_type_e buf_id, uint8_t *buf, uint8_t size)
{
    uint32_t  dest   = 0;
    uint32_t *src    = (uint32_t *)buf;
    uint8_t   remain = size % 4;

    if (size > 64) {
        return;
    }

    if (remain) {
        size += (4 - remain); // align to 4 Byte
    }

    if (INTR_TYPE_TXBUF0 == buf_id) {
        dest = BBU_TXBUF0_BASE;
    } else if (INTR_TYPE_TXBUF1 == buf_id) {
        dest = BBU_TXBUF1_BASE;
    }

    for (int i = 0; i < size; i += 4) {
        register_write(dest + i, src[i / 4]);
    }
}

CODE_BACK_SECTION void bbu_rx_read(enum intr_type_e buf_id, uint8_t *buf, uint8_t size)
{
    uint32_t  src    = 0;
    uint32_t *dest   = (uint32_t *)buf;
    uint8_t   remain = size % 4;

    if (size > 64) {
        return;
    }

    if (remain) {
        size += (4 - remain); // align to 4 Byte
    }

    if (INTR_TYPE_RXBUF0 == buf_id) {
        src = BBU_RXBUF0_BASE;
    } else if (INTR_TYPE_RXBUF1 == buf_id) {
        src = BBU_RXBUF1_BASE;
    }

    for (int i = 0; i < size; i += 4) {
        dest[i / 4] = register_read(src + i);
    }
}

RAMCODE_SECTION void bbu_tx_clear(enum intr_type_e buf_id, uint8_t size)
{
    uint32_t dest   = 0;
    uint8_t  remain = size % 4;

    if (size > 64) {
        return;
    }

    if (remain) {
        size += (4 - remain); // align to 4 Byte
    }

    if (INTR_TYPE_TXBUF0 == buf_id) {
        dest = BBU_TXBUF0_BASE;
    } else if (INTR_TYPE_TXBUF1 == buf_id) {
        dest = BBU_TXBUF1_BASE;
    }

    for (int i = 0; i < size; i += 4) {
        register_write(dest + i, 0);
    }
}

/* mode: 0~23 */
RAMCODE_SECTION void bbu_txdata_set(uint8_t data_mode)
{
    union tx_config_0_u tx_config_0 = {.data = 0};
    union tx_config_2_u tx_config_2 = {.data = 0};
    union tx_config_3_u tx_config_3 = {.data = 0};
    uint8_t             pkt_byte    = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_byte;
    uint8_t             pkt_block   = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_block;

    tx_config_0.data = register_read((uint32_t)&BBU_TXTOP->tx_config_0);
    tx_config_2.data = register_read((uint32_t)&BBU_TXTOP->tx_config_2);
    tx_config_3.data = register_read((uint32_t)&BBU_TXTOP->tx_config_3);

    if (50 == immutable_data_param[data_mode].cr) {
        //((pkt_byte + 2) * 4) * 2
        tx_config_0.b.len_infobit = (pkt_byte + 2) * 8;
    } else if (75 == immutable_data_param[data_mode].cr) {
        //(((pkt_byte + 2) * 4) * 4) / 3
        tx_config_0.b.len_infobit = ((pkt_byte + 2) * 16) / 3;
    }
    if (bbu_ctrl.tk8710_flag) {
        tx_config_2.b.block_num = pkt_block + 1;
    } else {
        tx_config_2.b.block_num = pkt_block;
    }
    tx_config_3.b.data_len_i = pkt_byte * 8;

    register_write((uint32_t)&BBU_TXTOP->tx_config_0, tx_config_0.data);
    register_write((uint32_t)&BBU_TXTOP->tx_config_2, tx_config_2.data);
    register_write((uint32_t)&BBU_TXTOP->tx_config_3, tx_config_3.data);
}

RAMCODE_SECTION void bbu_rxdata_set(uint8_t data_mode)
{
    union rx_sync_0_u rx_sync_0 = {.data = 0};
    union rx_demod_u  rx_demod  = {.data = 0};

    uint8_t pkt_byte  = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_byte;
    uint8_t pkt_block = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_block;

    rx_sync_0.data = register_read((uint32_t)&BBU_RXTOP->rx_sync_0);
    rx_demod.data  = register_read((uint32_t)&BBU_RXTOP->rx_demod);

    if (50 == immutable_data_param[data_mode].cr) {
        //(((pkt_byte + 2) * 8) / 4) * 2
        rx_sync_0.b.sym_num = (pkt_byte + 2) * 4;
    } else if (75 == immutable_data_param[data_mode].cr) {
        rx_sync_0.b.sym_num = ((pkt_byte + 2) * 8) / 3;
    }
    rx_sync_0.b.seg_num = pkt_block;
    rx_demod.b.add_len  = ((pkt_byte + 2) * 8) - (rx_sync_0.b.sym_num * 2); // ((((pkt_byte + 2) * 8 * 8) / 16) * 2) - (rx_sync_0.b.sym_num * 2)

    register_write((uint32_t)&BBU_RXTOP->rx_sync_0, rx_sync_0.data);
    register_write((uint32_t)&BBU_RXTOP->rx_demod, rx_demod.data);
}

/*
 * freq: 100:10KHz, 101: 10.1KHz ....  500: 50KHz,  2048-500: -50KHz
 */
CODE_BACK_SECTION void bbu_txtone_freq_set(uint32_t freq, uint8_t en)
{
    union tx_config_3_u tx_config_3 = {.data = 0};

    tx_config_3.data        = register_read((uint32_t)&BBU_TXTOP->tx_config_3);
    tx_config_3.b.tone_freq = freq;
    tx_config_3.b.tone_en   = en;
    register_write((uint32_t)&BBU_TXTOP->tx_config_3, tx_config_3.data);
}

RAMCODE_SECTION void bbu_intvlen_set(uint32_t intv_len)
{
    union mac_config_4_u mac_config_4 = {.data = 0};

    mac_config_4.data           = register_read((uint32_t)&BBU_MAC->mac_config_4);
    mac_config_4.b.interval_len = intv_len;
    register_write((uint32_t)&BBU_MAC->mac_config_4, mac_config_4.data);
}

CODE_BACK_SECTION void bbu_txbcn_bits_set(uint8_t bcn_bits)
{
    union tx_bcn_0_u tx_bcn_0 = {.data = 0};

    tx_bcn_0.data       = register_read((uint32_t)&BBU_TXTOP->tx_bcn_0);
    tx_bcn_0.b.bcn_bits = bcn_bits;
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_0, tx_bcn_0.data);
}

CODE_BACK_SECTION uint8_t bbu_rxbcn_bits_out(void)
{
    union bcn_obv_7_u bcn_obv_7 = {.data = 0};

    bcn_obv_7.data = register_read((uint32_t)&BBU_RXTOP->bcn_obv_7);
    return bcn_obv_7.b.bcn_bits_out & 0xff;
}

CODE_BACK_SECTION int16_t bbu_bcn_2_1_cfo(void)
{
    int16_t           cfo_by_bcn = 0;
    uint32_t          freqbin    = 0;
    union bcn_obv_7_u bcn_obv_7  = {.data = 0};

    bcn_obv_7.data = register_read((uint32_t)&BBU_RXTOP->bcn_obv_7.data);

    switch (bcn_2_1_mode) {
        case 0: freqbin = 15625; break;     // 3906.25/8192
        case 1: freqbin = 31250; break;     // 7812.5/8192;
        case 2: freqbin = 62500; break;     // 15625.0/8192
        case 3: freqbin = 125000; break;    // 31250.0/8192
        case 4: freqbin = 250000; break;    // 62500.0/8192
        case 5: freqbin = 500000; break;    // 62500.0/4096;
        case 6: freqbin = 1000000; break;   // 62500.0/2048
        case 7: freqbin = 2000000; break;   // 62500.0/1024;
        case 8: freqbin = 4000000; break;   // 62500.0/512;
        case 9: freqbin = 8000000; break;   // 125000.0/512;
        case 10: freqbin = 16000000; break; // 250000.0/512;
        case 11: freqbin = 32000000; break; // 500000.0/512;
        default: freqbin = 250000; break;   // 62500.0/8192;
    }

    /* (64102 - 65536)*(62500/4096) */
    if (bcn_obv_7.b.freq_offset > 32768) {
        if (bbu_ctrl.tk8710_flag) {
            cfo_by_bcn = bcn_obv_7.b.freq_offset - 65536;
        } else {
            cfo_by_bcn = bcn_obv_7.b.freq_offset - 65535;
        }
        return (int16_t)((((cfo_by_bcn * freqbin) >> 14) - 1) >> 1); // maybe lose 1Hz precision
    } else {
        cfo_by_bcn = bcn_obv_7.b.freq_offset;
        return (int16_t)((((cfo_by_bcn * freqbin) >> 14) + 1) >> 1); // maybe lose 1Hz precision
    }
}

/**
 * @brief        获取rxgain
 */
RAMCODE_SECTION static uint8_t bbu_rxgain(void)
{
    union rx_agc_mntr_5_u rx_agc_mntr_5 = {.data = 0};

    rx_agc_mntr_5.data = register_read((uint32_t)&BBU_RXAGC->rx_agc_mntr_5.data);
    return rx_agc_mntr_5.b.r_rx_ic_gain;
}

/**
 * @brief        获取dagc gain
 */
RAMCODE_SECTION static uint8_t bbu_dagc_gain(void)
{
    union rx_agc_mntr_5_u rx_agc_mntr_5 = {.data = 0};

    rx_agc_mntr_5.data = register_read((uint32_t)&BBU_RXAGC->rx_agc_mntr_5.data);
    return rx_agc_mntr_5.b.rx_dagc_gain_db;
}

RAMCODE_SECTION void bbu_data_rssi_intr(void)
{
    union bcn_obv_2_u  bcn_obv_2  = {.data = 0};
    union sync_obv_1_u sync_obv_1 = {.data = 0};

    bbu_ctrl.dbg_ctrl.rx_gain   = bbu_rxgain();
    bbu_ctrl.dbg_ctrl.dagc_gain = bbu_dagc_gain();

    bcn_obv_2.data               = register_read((uint32_t)&BBU_RXTOP->bcn_obv_2.data);
    sync_obv_1.data              = register_read((uint32_t)&BBU_RXTOP->sync_obv_1.data);
    bbu_ctrl.dbg_ctrl.power_int  = bcn_obv_2.b.avg_qpsk;
    bbu_ctrl.dbg_ctrl.data_shift = sync_obv_1.b.dagc2_shift_l;
}

// optimized by yk
CODE_BACK_SECTION int16_t bbu_data_rssi(uint8_t slot_index)
{
    const int log10bw_x10[] = {27, 30, 33, 33, 33, 33, 36, 39,
                               42, 45, 48, 51, 33, 36, 39, 42,
                               45, 48, 51, 36, 36, 36, 36, 33, 51};

    uint8_t  data_mode = bbu_ctrl.slot_ctx[slot_index].rate_mode;
    uint32_t power     = bbu_ctrl.dbg_ctrl.power_int;

    uint16_t i               = 0;
    float    fractional_part = 0.0;

    int result_correct[MAX_DATAMODE_NUM] = {
        0, 0, 0, 0,        // 0 ~ 3
        0, 0, -3, -6,      // 4 ~ 7
        -9, -12, -15, -15, // 8 ~ 11
        0, 0, 0, 0,        // 12 ~ 15
        0, 0, -15, 0,      // 16 ~ 19
        0, 0, 0, 0,        // 20 ~ 23
        0                  // 24
    };

    int16_t rssi = 0;

    if (data_mode >= MAX_DATAMODE_NUM) {
        tk_printf("rssi mode err:%d\r\n", data_mode);
        return 0;
    }

    while (power > 1) { // 计算整数部分
        power >>= 1;
        i++;
    }

    if (i > 2) // 计算小数部分
    {
        uint8_t  tmp = i - 2;
        uint32_t k   = bbu_ctrl.dbg_ctrl.power_int >> tmp & 0x03;
        switch (k) {
            case 0:
                fractional_part = 0.0;
                break;
            case 1:
                fractional_part = 0.9;
                break;
            case 2:
                fractional_part = 1.8;
                break;
            case 3:
                fractional_part = 2.4;
                break;
            default: break;
        }
    }

    rssi = -85 + RSSI_OFFSET + result_correct[data_mode] - bbu_ctrl.dbg_ctrl.rx_gain + log10bw_x10[data_mode] + 3 * i + fractional_part -
           6.02 * bbu_ctrl.dbg_ctrl.data_shift - (double)(bbu_ctrl.dbg_ctrl.dagc_gain); // bcn rssi is in rx_top 0xe4

    return rssi;
}

RAMCODE_SECTION void bbu_bcn_rssi_intr(void)
{
    union sync_obv_1_u sync_obv_1 = {.data = 0};
    union bcn_obv_6_u  bcn_obv_6  = {.data = 0};

    bbu_ctrl.dbg_ctrl.rx_gain      = bbu_rxgain();
    bbu_ctrl.dbg_ctrl.dagc_gain    = bbu_dagc_gain();
    sync_obv_1.data                = register_read((uint32_t)&BBU_RXTOP->sync_obv_1.data);
    bbu_ctrl.dbg_ctrl.bcn_shift    = sync_obv_1.b.dagc3_shift;
    bcn_obv_6.data                 = register_read((uint32_t)&BBU_RXTOP->bcn_obv_6.data);
    bbu_ctrl.dbg_ctrl.bcn_rssi_reg = bcn_obv_6.b.bcn_rssi;
}

CODE_BACK_SECTION int bbu_bcn_rssi(void)
{
    int bcn_rssi_int = 0;
    int bcn_rssi     = 0;

    if (bbu_ctrl.dbg_ctrl.bcn_rssi_reg < 2048) {
        bcn_rssi_int = bbu_ctrl.dbg_ctrl.bcn_rssi_reg;
        // bcn_rssi = 10*log10(((double)bcn_rssi_int / 32.0)) - rx_gain - (double)(dagc_gain / 2.0)  - 20 * log10((double)1.0 * (1 << bcn_shift)) + (10 * log10(1 / 1000.0)) - 18;
        // bcn_rssi = ((double)bcn_rssi_int / 32.0) - bbu_ctrl.dbg_ctrl.rx_gain - (double)(bbu_ctrl.dbg_ctrl.dagc_gain / 2.0) - 20 * log10((double)1.0 * (1 << bbu_ctrl.dbg_ctrl.bcn_shift)) + (10 * log10(1 / 1000.0)) - 18 * 2 + 10;
    } else {
        bcn_rssi_int = bbu_ctrl.dbg_ctrl.bcn_rssi_reg - 4096;
        // bcn_rssi = 10*log10(((double)bcn_rssi_int / 32.0)) - rx_gain - (double)(dagc_gain / 2.0) - 20 * log10((double)1.0 * (1 << bcn_shift)) +  (10 * log10(1 / 1000.0)) - 18;//  + (int)(10 * log10((double)1000.0 / RXGAIN_FS));
        // bcn_rssi = ((double)bcn_rssi_int / 32.0) - bbu_ctrl.dbg_ctrl.rx_gain - (double)(bbu_ctrl.dbg_ctrl.dagc_gain / 2.0) - 20 * log10((double)1.0 * (1 << bbu_ctrl.dbg_ctrl.bcn_shift)) + (10 * log10(1 / 1000.0)) - 18 * 2 + 10;
    }

    // from yk
    bcn_rssi = (bcn_rssi_int >> 7) - bbu_ctrl.dbg_ctrl.rx_gain - (double)(bbu_ctrl.dbg_ctrl.dagc_gain) - 6.02 * bbu_ctrl.dbg_ctrl.bcn_shift - RSSI_OFFSET + 2;
    // tk_printf("bcn sync on:%d, bcn_rssi_flt:%d, bcn_rssi_fxp:%d, bcn_rssi_int q:%d\n", bbu_bcn_syncon_get(), (int)bcn_rssi, BBU_RXTOP->bcn_obv_6.b.bcn_rssi, bcn_rssi_int);

    return bcn_rssi;
}

CODE_BACK_SECTION uint32_t bbu_bcn_snr(void)
{
    union bcn_obv_6_u bcn_obv_6 = {.data = 0};

    bcn_obv_6.data = register_read((uint32_t)&BBU_RXTOP->bcn_obv_6.data);
    return bcn_obv_6.b.bcn_q;
}

CODE_BACK_SECTION void bbu_cfo_track_by_bcn(int16_t bcn_cfo)
{
    int32_t        cfo_by_ddc = 0;
    int32_t        new_ddc    = 0;
    union ddc_u    ddc        = {.data = 0};
    union tx_ddc_u tx_ddc     = {.data = 0};
    int32_t        freq_ddc;

    ddc.data   = register_read((uint32_t)&BBU_RXTOP->ddc);
    cfo_by_ddc = ddc.b.ddc_freq_ini; // Unit is 1/1e6*2^25 = 1/32 Hz

    // printf("ddc_freq_ini:%d\n", cfo_by_ddc);
    cfo_by_ddc = cfo_by_ddc > 0xffffff ? cfo_by_ddc - 0x2000000 : cfo_by_ddc;
    new_ddc    = cfo_by_ddc - ((bcn_cfo * 537) >> 4);
    if (new_ddc < 0) {
        new_ddc += 0x2000000;
    }

    if (!bbu_ctrl.dbg_ctrl.cfo_track_en) { // disable cfo track
        return;
    }
    ddc.b.ddc_freq_ini = new_ddc & 0x1ffffff;
    register_write((uint32_t)&BBU_RXTOP->ddc, ddc.data);

    // printf("cfo_by_ddc:%d,bcn_cfo:%d, new_ddc:0x%x\n", cfo_by_ddc, bcn_cfo, new_ddc);
    if (bbu_ctrl.tk8710_flag) {
        freq_ddc = bcn_cfo - bbu_ctrl.dbg_ctrl.tk8710_tx_cfo_ini;
        if (freq_ddc < 0) {
            tx_ddc.b.ddc_freq = (0x2000000 + freq_ddc);
        } else {
            tx_ddc.b.ddc_freq = freq_ddc;
        }
    } else {
        tx_ddc.data = 0; // register_read((uint32_t)&BBU_TXTOP->tx_ddc);
        if (bcn_cfo < 0) {
            tx_ddc.b.ddc_freq = (0x1ffffff + bcn_cfo);
        } else {
            tx_ddc.b.ddc_freq = bcn_cfo;
        }
    }

    register_write((uint32_t)&BBU_TXTOP->tx_ddc, tx_ddc.data);
}

CODE_BACK_SECTION uint32_t bbu_psk_snr(void)
{
    union rd_obv_0_u rd_obv_0 = {.data = 0};

    rd_obv_0.data = register_read((uint32_t)&BBU_RXTOP->rd_obv_0.data);
    return rd_obv_0.b.psk_snr;
}

CODE_BACK_SECTION uint32_t bbu_sync_max_pos(void)
{
    union sync_ob_u sync_ob = {.data = 0};

    sync_ob.data = register_read((uint32_t)&BBU_RXTOP->sync_ob.data);
    return sync_ob.b.sync_max_pos;
}

CODE_BACK_SECTION uint32_t bbu_q_max_val(void)
{
    union sync_obv_1_u sync_obv_1 = {.data = 0};

    sync_obv_1.data = register_read((uint32_t)&BBU_RXTOP->sync_obv_1.data);
    return sync_obv_1.b.max_val;
}

CODE_BACK_SECTION uint8_t bbu_crc_err(void)
{
    union rd_obv_0_u rd_obv_0 = {.data = 0};

    rd_obv_0.data = register_read((uint32_t)&BBU_RXTOP->rd_obv_0.data);
    return rd_obv_0.b.crc_err;
}

CODE_BACK_SECTION uint8_t bbu_bcn_syncon(void)
{
    union bcn_obv_3_u bcn_obv_3 = {.data = 0};

    bcn_obv_3.data = register_read((uint32_t)&BBU_RXTOP->bcn_obv_3.data);
    return bcn_obv_3.b.sync_on;
}

CODE_BACK_SECTION uint8_t bbu_sf(void)
{
    union rd_obv_0_u rd_obv_0 = {.data = 0};

    rd_obv_0.data = register_read((uint32_t)&BBU_RXTOP->rd_obv_0.data);
    return rd_obv_0.b.sf_bit;
}

CODE_BACK_SECTION uint32_t bbu_master_tim_cnt(void)
{
    union mac_mntr_0_u mac_mntr_0 = {.data = 0};
    mac_mntr_0.data               = register_read((uint32_t)&BBU_MAC->mac_mntr_0.data);
    return mac_mntr_0.b.mst_tim_cnt;
}

CODE_BACK_SECTION uint32_t bbu_slave_tim_cnt(void)
{
    union mac_mntr_1_u mac_mntr_1 = {.data = 0};
    mac_mntr_1.data               = register_read((uint32_t)&BBU_MAC->mac_mntr_1.data);
    return mac_mntr_1.b.slv_tim_cnt;
}

CODE_BACK_SECTION int log10_bitshift(uint32_t c)
{
    if (c <= 0)
        return -1;
    int msb_position = 0;

    // 找到最高有效位
    while (c > 1) {
        c >>= 1;
        msb_position++;
    }

    // 换底公式 log10(c) ≈ msb_position / log2(10)
    return (msb_position * 19728 * 10) >> 16; // 3.32192809489;
}

CODE_BACK_SECTION void bcn2_1_lbt(void)
{
    uint64_t                         LBTsumE  = 0;
    uint32_t                         BlockNum = 64;
    uint32_t __attribute__((unused)) SumEnergy_odd[64];
    uint32_t __attribute__((unused)) BlockMax[64];
    uint16_t                         BlockmaxIdxtmp[64];
    int16_t __attribute__((unused))  BlockmaxIdx[64];
    int16_t __attribute__((unused))  Fftlen;
    volatile union mac_config_6_u    mac_config_6 = {.data = 0};
    int16_t                          offset_lbt   = 0;

    switch (bbu_param.bcn_mode) {
        case 20: // lbt mode 1
            BlockNum   = 64;
            offset_lbt = 0 + 15;
            break;
        case 21: // lbt mode 2
            BlockNum   = 32;
            offset_lbt = 47 + 15;
            break;
        case 22: // lbt mode 3
            BlockNum   = 16;
            offset_lbt = 50 + 11;
            break;
        case 23: // lbt mode 4
            BlockNum   = 8;
            offset_lbt = 50 + 11;
            break;
        case 24: // lbt mode 5
            BlockNum   = 4;
            offset_lbt = 53 + 8;
            break;
        default:
            break;
    }

    mac_config_6.data          = register_read((uint32_t)&BBU_MAC->mac_config_6);
    mac_config_6.b.bcn_ram_sel = 1;
    register_write((uint32_t)&BBU_MAC->mac_config_6, mac_config_6.data);

    SumEnergy_odd[0] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd);
    for (int i = 0; i < BlockNum; i++) {
        SumEnergy_odd[i] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd);
    }

    mac_config_6.data          = register_read((uint32_t)&BBU_MAC->mac_config_6);
    mac_config_6.b.bcn_ram_sel = 2;
    register_write((uint32_t)&BBU_MAC->mac_config_6, mac_config_6.data);

    BlockMax[0] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd);
    for (int i = 0; i < BlockNum; i++) {
        BlockMax[i] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd.data);
    }

    mac_config_6.data          = register_read((uint32_t)&BBU_MAC->mac_config_6);
    mac_config_6.b.bcn_ram_sel = 3;
    register_write((uint32_t)&BBU_MAC->mac_config_6, mac_config_6.data);

    BlockmaxIdxtmp[0] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd);
    for (int i = 0; i < BlockNum; i++) {
        BlockmaxIdxtmp[i] = register_read((uint32_t)&BBU_MAC->bcn_ram_rd);
        if (BlockmaxIdxtmp[i] > 32767) {
            BlockmaxIdx[i] = BlockmaxIdxtmp[i] - 65536;
        } else {
            BlockmaxIdx[i] = BlockmaxIdxtmp[i];
        }
    }

    bbu_bcn_rssi_intr();
    //    printf("s = %d, e = %d\n", (int)bbu_param.bcn_lbt_s, (int)bbu_param.bcn_lbt_e);
    for (int ck0 = bbu_param.bcn_lbt_s; ck0 <= bbu_param.bcn_lbt_e; ck0++) {
        LBTsumE += BlockMax[ck0];
        //    	printf("BlockMax = %d, pos = %d\n", (int)BlockMax[ck0], (int)ck0);
    }

    lbt_bcn_rssi = 0 - bbu_ctrl.dbg_ctrl.rx_gain - (double)(bbu_ctrl.dbg_ctrl.dagc_gain) - 6.02 * bbu_ctrl.dbg_ctrl.bcn_shift - 84 + RSSI_OFFSET + offset_lbt; // - mode * 6; mode:0 ~ 4
    // printf("%ld, %d, %d\n", (uint32_t)LBTsumE, (int)log10_bitshift(LBTsumE), (int)log10(LBTsumE));
    // printf("lbt_bcn_rssi = %d\n", lbt_bcn_rssi);
    //  for (int i = 7; i >= 0; i--)
    //      tk_printf("%02x", (uint8_t)((LBTsumE >> 8 * i) & 0xFF));
    //  tk_printf("\r\n");
    //  tk_printf("rx_gain:%d\r\n", bbu_ctrl.dbg_ctrl.rx_gain);
    //  tk_printf("dagc_gain:%d\r\n", (bbu_ctrl.dbg_ctrl.dagc_gain >> 1));
    //  tk_printf("bcn_shift:%d\r\n", bbu_ctrl.dbg_ctrl.bcn_shift);
}

CODE_BACK_SECTION void bbu_ts_ctrl(enum ts_ctrl_e ts_dir)
{
    union mac_config_9_u mac_config_9 = {.data = 0};

    mac_config_9.data = register_read((uint32_t)&BBU_MAC->mac_config_9.data);

    if (ts_dir >= TS_CTRL_MAX) {
        tk_printf("%s param err:%d\r\n", __func__, ts_dir);
        return;
    }

    /* relay_mode[0]: ts in enable, relay_mode[1]: ts out enable */
    if (TS_CTRL_IN_EN == ts_dir) {     // TS slave
        mac_config_9.b.slv_ts_en  = 1; // for TX BCN side, slv_ts_en is for RX BCN side
        mac_config_9.b.relay_mode = 1;
    } else if (TS_CTRL_OUT_EN == ts_dir) { // TS master
        mac_config_9.b.relay_mode = 2;
    } else if (TS_CTRL_IN_DIS == ts_dir) {
        mac_config_9.b.relay_mode &= 0x2;
    } else if (TS_CTRL_OUT_DIS == ts_dir) {
        mac_config_9.b.relay_mode &= 0x1;
    }

    register_write((uint32_t)&BBU_MAC->mac_config_9.data, mac_config_9.data);
}

CODE_BACK_SECTION void bbu_cap_init(void)
{
    union mac_config_12_u mac_config_12 = {.data = 0};

    mac_config_12.data      = register_read((uint32_t)&BBU_MAC->mac_config_12);
    mac_config_12.b.cap_sel = 1;
    mac_config_12.b.pkt_len = 31;
    register_write((uint32_t)&BBU_MAC->mac_config_12, mac_config_12.data);
}

CODE_BACK_SECTION void bbu_hw_cap_tx_cfg(uint8_t en)
{
    union tx_bcn_5_u tx_bcn_5 = {.data = 0};

    tx_bcn_5.data      = register_read((uint32_t)&BBU_TXTOP->tx_bcn_5.data);
    tx_bcn_5.b.trx_sel = 1; // 0: cap rx, 1: cap tx

    if (en) {
        tx_bcn_5.b.tx_p2s_en = 1;
    } else {
        tx_bcn_5.b.tx_p2s_en = 0;
    }
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_5.data, tx_bcn_5.data);
}

CODE_BACK_SECTION void bbu_hw_cap_rx_cfg(uint8_t en)
{
    union tx_bcn_5_u tx_bcn_5 = {.data = 0};
    union rx_ctrl1_u rx_ctrl1 = {.data = 0};
    union dagc3_1_u  dagc3_1  = {.data = 0};
    union rx_demod_u rx_demod = {.data = 0};
    union acf_u      acf      = {.data = 0};

    tx_bcn_5.data      = register_read((uint32_t)&BBU_TXTOP->tx_bcn_5.data);
    tx_bcn_5.b.trx_sel = 0; // 0: cap rx, 1: cap tx
    register_write((uint32_t)&BBU_TXTOP->tx_bcn_5.data, tx_bcn_5.data);

    rx_ctrl1.data = register_read((uint32_t)&BBU_RXTOP->rx_ctrl1.data);
    dagc3_1.data  = register_read((uint32_t)&BBU_RXTOP->dagc3_1);
    rx_demod.data = register_read((uint32_t)&BBU_RXTOP->rx_demod);
    acf.data      = register_read((uint32_t)&BBU_RXTOP->acf.data);

    if (1 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        dagc3_1.b.p2s_cyc_len = 1;
        rx_ctrl1.b.cap_cfg    = 2;
    } else if (0 == en) {
        rx_ctrl1.b.cap_cfg &= ~(1 << 2);
        dagc3_1.b.p2s_cyc_len = 0;
        // rx_ctrl1.b.cap_cfg = 0;
        rx_ctrl1.b.cap_cfg = 1;
    } else if (2 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        dagc3_1.b.p2s_cyc_len = 1;
        rx_ctrl1.b.cap_cfg    = 3;
    } else if (3 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        dagc3_1.b.p2s_cyc_len = 1;
        rx_ctrl1.b.cap_cfg    = 4;
    } else if (7 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        dagc3_1.b.p2s_cyc_len = 2;
        rx_ctrl1.b.cap_cfg    = 0xb;
    } else if (4 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        if (acf.b.src_norm_inrate == 0x400000)
            dagc3_1.b.p2s_cyc_len = 3;
        else if (acf.b.src_norm_inrate == 0x200000)
            dagc3_1.b.p2s_cyc_len = 2;
        else if (acf.b.src_norm_inrate == 0x800000)
            dagc3_1.b.p2s_cyc_len = 4;
        else if (acf.b.src_norm_inrate == 0x280000)
            dagc3_1.b.p2s_cyc_len = 2;
        rx_ctrl1.b.cap_cfg = 5;
    } else if (5 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        if (rx_demod.b.fs == 0x0 || rx_demod.b.fs == 0x1)
            dagc3_1.b.p2s_cyc_len = 9;
        else if (rx_demod.b.fs == 0x2)
            dagc3_1.b.p2s_cyc_len = 8;
        else if (rx_demod.b.fs == 0x3)
            dagc3_1.b.p2s_cyc_len = 7;
        else if (rx_demod.b.fs == 0x4)
            dagc3_1.b.p2s_cyc_len = 6;
        else if (rx_demod.b.fs == 0x5)
            dagc3_1.b.p2s_cyc_len = 5;
        else if (rx_demod.b.fs == 0x6)
            dagc3_1.b.p2s_cyc_len = 4;
        else if (rx_demod.b.fs == 0x7)
            dagc3_1.b.p2s_cyc_len = 3;
        else if (rx_demod.b.fs == 0x8)
            dagc3_1.b.p2s_cyc_len = 2;
        rx_ctrl1.b.cap_cfg = 6;
    } else if (6 == en) {
        rx_ctrl1.b.cap_cfg |= (1 << 2);
        if (rx_demod.b.fs == 0x0)
            dagc3_1.b.p2s_cyc_len = 0xa;
        else if (rx_demod.b.fs == 0x1)
            dagc3_1.b.p2s_cyc_len = 9;
        else if (rx_demod.b.fs == 0x2)
            dagc3_1.b.p2s_cyc_len = 8;
        else if (rx_demod.b.fs == 0x3)
            dagc3_1.b.p2s_cyc_len = 7;
        else if (rx_demod.b.fs == 0x4)
            dagc3_1.b.p2s_cyc_len = 6;
        else if (rx_demod.b.fs == 0x5)
            dagc3_1.b.p2s_cyc_len = 5;
        else if (rx_demod.b.fs == 0x6)
            dagc3_1.b.p2s_cyc_len = 4;
        else if (rx_demod.b.fs == 0x7)
            dagc3_1.b.p2s_cyc_len = 3;
        else if (rx_demod.b.fs == 0x8)
            dagc3_1.b.p2s_cyc_len = 2;
        rx_ctrl1.b.cap_cfg = 7;
    } else if (8 == en) {
        dagc3_1.b.p2s_cyc_len = 5;
        rx_ctrl1.b.cap_cfg    = 0x8;
    }
    register_write((uint32_t)&BBU_RXTOP->dagc3_1, dagc3_1.data);
    register_write((uint32_t)&BBU_RXTOP->rx_ctrl1.data, rx_ctrl1.data);
    register_write((uint32_t)&BBU_RXTOP->rx_demod, rx_demod.data);
    register_write((uint32_t)&BBU_RXTOP->acf.data, acf.data);
}

CODE_BACK_SECTION uint16_t bbu_rf_gain_code(void)
{
    union rx_agc_mntr_0_u rx_agc_mntr_0 = {.data = 0};

    rx_agc_mntr_0.data = register_read((uint32_t)&BBU_RXAGC->rx_agc_mntr_0);

    return (rx_agc_mntr_0.b.rx_rf_gain_code & 0xFFFF);
}
