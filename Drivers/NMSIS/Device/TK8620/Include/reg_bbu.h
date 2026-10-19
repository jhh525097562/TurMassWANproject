#ifndef __REG_BBU__
#define __REG_BBU__

union rx_ctrl0_u {
    uint32_t data;
    struct {
        uint32_t rx_fe_test : 32;
    } b;
};

union rx_ctrl1_u {
    uint32_t data;
    struct {
        uint32_t rx_en      : 12;
        uint32_t cap_cfg    : 4;
        uint32_t gc_bypass  : 1;
        uint32_t reserved0  : 3;
        uint32_t afifo_rnco : 8;
        uint32_t afifo_wgap : 4;
    } b;
};

union rx_dfe0_u {
    uint32_t data;
    struct {
        uint32_t dfe_ddc_phase  : 25;
        uint32_t reserved0      : 3;
        uint32_t dfe_ddc_bypass : 1;
        uint32_t reserved1      : 3;
    } b;
};

union rx_dfe1_u {
    uint32_t data;
    struct {
        uint32_t rx_swap       : 1;
        uint32_t reserved0     : 3;
        uint32_t rx_negate     : 2;
        uint32_t reserved1     : 2;
        uint32_t rx_cfg        : 3;
        uint32_t reserved2     : 1;
        uint32_t rx_cmp_alpha  : 8;
        uint32_t rx_cmp_bypass : 1;
        uint32_t reserved3     : 3;
        uint32_t rx_sft        : 8;
    } b;
};

union rx_dfe2_u {
    uint32_t data;
    struct {
        uint32_t rx_agc_gain_q : 16;
        uint32_t rx_agc_gain_i : 16;
    } b;
};

union rx_format_u {
    uint32_t data;
    struct {
        uint32_t q_dc_offset  : 12;
        uint32_t i_dc_offset  : 12;
        uint32_t iq_tc_or_us  : 1;
        uint32_t iq_swap      : 1;
        uint32_t msb_lsb_swap : 1;
        uint32_t reserved0    : 1;
        uint32_t loop         : 1;
        uint32_t reserved1    : 3;
    } b;
};

union iqib_top_u {
    uint32_t data;
    struct {
        uint32_t iqib_set_b   : 12;
        uint32_t iqib_set_a   : 10;
        uint32_t iqib_set_val : 1;
        uint32_t iqib_bypass  : 1;
        uint32_t iqib_step_b  : 2;
        uint32_t iqib_step_a  : 2;
        uint32_t iqib_period  : 3;
        uint32_t iqib_hold    : 1;
    } b;
};

union dc_loop_0_u {
    uint32_t data;
    struct {
        uint32_t num_ct_14 : 8;
        uint32_t num_ct_6  : 8;
        uint32_t num_ct_2  : 8;
        uint32_t reserved0 : 8;
    } b;
};

union dc_loop_1_u {
    uint32_t data;
    struct {
        uint32_t num_ct_190 : 8;
        uint32_t num_ct_126 : 8;
        uint32_t num_ct_62  : 8;
        uint32_t num_ct_30  : 8;
    } b;
};

union cw_remove_0_u {
    uint32_t data;
    struct {
        uint32_t cw1_angle_base : 25;
        uint32_t reserved0      : 3;
        uint32_t cw1_bypass     : 1;
        uint32_t reserved1      : 3;
    } b;
};

union cw_remove_1_u {
    uint32_t data;
    struct {
        uint32_t cw2_cnt_max : 10;
        uint32_t reserved0   : 6;
        uint32_t cw1_cnt_max : 10;
        uint32_t reserved1   : 6;
    } b;
};

union cw_remove_2_u {
    uint32_t data;
    struct {
        uint32_t cw2_angle_base : 25;
        uint32_t reserved0      : 3;
        uint32_t cw2_bypass     : 1;
        uint32_t reserved1      : 3;
    } b;
};

union ddc_u {
    uint32_t data;
    struct {
        uint32_t ddc_freq_ini : 25;
        uint32_t reserved0    : 7;
    } b;
};

union acf_u {
    uint32_t data;
    struct {
        uint32_t src_norm_inrate : 24;
        uint32_t acf_cyc_num     : 4;
        uint32_t acf_bypass      : 1;
        uint32_t reserved0       : 3;
    } b;
};

union src_u {
    uint32_t data;
    struct {
        uint32_t src_init_phase    : 24;
        uint32_t src_phase_ini_val : 1;
        uint32_t reserved0         : 7;
    } b;
};

union rx_ds_flt_0_u {
    uint32_t data;
    struct {
        uint32_t rx_ds_next_interval_1 : 16;
        uint32_t rx_ds_next_interval_0 : 16;
    } b;
};

union rx_ds_flt_1_u {
    uint32_t data;
    struct {
        uint32_t rx_ds_next_interval_3 : 16;
        uint32_t rx_ds_next_interval_2 : 16;
    } b;
};

union rx_ds_flt_2_u {
    uint32_t data;
    struct {
        uint32_t rx_ds_next_interval_4 : 16;
        uint32_t ds_flt_bypass         : 6;
        uint32_t reserved0             : 2;
        uint32_t rx_match_bypass       : 1;
        uint32_t reserved1             : 3;
        uint32_t ds_sel                : 1;
        uint32_t reserved2             : 3;
    } b;
};

union dagc3_0_u {
    uint32_t data;
    struct {
        uint32_t dagc3_alpha   : 4;
        uint32_t dagc3_upd_thr : 24;
        uint32_t reserved0     : 4;
    } b;
};

union dagc3_1_u {
    uint32_t data;
    struct {
        uint32_t dagc3_manual_sft    : 4;
        uint32_t dagc3_manual_en     : 1;
        uint32_t reserved0           : 3;
        uint32_t dagc3_bypass        : 1;
        uint32_t reserved1           : 3;
        uint32_t src_norm_inrate_bcn : 4;
        uint32_t ds_flt_bypass_bcn   : 6;
        uint32_t reserved2           : 2;
        uint32_t p2s_cyc_len         : 4;
        uint32_t reserved3           : 4;
    } b;
};

union bcn_0_u {
    uint32_t data;
    struct {
        uint32_t osr       : 16;
        uint32_t bcn_mode  : 4;
        uint32_t work_mode : 2;
        uint32_t reserved0 : 2;
        uint32_t delay_out : 8;
    } b;
};

union bcn_2_u {
    uint32_t data;
    struct {
        uint32_t norm_paral   : 8;
        uint32_t bcn_bit_mode : 1;
        uint32_t reserved0    : 3;
        uint32_t wakeup_th    : 10;
        uint32_t reserved1    : 10;
    } b;
};

union bcn_3_u {
    uint32_t data;
    struct {
        uint32_t time_bin_diff_hi : 16;
        uint32_t time_bin_diff_lo : 16;
    } b;
};

union bcn_4_u {
    uint32_t data;
    struct {
        uint32_t freq_bin_diff_hi : 16;
        uint32_t freq_bin_diff_lo : 16;
    } b;
};

union bcn_5_u {
    uint32_t data;
    struct {
        uint32_t bin_diff_start : 16;
        uint32_t bin_diff_step  : 16;
    } b;
};

union bcn_6_u {
    uint32_t data;
    struct {
        uint32_t min_energy_diff : 8;
        uint32_t min_energy_hold : 8;
        uint32_t bcn_bit_mask    : 16;
    } b;
};

union bcn_7_u {
    uint32_t data;
    struct {
        uint32_t min_energy_1 : 28;
        uint32_t reserved0    : 4;
    } b;
};

union bcn_9_u {
    uint32_t data;
    struct {
        uint32_t min_energy_3 : 28;
        uint32_t reserved0    : 4;
    } b;
};

union bcn_10_u {
    uint32_t data;
    struct {
        uint32_t add_offset_en    : 1;
        uint32_t reserved0        : 3;
        uint32_t threshold        : 10;
        uint32_t reserved1        : 10;
        uint32_t energy_hold_step : 8;
    } b;
};

union bcn_11_u {
    uint32_t data;
    struct {
        uint32_t add_offset1 : 13;
        uint32_t reserved0   : 3;
        uint32_t add_offset0 : 13;
        uint32_t reserved1   : 3;
    } b;
};

union bcn_12_u {
    uint32_t data;
    struct {
        uint32_t add_offset3 : 13;
        uint32_t reserved0   : 3;
        uint32_t add_offset2 : 13;
        uint32_t reserved1   : 3;
    } b;
};

union bcn_13_u {
    uint32_t data;
    struct {
        uint32_t wakeup_freq_bin_lo : 16;
        uint32_t wakeup_freq_bin_hi : 16;
    } b;
};

union bcn_14_u {
    uint32_t data;
    struct {
        uint32_t wakeup_verify : 16;
        uint32_t max_scope     : 16;
    } b;
};

union dagc2_u {
    uint32_t data;
    struct {
        uint32_t dagc2_alpha       : 4;
        uint32_t dagc2_auto        : 5;
        uint32_t reserved0         : 3;
        uint32_t dagc2_manual_sft  : 4;
        uint32_t dagc2_manual_en   : 1;
        uint32_t reserved1         : 3;
        uint32_t dagc2_lpf_sft_max : 4;
        uint32_t dagc2_bypass      : 1;
        uint32_t reserved2         : 3;
        uint32_t stop_en           : 2;
        uint32_t reserved3         : 2;
    } b;
};

union rx_sync_0_u {
    uint32_t data;
    struct {
        uint32_t seg_num      : 8;
        uint32_t len_freqcomp : 3;
        uint32_t reserved0    : 1;
        uint32_t len_dsss     : 2;
        uint32_t drift_len    : 2;
        uint32_t toscope      : 3;
        uint32_t reserved1    : 1;
        uint32_t sym_num      : 9;
        uint32_t reserved2    : 3;
    } b;
};

union rx_sync_1_u {
    uint32_t data;
    struct {
        uint32_t freq_inter : 16;
        uint32_t freq_start : 16;
    } b;
};

union rx_sync_2_u {
    uint32_t data;
    struct {
        uint32_t drift_i : 16;
        uint32_t drift_s : 16;
    } b;
};

union rx_demod_u {
    uint32_t data;
    struct {
        uint32_t fdc_num   : 3;
        uint32_t reserved0 : 1;
        uint32_t fdc_delta : 13;
        uint32_t reserved1 : 3;
        uint32_t fs        : 4;
        uint32_t add_len   : 8;
    } b;
};

union sync_ob_u {
    uint32_t data;
    struct {
        uint32_t sync_phs     : 10;
        uint32_t reserved0    : 2;
        uint32_t sync_max_pos : 11;
        uint32_t reserved1    : 9;
    } b;
};

union adc_if_u {
    uint32_t data;
    struct {
        uint32_t adc_q     : 11;
        uint32_t reserved0 : 1;
        uint32_t adc_i     : 11;
        uint32_t reserved1 : 1;
        uint32_t adc_v     : 1;
        uint32_t reserved2 : 7;
    } b;
};

union afifo_tb_0_u {
    uint32_t data;
    struct {
        uint32_t afifo_dataq     : 11;
        uint32_t reserved0       : 1;
        uint32_t afifo_datai     : 11;
        uint32_t reserved1       : 1;
        uint32_t afifo_rvld      : 1;
        uint32_t tb_afifo_rempty : 1;
        uint32_t tb_afifo_wfull  : 1;
        uint32_t reserved2       : 5;
    } b;
};

union dig_format_tb_0_u {
    uint32_t data;
    struct {
        uint32_t rx_dig_format_dataq : 13;
        uint32_t reserved0           : 3;
        uint32_t rx_dig_format_datai : 13;
        uint32_t reserved1           : 2;
        uint32_t rx_dig_format_rvld  : 1;
    } b;
};

union iqib_top_r_u {
    uint32_t data;
    struct {
        uint32_t tb_iqib_est_b : 12;
        uint32_t tb_iqib_est_a : 10;
        uint32_t reserved0     : 10;
    } b;
};

union dcloop_tb_0_u {
    uint32_t data;
    struct {
        uint32_t dc_loop_rx_q_dco : 13;
        uint32_t reserved0        : 3;
        uint32_t dc_loop_rx_i_dco : 13;
        uint32_t reserved1        : 2;
        uint32_t dc_loop_rx_v_dco : 1;
    } b;
};

union dcloop_tb_1_u {
    uint32_t data;
    struct {
        uint32_t tb_dc_dloop_est80_q : 13;
        uint32_t reserved0           : 3;
        uint32_t tb_dc_dloop_est80_i : 13;
        uint32_t reserved1           : 2;
        uint32_t tb_dc_dloop_est80_v : 1;
    } b;
};

union cw1_tb_u {
    uint32_t data;
    struct {
        uint32_t cw2_data_out_i : 13;
        uint32_t reserved0      : 3;
        uint32_t cw1_data_out_i : 13;
        uint32_t reserved1      : 3;
    } b;
};

union bcn_obv_0_u {
    uint32_t data;
    struct {
        uint32_t sync_time_bin2 : 16;
        uint32_t sync_time_bin1 : 16;
    } b;
};

union bcn_obv_1_u {
    uint32_t data;
    struct {
        uint32_t sync_freq_bin2 : 16;
        uint32_t sync_freq_bin1 : 16;
    } b;
};

union bcn_obv_2_u {
    uint32_t data;
    struct {
        uint32_t sync_norm_energy1 : 10;
        uint32_t reserved0         : 2;
        uint32_t avg_qpsk          : 19;
        uint32_t reserved1         : 1;
    } b;
};

union bcn_obv_3_u {
    uint32_t data;
    struct {
        uint32_t sync_norm_energy2 : 10;
        uint32_t reserved0         : 2;
        uint32_t timing_offset     : 8;
        uint32_t sync_on           : 2;
        uint32_t reserved1         : 10;
    } b;
};

union bcn_obv_4_u {
    uint32_t data;
    struct {
        uint32_t sync_energy1 : 28;
        uint32_t reserved0    : 4;
    } b;
};

union bcn_obv_5_u {
    uint32_t data;
    struct {
        uint32_t sync_energy2 : 28;
        uint32_t reserved0    : 4;
    } b;
};

union bcn_obv_6_u {
    uint32_t data;
    struct {
        uint32_t bcn_q     : 10;
        uint32_t reserved0 : 2;
        uint32_t bcn_rssi  : 12;
        uint32_t reserved1 : 8;
    } b;
};

union bcn_obv_7_u {
    uint32_t data;
    struct {
        uint32_t freq_offset  : 16;
        uint32_t bcn_bits_out : 16;
    } b;
};

union rd_obv_0_u {
    uint32_t data;
    struct {
        uint32_t psk_snr   : 9;
        uint32_t reserved0 : 3;
        uint32_t fsk_snr   : 9;
        uint32_t reserved1 : 3;
        uint32_t crc_err   : 1;
        uint32_t demod_fsm : 3;
        uint32_t sf_bit    : 2;
        uint32_t reserved2 : 1;
        uint32_t pkt_done  : 1;
    } b;
};

union rd_obv_1_u {
    uint32_t data;
    struct {
        uint32_t rx_da : 32;
    } b;
};

union sync_obv_0_u {
    uint32_t data;
    struct {
        uint32_t avg_pow   : 15;
        uint32_t reserved0 : 1;
        uint32_t est_cfo   : 16;
    } b;
};

union sync_obv_1_u {
    uint32_t data;
    struct {
        uint32_t max_val       : 20;
        uint32_t dagc2_shift_l : 4;
        uint32_t dagc3_shift   : 4;
        uint32_t dagc2_shift   : 4;
    } b;
};

union rx_fd_comp_u {
    uint32_t data;
    struct {
        uint32_t fd_comp_l : 11;
        uint32_t reserved0 : 1;
        uint32_t drift_fs  : 10;
        uint32_t reserved1 : 10;
    } b;
};

typedef struct rx_top_s {
    volatile union rx_ctrl0_u        rx_ctrl0;        // 0x0
    volatile union rx_ctrl1_u        rx_ctrl1;        // 0x4
    volatile union rx_dfe0_u         rx_dfe0;         // 0x8
    volatile union rx_dfe1_u         rx_dfe1;         // 0xc
    volatile union rx_dfe2_u         rx_dfe2;         // 0x10
    volatile union rx_format_u       rx_format;       // 0x14
    volatile union iqib_top_u        iqib_top;        // 0x18
    volatile union dc_loop_0_u       dc_loop_0;       // 0x1c
    volatile union dc_loop_1_u       dc_loop_1;       // 0x20
    volatile union cw_remove_0_u     cw_remove_0;     // 0x24
    volatile union cw_remove_1_u     cw_remove_1;     // 0x28
    volatile union cw_remove_2_u     cw_remove_2;     // 0x2c
    volatile union ddc_u             ddc;             // 0x30
    volatile union acf_u             acf;             // 0x34
    volatile union src_u             src;             // 0x38
    volatile union rx_ds_flt_0_u     rx_ds_flt_0;     // 0x3c
    volatile union rx_ds_flt_1_u     rx_ds_flt_1;     // 0x40
    volatile union rx_ds_flt_2_u     rx_ds_flt_2;     // 0x44
    volatile union dagc3_0_u         dagc3_0;         // 0x48
    volatile union dagc3_1_u         dagc3_1;         // 0x4c
    volatile union bcn_0_u           bcn_0;           // 0x50
    volatile uint32_t                reserved0[1];    // 0x54
    volatile union bcn_2_u           bcn_2;           // 0x58
    volatile union bcn_3_u           bcn_3;           // 0x5c
    volatile union bcn_4_u           bcn_4;           // 0x60
    volatile union bcn_5_u           bcn_5;           // 0x64
    volatile union bcn_6_u           bcn_6;           // 0x68
    volatile union bcn_7_u           bcn_7;           // 0x6c
    volatile uint32_t                reserved1[1];    // 0x70
    volatile union bcn_9_u           bcn_9;           // 0x74
    volatile union bcn_10_u          bcn_10;          // 0x78
    volatile union bcn_11_u          bcn_11;          // 0x7c
    volatile union bcn_12_u          bcn_12;          // 0x80
    volatile union bcn_13_u          bcn_13;          // 0x84
    volatile union bcn_14_u          bcn_14;          // 0x88
    volatile union dagc2_u           dagc2;           // 0x8c
    volatile union rx_sync_0_u       rx_sync_0;       // 0x90
    volatile union rx_sync_1_u       rx_sync_1;       // 0x94
    volatile union rx_sync_2_u       rx_sync_2;       // 0x98
    volatile union rx_demod_u        rx_demod;        // 0x9c
    volatile uint32_t                reserved2[3];    // 0xa0
    volatile union sync_ob_u         sync_ob;         // 0xac
    volatile union adc_if_u          adc_if;          // 0xb0
    volatile union afifo_tb_0_u      afifo_tb_0;      // 0xb4
    volatile union dig_format_tb_0_u dig_format_tb_0; // 0xb8
    volatile union iqib_top_r_u      iqib_top_r;      // 0xbc
    volatile union dcloop_tb_0_u     dcloop_tb_0;     // 0xc0
    volatile union dcloop_tb_1_u     dcloop_tb_1;     // 0xc4
    volatile union cw1_tb_u          cw1_tb;          // 0xc8
    volatile union bcn_obv_0_u       bcn_obv_0;       // 0xcc
    volatile union bcn_obv_1_u       bcn_obv_1;       // 0xd0
    volatile union bcn_obv_2_u       bcn_obv_2;       // 0xd4
    volatile union bcn_obv_3_u       bcn_obv_3;       // 0xd8
    volatile union bcn_obv_4_u       bcn_obv_4;       // 0xdc
    volatile union bcn_obv_5_u       bcn_obv_5;       // 0xe0
    volatile union bcn_obv_6_u       bcn_obv_6;       // 0xe4
    volatile union bcn_obv_7_u       bcn_obv_7;       // 0xe8
    volatile union rd_obv_0_u        rd_obv_0;        // 0xec
    volatile union rd_obv_1_u        rd_obv_1;        // 0xf0
    volatile union sync_obv_0_u      sync_obv_0;      // 0xf4
    volatile union sync_obv_1_u      sync_obv_1;      // 0xf8
    volatile union rx_fd_comp_u      rx_fd_comp;      // 0xfc
} bbu_rxtop_module_t;

union rx_agc_config_0_u {
    uint32_t data;
    struct {
        uint32_t rx_timeout_thr : 20;
        uint32_t rfstable_thr   : 12;
    } b;
};

union rx_agc_config_1_u {
    uint32_t data;
    struct {
        uint32_t wait_af_sat_thr     : 8;
        uint32_t detwait_timeout_thr : 16;
        uint32_t sat_cnt_limit       : 3;
        uint32_t reserved0           : 5;
    } b;
};

union rx_agc_config_2_u {
    uint32_t data;
    struct {
        uint32_t fine_tgt_db      : 9;
        uint32_t reserved0        : 3;
        uint32_t powsat_tgt_db    : 9;
        uint32_t reserved1        : 3;
        uint32_t rx_to_en         : 1;
        uint32_t reserved2        : 3;
        uint32_t dwait2detgain_en : 1;
        uint32_t reserved3        : 3;
    } b;
};

union rx_agc_config_3_u {
    uint32_t data;
    struct {
        uint32_t demod_enb_fsm : 16;
        uint32_t dagc_tgt_db   : 9;
        uint32_t reserved0     : 7;
    } b;
};

union rx_agc_config_4_u {
    uint32_t data;
    struct {
        uint32_t dagc_min_db : 9;
        uint32_t reserved0   : 3;
        uint32_t dagc_max_db : 9;
        uint32_t reserved1   : 3;
        uint32_t pow_sat_en  : 2;
        uint32_t reserved2   : 6;
    } b;
};

union rx_agc_config_5_u {
    uint32_t data;
    struct {
        uint32_t gain_min_det_db : 10;
        uint32_t reserved0       : 2;
        uint32_t gain_hi_db      : 10;
        uint32_t reserved1       : 2;
        uint32_t pow_avglen1     : 4;
        uint32_t reserved2       : 4;
    } b;
};

union rx_agc_config_6_u {
    uint32_t data;
    struct {
        uint32_t pow_sat_thr_db  : 5;
        uint32_t reserved0       : 3;
        uint32_t pow_avglen      : 4;
        uint32_t pdet_hi_db      : 10;
        uint32_t reserved1       : 2;
        uint32_t max_gain_change : 1;
        uint32_t reserved2       : 3;
        uint32_t pdet_en         : 1;
        uint32_t reserved3       : 3;
    } b;
};

union rx_agc_config_7_u {
    uint32_t data;
    struct {
        uint32_t ramp_thr_db0    : 8;
        uint32_t reserved0       : 4;
        uint32_t ramp_interval1  : 4;
        uint32_t ramp_interval0  : 4;
        uint32_t ramp_avglen_old : 2;
        uint32_t reserved1       : 2;
        uint32_t ramp_avglen     : 4;
        uint32_t dagc_avglen     : 4;
    } b;
};

union rx_agc_config_8_u {
    uint32_t data;
    struct {
        uint32_t ramp_sigpow_thr_db0 : 8;
        uint32_t reserved0           : 4;
        uint32_t plate_thr_db        : 8;
        uint32_t plate_interval      : 3;
        uint32_t reserved1           : 9;
    } b;
};

union rx_agc_config_9_u {
    uint32_t data;
    struct {
        uint32_t rx_gain       : 16;
        uint32_t rx_set        : 1;
        uint32_t fix_gain_trig : 1;
        uint32_t rf_sel        : 1;
        uint32_t reserved0     : 1;
        uint32_t ramp_en       : 2;
        uint32_t reserved1     : 2;
        uint32_t pow_det_en    : 1;
        uint32_t reserved2     : 3;
        uint32_t ramp_det_thr0 : 4;
    } b;
};

union rx_agc_config_10_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_bias   : 4;
        uint32_t gain_if_en     : 1;
        uint32_t reserved0      : 3;
        uint32_t sync_time_thr  : 16;
        uint32_t no_sync_in     : 1;
        uint32_t reserved1      : 3;
        uint32_t sat2init_dgain : 1;
        uint32_t reserved2      : 3;
    } b;
};

union rx_agc_config_11_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table0 : 32;
    } b;
};

union rx_agc_config_12_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table1 : 32;
    } b;
};

union rx_agc_config_13_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table2 : 32;
    } b;
};

union rx_agc_config_14_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table3 : 32;
    } b;
};

union rx_agc_config_15_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table4 : 32;
    } b;
};

union rx_agc_config_16_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table5 : 32;
    } b;
};

union rx_agc_config_17_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table6 : 32;
    } b;
};

union rx_agc_config_18_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table7 : 32;
    } b;
};

union rx_agc_config_19_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table8 : 32;
    } b;
};

union rx_agc_config_20_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table9 : 32;
    } b;
};

union rx_agc_config_21_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table10 : 32;
    } b;
};

union rx_agc_config_22_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table11 : 32;
    } b;
};

union rx_agc_config_23_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table12 : 32;
    } b;
};

union rx_agc_config_24_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table13 : 32;
    } b;
};

union rx_agc_config_25_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table14 : 32;
    } b;
};

union rx_agc_config_26_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table15 : 32;
    } b;
};

union rx_agc_config_27_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table16 : 32;
    } b;
};

union rx_agc_config_28_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table17 : 32;
    } b;
};

union rx_agc_config_29_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table18 : 32;
    } b;
};

union rx_agc_config_30_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table19 : 32;
    } b;
};

union rx_agc_config_31_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table20 : 32;
    } b;
};

union rx_agc_config_32_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table21 : 32;
    } b;
};

union rx_agc_config_39_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table22 : 32;
    } b;
};

union rx_agc_config_40_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table23 : 32;
    } b;
};

union rx_agc_config_41_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table24 : 32;
    } b;
};

union rx_agc_config_42_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table25 : 32;
    } b;
};

union rx_agc_config_43_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table26 : 32;
    } b;
};

union rx_agc_config_44_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table27 : 32;
    } b;
};

union rx_agc_config_33_u {
    uint32_t data;
    struct {
        uint32_t dgain_value : 15;
        uint32_t reserved0   : 1;
        uint32_t fix_dgain   : 1;
        uint32_t reserved1   : 15;
    } b;
};

union rx_agc_config_34_u {
    uint32_t data;
    struct {
        uint32_t rampup_to    : 16;
        uint32_t sat_ramp_thr : 7;
        uint32_t reserved0    : 1;
        uint32_t sat_ramp_en  : 1;
        uint32_t reserved1    : 7;
    } b;
};

union rx_agc_config_35_u {
    uint32_t data;
    struct {
        uint32_t dagc_thr0      : 7;
        uint32_t reserved0      : 1;
        uint32_t dagc_thr1      : 7;
        uint32_t reserved1      : 1;
        uint32_t dagc_sft0      : 4;
        uint32_t dagc_sft1      : 4;
        uint32_t dagc_adj_in_we : 1;
        uint32_t reserved2      : 7;
    } b;
};

union rx_agc_config_36_u {
    uint32_t data;
    struct {
        uint32_t gain_m4bit_l   : 4;
        uint32_t gain_m4bit_h   : 4;
        uint32_t gain_power_thr : 8;
        uint32_t gain_m4bit_sel : 1;
        uint32_t reserved0      : 15;
    } b;
};

union rx_agc_config_37_u {
    uint32_t data;
    struct {
        uint32_t gain_adj_tim  : 17;
        uint32_t reserved0     : 3;
        uint32_t signal_det    : 1;
        uint32_t reserved1     : 3;
        uint32_t dgain_en      : 1;
        uint32_t reserved2     : 3;
        uint32_t agc_gc_bypass : 1;
        uint32_t reserved3     : 3;
    } b;
};

union rx_agc_config_38_u {
    uint32_t data;
    struct {
        uint32_t detwait_thr : 16;
        uint32_t cw_en_thr   : 10;
        uint32_t reserved0   : 6;
    } b;
};

union rx_agc_config_45_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table28 : 32;
    } b;
};

union rx_agc_config_46_u {
    uint32_t data;
    struct {
        uint32_t rx_gain_table29 : 32;
    } b;
};

union rx_agc_mntr_0_u {
    uint32_t data;
    struct {
        uint32_t r_rx_ic_gain    : 8;
        uint32_t rf_pdet         : 1;
        uint32_t reserved0       : 3;
        uint32_t agc_state       : 4;
        uint32_t rx_rf_gain_code : 16;
    } b;
};

union rx_agc_mntr_1_u {
    uint32_t data;
    struct {
        uint32_t r_rx_agc_gain_db1 : 8;
        uint32_t reserved0         : 4;
        uint32_t r_rx_agc_gain_db0 : 8;
        uint32_t r_agc_pow_db      : 9;
        uint32_t reserved1         : 3;
    } b;
};

union rx_agc_mntr_2_u {
    uint32_t data;
    struct {
        uint32_t r_rx_gain_code1   : 8;
        uint32_t r_rx_gain_code0   : 8;
        uint32_t r_rx_agc_gain_db3 : 8;
        uint32_t r_rx_agc_gain_db2 : 8;
    } b;
};

union rx_agc_mntr_3_u {
    uint32_t data;
    struct {
        uint32_t r_ant_db        : 8;
        uint32_t reserved0       : 4;
        uint32_t r_gain_cnt      : 3;
        uint32_t reserved1       : 1;
        uint32_t r_rx_gain_code3 : 8;
        uint32_t r_rx_gain_code2 : 8;
    } b;
};

union rx_agc_mntr_4_u {
    uint32_t data;
    struct {
        uint32_t rx_dagc_gain : 15;
        uint32_t reserved0    : 1;
        uint32_t ad_power     : 7;
        uint32_t reserved1    : 1;
        uint32_t dgain_db     : 7;
        uint32_t reserved2    : 1;
    } b;
};

union rx_agc_mntr_5_u {
    uint32_t data;
    struct {
        uint32_t inband_db       : 8;
        uint32_t r_inband_db     : 8;
        uint32_t rx_dagc_gain_db : 8;
        uint32_t r_rx_ic_gain    : 8;
    } b;
};

union rx_agc_mntr_6_u {
    uint32_t data;
    struct {
        uint32_t rx_rc_gain : 8;
        uint32_t reserved0  : 24;
    } b;
};

typedef struct rx_agc_s {
    volatile union rx_agc_config_0_u  rx_agc_config_0;  // 0x0
    volatile union rx_agc_config_1_u  rx_agc_config_1;  // 0x4
    volatile union rx_agc_config_2_u  rx_agc_config_2;  // 0x8
    volatile union rx_agc_config_3_u  rx_agc_config_3;  // 0xc
    volatile union rx_agc_config_4_u  rx_agc_config_4;  // 0x10
    volatile union rx_agc_config_5_u  rx_agc_config_5;  // 0x14
    volatile union rx_agc_config_6_u  rx_agc_config_6;  // 0x18
    volatile union rx_agc_config_7_u  rx_agc_config_7;  // 0x1c
    volatile union rx_agc_config_8_u  rx_agc_config_8;  // 0x20
    volatile union rx_agc_config_9_u  rx_agc_config_9;  // 0x24
    volatile union rx_agc_config_10_u rx_agc_config_10; // 0x28
    volatile union rx_agc_config_11_u rx_agc_config_11; // 0x2c
    volatile union rx_agc_config_12_u rx_agc_config_12; // 0x30
    volatile union rx_agc_config_13_u rx_agc_config_13; // 0x34
    volatile union rx_agc_config_14_u rx_agc_config_14; // 0x38
    volatile union rx_agc_config_15_u rx_agc_config_15; // 0x3c
    volatile union rx_agc_config_16_u rx_agc_config_16; // 0x40
    volatile union rx_agc_config_17_u rx_agc_config_17; // 0x44
    volatile union rx_agc_config_18_u rx_agc_config_18; // 0x48
    volatile union rx_agc_config_19_u rx_agc_config_19; // 0x4c
    volatile union rx_agc_config_20_u rx_agc_config_20; // 0x50
    volatile union rx_agc_config_21_u rx_agc_config_21; // 0x54
    volatile union rx_agc_config_22_u rx_agc_config_22; // 0x58
    volatile union rx_agc_config_23_u rx_agc_config_23; // 0x5c
    volatile union rx_agc_config_24_u rx_agc_config_24; // 0x60
    volatile union rx_agc_config_25_u rx_agc_config_25; // 0x64
    volatile union rx_agc_config_26_u rx_agc_config_26; // 0x68
    volatile union rx_agc_config_27_u rx_agc_config_27; // 0x6c
    volatile union rx_agc_config_28_u rx_agc_config_28; // 0x70
    volatile union rx_agc_config_29_u rx_agc_config_29; // 0x74
    volatile union rx_agc_config_30_u rx_agc_config_30; // 0x78
    volatile union rx_agc_config_31_u rx_agc_config_31; // 0x7c
    volatile union rx_agc_config_32_u rx_agc_config_32; // 0x80
    volatile union rx_agc_config_39_u rx_agc_config_39; // 0x84
    volatile union rx_agc_config_40_u rx_agc_config_40; // 0x88
    volatile union rx_agc_config_41_u rx_agc_config_41; // 0x8c
    volatile union rx_agc_config_42_u rx_agc_config_42; // 0x90
    volatile union rx_agc_config_43_u rx_agc_config_43; // 0x94
    volatile union rx_agc_config_44_u rx_agc_config_44; // 0x98
    volatile union rx_agc_config_33_u rx_agc_config_33; // 0x9c
    volatile union rx_agc_config_34_u rx_agc_config_34; // 0xa0
    volatile union rx_agc_config_35_u rx_agc_config_35; // 0xa4
    volatile union rx_agc_config_36_u rx_agc_config_36; // 0xa8
    volatile union rx_agc_config_37_u rx_agc_config_37; // 0xac
    volatile union rx_agc_config_38_u rx_agc_config_38; // 0xb0
    volatile union rx_agc_config_45_u rx_agc_config_45; // 0xb4
    volatile union rx_agc_config_46_u rx_agc_config_46; // 0xb8
    volatile uint32_t                 reserved0[3];     // 0xbc
    volatile union rx_agc_mntr_0_u    rx_agc_mntr_0;    // 0xc8
    volatile union rx_agc_mntr_1_u    rx_agc_mntr_1;    // 0xcc
    volatile union rx_agc_mntr_2_u    rx_agc_mntr_2;    // 0xd0
    volatile union rx_agc_mntr_3_u    rx_agc_mntr_3;    // 0xd4
    volatile union rx_agc_mntr_4_u    rx_agc_mntr_4;    // 0xd8
    volatile union rx_agc_mntr_5_u    rx_agc_mntr_5;    // 0xdc
    volatile union rx_agc_mntr_6_u    rx_agc_mntr_6;    // 0xe0
} bbu_rxagc_module_t;

union tx_config_0_u {
    uint32_t data;
    struct {
        uint32_t crc_en      : 1;
        uint32_t reserved0   : 3;
        uint32_t len_infobit : 10;
        uint32_t reserved1   : 2;
        uint32_t gc_bypass   : 1;
        uint32_t reserved2   : 15;
    } b;
};

union tx_config_1_u {
    uint32_t data;
    struct {
        uint32_t lensymphase : 10;
        uint32_t reserved0   : 2;
        uint32_t symnum_data : 9; // implement in RTL code, just ignore in fw
        uint32_t reserved1   : 11;
    } b;
};

union tx_config_2_u {
    uint32_t data;
    struct {
        uint32_t dsss_num    : 4;
        uint32_t trans_ratio : 3;
        uint32_t reserved0   : 1;
        uint32_t block_num   : 8;
        uint32_t reserved1   : 16;
    } b;
};

union tx_config_3_u {
    uint32_t data;
    struct {
        uint32_t reserved0  : 4;
        uint32_t data_len_i : 10;
        uint32_t reserved1  : 2;
        uint32_t tone_freq  : 11;
        uint32_t reserved2  : 1;
        uint32_t tone_en    : 1;
        uint32_t rep_time   : 2;
        uint32_t reserved3  : 1;
    } b;
};

union tx_config_4_u {
    uint32_t data;
    struct {
        uint32_t times     : 4;
        uint32_t times_bcn : 4;
        uint32_t agc_len   : 17;
        uint32_t reserved0 : 7;
    } b;
};

union tx_config_5_u {
    uint32_t data;
    struct {
        uint32_t fref_mode    : 1;
        uint32_t reserved0    : 3;
        uint32_t model        : 1;
        uint32_t reserved1    : 3;
        uint32_t dither_shift : 3;
        uint32_t reserved2    : 1;
        uint32_t tx_data      : 8;
        uint32_t reserved3    : 12;
    } b;
};

union tx_config_6_u {
    uint32_t data;
    struct {
        uint32_t sdm_en      : 1;
        uint32_t reserved0   : 3;
        uint32_t tx_data_sel : 1;
        uint32_t reserved1   : 3;
        uint32_t tx_twos     : 1;
        uint32_t reserved2   : 3;
        uint32_t nint        : 8;
        uint32_t reserved3   : 12;
    } b;
};

union tx_config_7_u {
    uint32_t data;
    struct {
        uint32_t dither_en    : 1;
        uint32_t reserved0    : 3;
        uint32_t mode_en      : 1;
        uint32_t reserved1    : 3;
        uint32_t tx_data_gain : 8;
        uint32_t reserved2    : 16;
    } b;
};

union tx_config_8_u {
    uint32_t data;
    struct {
        uint32_t delay     : 9;
        uint32_t reserved0 : 23;
    } b;
};

union tx_config_9_u {
    uint32_t data;
    struct {
        uint32_t sdm_frac  : 25;
        uint32_t reserved0 : 7;
    } b;
};

union tx_bcn_0_u {
    uint32_t data;
    struct {
        uint32_t bcn_bits_mode : 1;
        uint32_t reserved0     : 3;
        uint32_t bcn_bits      : 8;
        uint32_t add_offseten  : 1;
        uint32_t reserved1     : 3;
        uint32_t work_mode     : 2;
        uint32_t reserved2     : 2;
        uint32_t bcn_mode      : 4;
        uint32_t reserved3     : 8;
    } b;
};

union tx_bcn_1_u {
    uint32_t data;
    struct {
        uint32_t bin_diff_start : 16;
        uint32_t bin_diff_step  : 16;
    } b;
};

union tx_bcn_2_u {
    uint32_t data;
    struct {
        uint32_t add_offset1 : 13;
        uint32_t reserved0   : 3;
        uint32_t add_offset0 : 13;
        uint32_t reserved1   : 3;
    } b;
};

union tx_bcn_3_u {
    uint32_t data;
    struct {
        uint32_t add_offset3 : 13;
        uint32_t reserved0   : 3;
        uint32_t add_offset2 : 13;
        uint32_t reserved1   : 3;
    } b;
};

union tx_bcn_4_u {
    uint32_t data;
    struct {
        uint32_t freq_bin_diff : 16;
        uint32_t time_bin_diff : 16;
    } b;
};

union tx_bcn_5_u {
    uint32_t data;
    struct {
        uint32_t wakeup_freq_bin_offset : 16;
        uint32_t tx_p2s_en              : 1;
        uint32_t reserved0              : 3;
        uint32_t trx_sel                : 1;
        uint32_t reserved1              : 3;
        uint32_t bcn_tx_conti           : 1;
        uint32_t reserved2              : 7;
    } b;
};

union trx_bcn_share_0_u {
    uint32_t data;
    struct {
        uint32_t bcn_sh_clr : 1;
        uint32_t reserved0  : 31;
    } b;
};

union trx_bcn_share_1_u {
    uint32_t data;
    struct {
        uint32_t bcn_sh_d : 32;
    } b;
};

union tx_ddc_u {
    uint32_t data;
    struct {
        uint32_t ddc_freq  : 25;
        uint32_t reserved0 : 7;
    } b;
};

union tx_bcn_6_u {
    uint32_t data;
    struct {
        uint32_t bcn_agc_len : 16;
        uint32_t wakeup_rep  : 8;
        uint32_t reserved0   : 8;
    } b;
};

union tx_ob_0_u {
    uint32_t data;
    struct {
        uint32_t data_mod  : 10;
        uint32_t reserved0 : 22;
    } b;
};

union tx_ob_1_u {
    uint32_t data;
    struct {
        uint32_t phase_diff : 25;
        uint32_t reserved0  : 7;
    } b;
};

typedef struct tx_top_s {
    volatile union tx_config_0_u     tx_config_0;     // 0x0
    volatile union tx_config_1_u     tx_config_1;     // 0x4
    volatile union tx_config_2_u     tx_config_2;     // 0x8
    volatile union tx_config_3_u     tx_config_3;     // 0xc
    volatile union tx_config_4_u     tx_config_4;     // 0x10
    volatile union tx_config_5_u     tx_config_5;     // 0x14
    volatile union tx_config_6_u     tx_config_6;     // 0x18
    volatile union tx_config_7_u     tx_config_7;     // 0x1c
    volatile union tx_config_8_u     tx_config_8;     // 0x20
    volatile uint32_t                reserved0[3];    // 0x24
    volatile union tx_config_9_u     tx_config_9;     // 0x30
    volatile union tx_bcn_0_u        tx_bcn_0;        // 0x34
    volatile union tx_bcn_1_u        tx_bcn_1;        // 0x38
    volatile union tx_bcn_2_u        tx_bcn_2;        // 0x3c
    volatile union tx_bcn_3_u        tx_bcn_3;        // 0x40
    volatile union tx_bcn_4_u        tx_bcn_4;        // 0x44
    volatile union tx_bcn_5_u        tx_bcn_5;        // 0x48
    volatile union trx_bcn_share_0_u trx_bcn_share_0; // 0x4c
    volatile union trx_bcn_share_1_u trx_bcn_share_1; // 0x50
    volatile union tx_ddc_u          tx_ddc;          // 0x54
    volatile uint32_t                reserved1[10];   // 0x58
    volatile union tx_bcn_6_u        tx_bcn_6;        // 0x80
    volatile union tx_ob_0_u         tx_ob_0;         // 0x84
    volatile union tx_ob_1_u         tx_ob_1;         // 0x88
} bbu_txtop_module_t;

union mac_config_0_u {
    uint32_t data;
    struct {
        uint32_t mac_test : 32;
    } b;
};

union mac_config_1_u {
    uint32_t data;
    struct {
        uint32_t tb_wgap      : 3;
        uint32_t reserved0    : 1;
        uint32_t tb_nco       : 8;
        uint32_t tb_sel       : 8;
        uint32_t tb_en        : 1;
        uint32_t reserved1    : 3;
        uint32_t tb_width_sel : 1;
        uint32_t reserved2    : 3;
        uint32_t tb_trig      : 1;
        uint32_t reserved3    : 3;
    } b;
};

union mac_config_2_u {
    uint32_t data;
    struct {
        uint32_t header_intr_clr  : 1;
        uint32_t pktbcn_intr_clr  : 1;
        uint32_t rxbuf0_intr_clr  : 1;
        uint32_t rxbuf1_intr_clr  : 1;
        uint32_t txbuf0_intr_clr  : 1;
        uint32_t txbuf1_intr_clr  : 1;
        uint32_t period_intr_clr  : 1;
        uint32_t ts_intr_clr      : 1;
        uint32_t reserved0        : 8;
        uint32_t header_intr_mask : 1;
        uint32_t pktbcn_intr_mask : 1;
        uint32_t rxbuf0_intr_mask : 1;
        uint32_t rxbuf1_intr_mask : 1;
        uint32_t txbuf0_intr_mask : 1;
        uint32_t txbuf1_intr_mask : 1;
        uint32_t period_intr_mask : 1;
        uint32_t ts_intr_mask     : 1;
        uint32_t reserved1        : 8;
    } b;
};

union mac_config_3_u {
    uint32_t data;
    struct {
        uint32_t rx_mode    : 2;
        uint32_t reserved0  : 2;
        uint32_t tx_mode    : 2;
        uint32_t reserved1  : 2;
        uint32_t slave_mode : 1;
        uint32_t reserved2  : 23;
    } b;
};

union mac_config_4_u {
    uint32_t data;
    struct {
        uint32_t interval_len : 20;
        uint32_t rxbuf_wr_en  : 1;
        uint32_t reserved0    : 11;
    } b;
};

union mac_config_5_u {
    uint32_t data;
    struct {
        uint32_t data_len  : 28;
        uint32_t reserved0 : 4;
    } b;
};

union mac_config_6_u {
    uint32_t data;
    struct {
        uint32_t rx_pre_sym  : 16;
        uint32_t tim_rec     : 8;
        uint32_t bcn_ram_sel : 2;
        uint32_t reserved0   : 6;
    } b;
};

union mac_config_7_u {
    uint32_t data;
    struct {
        uint32_t tx_delay  : 24;
        uint32_t wakeup_en : 1;
        uint32_t reserved0 : 7;
    } b;
};

union mac_config_8_u {
    uint32_t data;
    struct {
        uint32_t demod_delay : 20;
        uint32_t reserved0   : 12;
    } b;
};

union mac_config_9_u {
    uint32_t data;
    struct {
        uint32_t tim_adj_en : 1;
        uint32_t reserved0  : 3;
        uint32_t relay_mode : 2;
        uint32_t reserved1  : 2;
        uint32_t slv_ts_en  : 1;
        uint32_t reserved2  : 3;
        uint32_t mst_ts_en  : 1;
        uint32_t reserved3  : 3;
        uint32_t ts_st_num  : 16;
    } b;
};

union bcn_ram_rd_u {
    uint32_t data;
    struct {
        uint32_t bcn_ram_q : 32;
    } b;
};

union mac_config_11_u {
    uint32_t data;
    struct {
        uint32_t set_cnt    : 29;
        uint32_t reserved0  : 2;
        uint32_t set_cnt_en : 1;
    } b;
};

union mac_config_12_u {
    uint32_t data;
    struct {
        uint32_t pkt_len     : 7;
        uint32_t reserved0   : 1;
        uint32_t cap_sel     : 3;
        uint32_t reserved1   : 1;
        uint32_t head_offset : 12;
        uint32_t trx_inv     : 1;
        uint32_t reserved2   : 3;
        uint32_t tx_end_en   : 1;
        uint32_t reserved3   : 3;
    } b;
};

union mac_config_13_u {
    uint32_t data;
    struct {
        uint32_t bcn_offset : 28;
        uint32_t bcn_osr    : 3;
        uint32_t reserved0  : 1;
    } b;
};

union mac_config_14_u {
    uint32_t data;
    struct {
        uint32_t period_intr_len : 24;
        uint32_t fs_Mhz          : 8;
    } b;
};

union mac_mntr_0_u {
    uint32_t data;
    struct {
        uint32_t mst_tim_cnt : 29;
        uint32_t reserved0   : 3;
    } b;
};

union mac_mntr_1_u {
    uint32_t data;
    struct {
        uint32_t slv_tim_cnt : 29;
        uint32_t reserved0   : 3;
    } b;
};

union mac_mntr_2_u {
    uint32_t data;
    struct {
        uint32_t trx_num : 32;
    } b;
};

union mac_mntr_3_u {
    uint32_t data;
    struct {
        uint32_t inrrpt_type : 8;
        uint32_t reserved0   : 24;
    } b;
};

union mac_mntr_4_u {
    uint32_t data;
    struct {
        uint32_t bcn_time_offset_l : 8;
        uint32_t scan_done         : 1;
        uint32_t reserved0         : 23;
    } b;
};

union mac_mntr_5_u {
    uint32_t data;
    struct {
        uint32_t dem_suc : 8;
        uint32_t dem_cnt : 8;
        uint32_t bcn_suc : 8;
        uint32_t bcn_cnt : 8;
    } b;
};

union spi_config_0_u {
    uint32_t data;
    struct {
        uint32_t spi_cfg : 32;
    } b;
};

union spi_config_1_u {
    uint32_t data;
    struct {
        uint32_t spi_data : 32;
    } b;
};

union spi_config_2_u {
    uint32_t data;
    struct {
        uint32_t sw_access : 1;
        uint32_t reserved0 : 3;
        uint32_t spi_wr    : 1;
        uint32_t reserved1 : 27;
    } b;
};

union spi_config_3_u {
    uint32_t data;
    struct {
        uint32_t rfgain_addr : 8;
        uint32_t reserved0   : 24;
    } b;
};

union spi_mntr_0_u {
    uint32_t data;
    struct {
        uint32_t spi_active : 1;
        uint32_t reserved0  : 31;
    } b;
};

union spi_mntr_1_u {
    uint32_t data;
    struct {
        uint32_t spi_rd_data : 31;
        uint32_t reserved0   : 1;
    } b;
};

typedef struct mac_top_s {
    volatile union mac_config_0_u  mac_config_0;  // 0x0
    volatile union mac_config_1_u  mac_config_1;  // 0x4
    volatile union mac_config_2_u  mac_config_2;  // 0x8
    volatile union mac_config_3_u  mac_config_3;  // 0xc
    volatile union mac_config_4_u  mac_config_4;  // 0x10
    volatile union mac_config_5_u  mac_config_5;  // 0x14
    volatile union mac_config_6_u  mac_config_6;  // 0x18
    volatile union mac_config_7_u  mac_config_7;  // 0x1c
    volatile union mac_config_8_u  mac_config_8;  // 0x20
    volatile union mac_config_9_u  mac_config_9;  // 0x24
    volatile union bcn_ram_rd_u    bcn_ram_rd;    // 0x28
    volatile union mac_config_11_u mac_config_11; // 0x2c
    volatile union mac_config_12_u mac_config_12; // 0x30
    volatile union mac_config_13_u mac_config_13; // 0x34
    volatile union mac_config_14_u mac_config_14; // 0x38
    volatile uint32_t              reserved0[1];  // 0x3c
    volatile union spi_config_0_u  spi_config_0;  // 0x40
    volatile union spi_config_1_u  spi_config_1;  // 0x44
    volatile union spi_config_2_u  spi_config_2;  // 0x48
    volatile union spi_config_3_u  spi_config_3;  // 0x4c
    volatile union mac_mntr_0_u    mac_mntr_0;    // 0x50
    volatile union mac_mntr_1_u    mac_mntr_1;    // 0x54
    volatile union mac_mntr_2_u    mac_mntr_2;    // 0x58
    volatile union mac_mntr_3_u    mac_mntr_3;    // 0x5c
    volatile union mac_mntr_4_u    mac_mntr_4;    // 0x60
    volatile union mac_mntr_5_u    mac_mntr_5;    // 0x64
    volatile uint32_t              reserved1[2];  // 0x68
    volatile union spi_mntr_0_u    spi_mntr_0;    // 0x70
    volatile union spi_mntr_1_u    spi_mntr_1;    // 0x74
} bbu_mac_module_t;

#endif
