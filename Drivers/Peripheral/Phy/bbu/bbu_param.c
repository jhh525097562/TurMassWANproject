#include "bbu_param.h"
#include "tk8620_soc.h"
// #include "tk_printf.h"

immutable_data_param_t immutable_data_param[MAX_DATAMODE_NUM] = {
    [0]  = {.max_bytes_per_pkt = 12, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 3, .times = 10, .cr = 50, .fs = 0, .fdc_num = 3, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 65512, .drift_i = 16,  .freq_inter = 64,    .freq_start = 65408, .fdc_delta = 1,   .src_norm_inrate = 0x800000},
    [1]  = {.max_bytes_per_pkt = 12, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 3, .times = 9,  .cr = 50, .fs = 1, .fdc_num = 3, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 2, .lensymphase = 256, .drift_s = 65488, .drift_i = 32,  .freq_inter = 16,    .freq_start = 65416, .fdc_delta = 2,   .src_norm_inrate = 0x400000},
    [2]  = {.max_bytes_per_pkt = 12, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 3, .times = 8,  .cr = 50, .fs = 2, .fdc_num = 3, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 2, .lensymphase = 256, .drift_s = 65416, .drift_i = 80,  .freq_inter = 40,    .freq_start = 65236, .fdc_delta = 6,   .src_norm_inrate = 0x200000},
    [3]  = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 2, .times = 8,  .cr = 50, .fs = 2, .fdc_num = 0, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 80,    .freq_start = 64296, .fdc_delta = 0,   .src_norm_inrate = 0x200000},
    [4]  = {.max_bytes_per_pkt = 54, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 1, .times = 8,  .cr = 50, .fs = 2, .fdc_num = 0, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 160,   .freq_start = 60496, .fdc_delta = 0,   .src_norm_inrate = 0x200000},
    [5]  = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 8,  .cr = 50, .fs = 2, .fdc_num = 0, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 320,   .freq_start = 55456, .fdc_delta = 0,   .src_norm_inrate = 0x200000},
    [6]  = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 50, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x100000},
    [7]  = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 6,  .cr = 50, .fs = 4, .fdc_num = 0, .ds_flt_bypass = 0x20, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 1280,  .freq_start = 55936, .fdc_delta = 0,   .src_norm_inrate = 0x100000},
    [8]  = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 5,  .cr = 50, .fs = 5, .fdc_num = 0, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 2560,  .freq_start = 56576, .fdc_delta = 0,   .src_norm_inrate = 0x100000},
    [9]  = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 4,  .cr = 50, .fs = 6, .fdc_num = 0, .ds_flt_bypass = 0x38, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 4480,  .freq_start = 58816, .fdc_delta = 0,   .src_norm_inrate = 0x100000},
    [10] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 3,  .cr = 50, .fs = 7, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 9280,  .freq_start = 60896, .fdc_delta = 0,   .src_norm_inrate = 0x400000},
    [11] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 2,  .cr = 50, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 0,     .freq_start = 0,     .fdc_delta = 0,   .src_norm_inrate = 0x200000},
    [12] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 8,  .cr = 75, .fs = 2, .fdc_num = 2, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 320,   .freq_start = 55456, .fdc_delta = 300, .src_norm_inrate = 0x200000},
    [13] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 75, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x400000},
    [14] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 6,  .cr = 75, .fs = 4, .fdc_num = 0, .ds_flt_bypass = 0x38, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 1280,  .freq_start = 55936, .fdc_delta = 0,   .src_norm_inrate = 0x400000},
    [15] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 5,  .cr = 75, .fs = 5, .fdc_num = 0, .ds_flt_bypass = 0x3c, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 2560,  .freq_start = 56376, .fdc_delta = 0,   .src_norm_inrate = 0x400000},
    [16] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 4,  .cr = 75, .fs = 6, .fdc_num = 0, .ds_flt_bypass = 0x38, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 5120,  .freq_start = 57856, .fdc_delta = 0,   .src_norm_inrate = 0x100000},
    [17] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 3,  .cr = 75, .fs = 7, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 10240, .freq_start = 60416, .fdc_delta = 0,   .src_norm_inrate = 0x400000},
    [18] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 2,  .cr = 75, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 0,     .freq_start = 0,     .fdc_delta = 0,   .src_norm_inrate = 0x200000},
    [19] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 75, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x20, .acf_bypass = 0, .drift_len = 0, .lensymphase = 320, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x280000},
    [20] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 75, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x400000},
    [21] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 75, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x20, .acf_bypass = 0, .drift_len = 0, .lensymphase = 320, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x280000},
    [22] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 7,  .cr = 75, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 640,   .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x400000},
    [23] = {.max_bytes_per_pkt = 2,  .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 1,   .dsss_num = 2, .times = 8,  .cr = 50, .fs = 2, .fdc_num = 3, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 1, .lensymphase = 256, .drift_s = 65296, .drift_i = 480, .freq_inter = 80,    .freq_start = 64296, .fdc_delta = 16,  .src_norm_inrate = 0x200000},
    [24] = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 1,  .cr = 75, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 1, .drift_len = 0, .lensymphase = 256, .drift_s = 0,     .drift_i = 0,   .freq_inter = 0,     .freq_start = 0,     .fdc_delta = 0,   .src_norm_inrate = 0x100000},
};

revisable_data_param_t revisable_data_param[MAX_DATAMODE_NUM] = {
    [0]  = {.mode = 0,  .toscope = 0, .len_freqcomp = 5, .txdata_agclen = 16384, .data_hwdelay = 130000, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 4052 },
    [1]  = {.mode = 1,  .toscope = 1, .len_freqcomp = 4, .txdata_agclen = 8192,  .data_hwdelay = 130000, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 3402 },
    [2]  = {.mode = 2,  .toscope = 2, .len_freqcomp = 4, .txdata_agclen = 5120,  .data_hwdelay = 125070, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1348 },
    [3]  = {.mode = 3,  .toscope = 2, .len_freqcomp = 5, .txdata_agclen = 5120,  .data_hwdelay = 39290,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1752 },
    [4]  = {.mode = 4,  .toscope = 2, .len_freqcomp = 6, .txdata_agclen = 5120,  .data_hwdelay = 36324,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1330 },
    [5]  = {.mode = 5,  .toscope = 2, .len_freqcomp = 6, .txdata_agclen = 5120,  .data_hwdelay = 21492,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1330 },
    [6]  = {.mode = 6,  .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 3072,  .data_hwdelay = 19728,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -336 },
    [7]  = {.mode = 7,  .toscope = 3, .len_freqcomp = 4, .txdata_agclen = 3072,  .data_hwdelay = 12000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -138 },
    [8]  = {.mode = 8,  .toscope = 3, .len_freqcomp = 3, .txdata_agclen = 2560,  .data_hwdelay = 5600,   .data_swdelay = 0, .data_intv = 1024, .demod_dly = -66  },
    [9]  = {.mode = 9,  .toscope = 3, .len_freqcomp = 2, .txdata_agclen = 1536,  .data_hwdelay = 2800,   .data_swdelay = 0, .data_intv = 1024, .demod_dly = -20  },
    [10] = {.mode = 10, .toscope = 3, .len_freqcomp = 1, .txdata_agclen = 1024,  .data_hwdelay = 1400,   .data_swdelay = 0, .data_intv = 1024, .demod_dly = -42  },
    [11] = {.mode = 11, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 512,   .data_hwdelay = 800,    .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0    },
    [12] = {.mode = 12, .toscope = 2, .len_freqcomp = 6, .txdata_agclen = 5120,  .data_hwdelay = 25000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1152 },
    [13] = {.mode = 13, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 3072,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -448 },
    [14] = {.mode = 14, .toscope = 3, .len_freqcomp = 4, .txdata_agclen = 3072,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -1250},
    [15] = {.mode = 15, .toscope = 4, .len_freqcomp = 3, .txdata_agclen = 2560,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -1600},
    [16] = {.mode = 16, .toscope = 4, .len_freqcomp = 2, .txdata_agclen = 1536,  .data_hwdelay = 10000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -600 },
    [17] = {.mode = 17, .toscope = 4, .len_freqcomp = 1, .txdata_agclen = 1536,  .data_hwdelay = 4000,   .data_swdelay = 0, .data_intv = 1024, .demod_dly = -350 },
    [18] = {.mode = 18, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 512,   .data_hwdelay = 800,    .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0    },
    [19] = {.mode = 19, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 1536,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -648 },
    [20] = {.mode = 20, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 3072,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -398 },
    [21] = {.mode = 21, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 1536,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -498 },
    [22] = {.mode = 22, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 3072,  .data_hwdelay = 20000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = -498 },
    [23] = {.mode = 23, .toscope = 2, .len_freqcomp = 5, .txdata_agclen = 5120,  .data_hwdelay = 65000,  .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1252 },
    [24] = {.mode = 24, .toscope = 4, .len_freqcomp = 0, .txdata_agclen = 512,   .data_hwdelay = 1200,   .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0    },
};

const immutable_bcn_param_t immutable_bcn_param[MAX_P2P_BCN_MODE] = {
    /* bcn mode for p2p */
    [0]  = {.bcn_body = 2105344},
    [1]  = {.bcn_body = 1052672},
    [2]  = {.bcn_body = 535425},
    [3]  = {.bcn_body = 263168},
    [4]  = {.bcn_body = 131584},
    [5]  = {.bcn_body = 65792},
    [6]  = {.bcn_body = 33261},
    [7]  = {.bcn_body = 16449},
    [8]  = {.bcn_body = 8225},
    [9]  = {.bcn_body = 4129},
    [10] = {.bcn_body = 2139},
    [11] = {.bcn_body = 1056},
};

revisable_bcn_param_t revisable_bcn_param[MAX_P2P_BCN_MODE] = {
    /* bcn mode for p2p */
    [0]  = {.mode = 0,  .txbcn_agclen = 16384, .bcn_hwdelay = 31665, .bcn_swdelay = 0,    .bcn_intv = 1024},
    [1]  = {.mode = 1,  .txbcn_agclen = 8192,  .bcn_hwdelay = 15800, .bcn_swdelay = 0,    .bcn_intv = 1024},
    [2]  = {.mode = 2,  .txbcn_agclen = 4096,  .bcn_hwdelay = 8152,  .bcn_swdelay = 0,    .bcn_intv = 1024},
    [3]  = {.mode = 3,  .txbcn_agclen = 2048,  .bcn_hwdelay = 4413,  .bcn_swdelay = 2048, .bcn_intv = 1024},
    [4]  = {.mode = 4,  .txbcn_agclen = 1024,  .bcn_hwdelay = 2216,  .bcn_swdelay = 1024, .bcn_intv = 1024},
    [5]  = {.mode = 5,  .txbcn_agclen = 1024,  .bcn_hwdelay = 1231,  .bcn_swdelay = 512,  .bcn_intv = 1024},
    [6]  = {.mode = 6,  .txbcn_agclen = 1024,  .bcn_hwdelay = 775,   .bcn_swdelay = 256,  .bcn_intv = 1024},
    [7]  = {.mode = 7,  .txbcn_agclen = 1024,  .bcn_hwdelay = 504,   .bcn_swdelay = 128,  .bcn_intv = 1024},
    [8]  = {.mode = 8,  .txbcn_agclen = 1024,  .bcn_hwdelay = 395,   .bcn_swdelay = 64,   .bcn_intv = 1024},
    [9]  = {.mode = 9,  .txbcn_agclen = 1024,  .bcn_hwdelay = 269,   .bcn_swdelay = 64,   .bcn_intv = 1024},
    [10] = {.mode = 10, .txbcn_agclen = 512,   .bcn_hwdelay = 223,   .bcn_swdelay = 64,   .bcn_intv = 1024},
    [11] = {.mode = 11, .txbcn_agclen = 512,   .bcn_hwdelay = 192,   .bcn_swdelay = 64,   .bcn_intv = 1024},
};

const wakeup_bcn_param_t wakeup_bcn_param[MAX_WAKEUP_MODE] = {
    /* bcn mode for wakeup */
    [0] = {.txbcn_agclen = 32, .bcn_body = 16448, .bcn_hwdelay = 261, .bcn_swdelay = 1344, .bcn_intv = 1024},
    [1] = {.txbcn_agclen = 32, .bcn_body = 8224,  .bcn_hwdelay = 261, .bcn_swdelay = 448,  .bcn_intv = 1024},
    [2] = {.txbcn_agclen = 32, .bcn_body = 4128,  .bcn_hwdelay = 261, .bcn_swdelay = 448,  .bcn_intv = 1024},
    [3] = {.txbcn_agclen = 32, .bcn_body = 2144,  .bcn_hwdelay = 261, .bcn_swdelay = 448,  .bcn_intv = 1024},
};
