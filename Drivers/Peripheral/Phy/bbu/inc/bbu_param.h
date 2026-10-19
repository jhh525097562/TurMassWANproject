#ifndef __BBU_PARAM_H__
#define __BBU_PARAM_H__

#include <stdint.h>
#include <string.h>
#include <stdarg.h>

#define MAX_DATAMODE_NUM (25)
#define MAX_P2P_BCN_MODE (12)
#define MAX_WAKEUP_MODE  (4)

typedef struct {
    uint8_t  max_bytes_per_pkt; // 各个速率模式下，每个包的最大字节数
    uint8_t  min_bytes_per_pkt; // 各个速率模式下，每个包的最小字节数
    uint8_t  byte_steps;        // 最小字节到最大字节 包长的步进
    uint8_t  max_pkt_num;       // 最大包数量
    uint8_t  dsss_num;          // phy配置寄存器，与算法强相关 -- 周扬
    uint8_t  times;             // phy配置寄存器，与算法强相关 -- 周扬
    uint8_t  cr;                // code rate, 编码率
    uint8_t  fs;
    uint8_t  fdc_num;
    uint8_t  ds_flt_bypass;
    uint8_t  acf_bypass;
    uint8_t  drift_len;
    uint16_t lensymphase; // phy配置寄存器，与算法强相关 -- 周扬
    uint16_t drift_s;
    uint16_t drift_i;
    uint16_t freq_inter;
    uint16_t freq_start;
    uint16_t fdc_delta;
    uint32_t src_norm_inrate;
} immutable_data_param_t;

typedef struct {
    uint8_t  mode;
    uint8_t  toscope;       // sync模块纠时偏的范围
    uint8_t  len_freqcomp;  // sync模块的频偏补偿次数
    uint32_t txdata_agclen; // 发送数据的AGC长度，单位(us)
    uint32_t data_hwdelay;  // 发送数据的硬件延时，单位(us)
    uint32_t data_swdelay;  // 发送数据的硬件延时，单位(us)
    uint32_t data_intv;     // 数据时隙的interval长度，单位(us)
    int32_t  demod_dly;     // 从包块开始到解码之间的时间间隔，（agc+filter delay）
} __attribute__((packed)) revisable_data_param_t;

typedef struct {
    uint32_t bcn_body; // BCN的长度，单位(us)
} immutable_bcn_param_t;

typedef struct {
    uint8_t  mode;         // BCN MODE
    uint16_t txbcn_agclen; // 发送BCN的AGC长度，单位(us)
    uint32_t bcn_hwdelay;  // BCN的硬件延时，单位(us)
    uint32_t bcn_swdelay;  // BCN的软件延时，单位(us)
    uint32_t bcn_intv;     // BCN时隙的inteval长度，单位(us)
} __attribute__((packed)) revisable_bcn_param_t;

typedef struct {
    uint16_t txbcn_agclen; // 发送BCN的AGC长度，单位(us)
    uint32_t bcn_body;     // BCN的长度，单位(us);
    uint32_t bcn_hwdelay;  // BCN的硬件延时，单位(us)
    uint32_t bcn_swdelay;  // BCN的软件延时，单位(us)
    uint32_t bcn_intv;     // BCN时隙的inteval长度，单位(us)
} wakeup_bcn_param_t;

extern immutable_data_param_t      immutable_data_param[MAX_DATAMODE_NUM];
extern revisable_data_param_t      revisable_data_param[MAX_DATAMODE_NUM];
extern const immutable_bcn_param_t immutable_bcn_param[MAX_P2P_BCN_MODE];
extern revisable_bcn_param_t       revisable_bcn_param[MAX_P2P_BCN_MODE];
extern const wakeup_bcn_param_t    wakeup_bcn_param[MAX_WAKEUP_MODE];
#endif
