#ifndef __BBU_OPT_H__
#define __BBU_OPT_H__

#include <stdint.h>
#include <string.h>
#include <stdarg.h>

#include "tk8620.h"
#include "tk_printf.h"

#ifndef TK86XX_SCAN_CHAN_MAX
#define TK86XX_SCAN_CHAN_MAX 128
#endif

#define RFU_PRT_SW    0x00000001
#define BBU_PRT_SW    0x00000002
#define API_PRT_SW    0x00000004
#define FRM_PRT_SW    0x00000008
#define WAKEUP_PRT_SW 0x00000010
#define TRX_PRT_SW    0x00000020
#define TRACE_MSG(sw, format, ...)            \
    do {                                      \
        if (sw & g_print_mask) {              \
            tk_printf(format, ##__VA_ARGS__); \
        }                                     \
    } while (0)
extern uint32_t g_print_mask;

#define RXGAIN_FS  (1000000) // 1MHz

/* BCN数据的生成方式 1：计算 0：表 */
#define BCN_PN     (1)

#define HDR_OFFSET (0)

#ifdef HIGH_CAPACITY
#define BBU_SLOT_NUM_MAX (100)
#else
#define BBU_SLOT_NUM_MAX (210)
#endif

// 返回值定义如下：
#define HAL_SUCCESS                     (0)   // 成功
#define HAL_WAKEUP_SUCCESS              (1)   // 预唤醒处理成功
#define HAL_FAIL                        (-50) // 失败
#define HAL_PARAM_ERR                   (-51) // 参数错误
#define HAL_PARAM_LEN_ERR               (-52) // 参数长度错误
#define HAL_TIMEOUT                     (-53) // 超时
#define HAL_PARAM_WAKEUP_MODE_ERR       (-54) // 唤醒模式错误
#define HAL_PARAM_WAKEUP_IO_LEVEL_ERR   (-55) // IO唤醒电平错误
#define HAL_PARAM_WAKEUP_TIMER_TIME_ERR (-56) // 定时唤醒时间错误
#define HAL_PARAM_WAKEUP_ID_ERR         (-57) // 空中信号唤醒ID错误
#define HAL_PARAM_WAKEUP_FREQ_ERR       (-58) // 空中信号唤醒频率错误
#define HAL_PARAM_WAKEUP_CAD_PERIOD_ERR (-59) // 空中信号唤醒周期错误
#define HAL_PARAM_WAKEUP_MS_MODE_ERR    (-60) // 空中信号唤醒主从模式错误

enum tur_sts_e {
    TUR_STS_SUC                   = 0,
    TUR_STS_FAIL                  = -1,
    TUR_STS_PARAM_ERR             = -2,
    TUR_STS_LEN_ERR               = -3, // data length err
    TUR_STS_TIMEOUT               = -4,
    TUR_STS_BUSY                  = -5,
    TUR_STS_WAKEUP_MODE_ERR       = -6,
    TUR_STS_WAKEUP_IO_LEVEL_ERR   = -7,
    TUR_STS_WAKEUP_TIMER_VAL_ERR  = -8,
    TUR_STS_WAKEUP_ID_ERR         = -9,
    TUR_STS_WAKEUP_FREQ_ERR       = -10,
    TUR_STS_WAKEUP_CAD_PERIOD_ERR = -11,
    TUR_STS_WAKEUP_MS_MODE_ERR    = -12, // carrier wakeup master/slave err
    TUR_STS_MAX
};

enum bbu_mode_e {
    BBU_MODE_MASTER,
    BBU_MODE_SLAVE,
    BBU_MODE_NUM
};

enum bbu_tx_mode_e {
    BBU_TX_MODE_IDLE,
    BBU_TX_MODE_BCN_PACKET,
    BBU_TX_MODE_DATA_PACKET,
    BBU_TX_MODE_TONE,
    BBU_TX_MODE_MAX
};

enum bbu_rx_mode_e {
    BBU_RX_MODE_IDLE,
    BBU_RX_MODE_BCN_PACKET,
    BBU_RX_MODE_DATA_PACKET,
    BBU_RX_MODE_BCN_SCAN,
    BBU_RX_MODE_MAX
};

/** TX GAIN 软件配置， RX GIAN 硬件自动调整 */
enum bbu_fix_gain_e {
    BBU_AUTO_GAIN, /* 自动调整rf rx gain */
    BBU_FIX_GAIN,  /* 固定rf rx gain */
    BBU_GAIN_MAX
};

enum intr_type_e {
    INTR_TYPE_HDR,
    INTR_TYPE_BCN,
    INTR_TYPE_RXBUF0,
    INTR_TYPE_RXBUF1,
    INTR_TYPE_TXBUF0,
    INTR_TYPE_TXBUF1, /* 5 */
    INTR_TYPE_PERIOD,
    INTR_TYPE_TIMESYNC,
    INTR_TYPE_MAX
};

enum intr_ctrl_e {
    INTR_CTRL_DIS = 0,
    INTR_CTRL_EN,
    INTR_CTRL_MAX
};

enum ts_ctrl_e {
    TS_CTRL_IN_EN,
    TS_CTRL_OUT_EN,
    TS_CTRL_IN_DIS,
    TS_CTRL_OUT_DIS,
    TS_CTRL_MAX
};

enum pilot_status_e {
    PILOT_TX_DISABLE,
    PILOT_TX_ENABLE
};

/**
 * @brief        当RX接收错误，可以停止接收。SF代表是不是最后一包。-- 周扬
 */
enum rx_stop_ctrl_e {
    RX_STOP_NONE,
    RX_STOP_SF_ERR,
    RX_STOP_CRC_ERR,
    RX_STOP_CRC_OR_SF_ERR,
};

typedef enum {
    SLOT_TYPE_IDLE = 0, // 空闲时隙
    SLOT_TYPE_TX_BCN,   // 发送BCN时隙
    SLOT_TYPE_RX_BCN,   // 接收BCN时隙
    SLOT_TYPE_TX_DATA,  // 发送数据时隙
    SLOT_TYPE_RX_DATA,  // 接收数据时隙

    SLOT_TYPE_SCAN_BCN,  // SCAN BCN时隙
    SLOT_TYPE_TX_WAKEUP, // 等效txbcn
    SLOT_TYPE_RX_WAKEUP, // 等效scanbcn

    SLOT_TYPE_GW_TX_DATA,   // 大网关发送数据时隙
    SLOT_TYPE_TX_DATA_LOOP, // 回环发送数据时隙
    SLOT_TYPE_TX_BCN_LOOP,  // 回环发送BCN时隙

    SLOT_TYPE_MAX,
} slot_type_e;

typedef enum {
    WORK_MODE_P2P_SLOT  = 11, // P2P时隙模式
    WORK_MODE_P2P_BURST = 21, // P2P burst mode
    WORK_MODE_MAX
} work_mode_e;

struct bbu_param_s {
    // uint8_t data_mode; // 0~23
    uint8_t bcn_mode; // 0~11(p2p), 12~18(wakeup)
    uint8_t mode_record;
    uint8_t bcn_lbt_listen_mode;
    uint8_t bcn_lbt_s; // 起始位置
    uint8_t bcn_lbt_e; // 结束位置
    // uint16_t lensymphase; // phy配置寄存器，与算法强相关 -- 周扬
    // uint8_t  dsss_num;    // phy配置寄存器，与算法强相关 -- 周扬
    // uint8_t  times;       // phy配置寄存器，与算法强相关 -- 周扬
};

// 采数的使能信号
struct capture {
    uint8_t en;
};

struct phy_dbg_ctrl_s {
    uint8_t             pkt_cnt;  // data 数据包计数
    uint8_t             pkt_byte; // 异步模式下由bcnbits得到的实际包块大小
    uint64_t            hw_crc;   // data crc 校验值
    uint8_t             cfo_track_en;
    uint8_t             dagc_gain;
    uint8_t             bcn_cnt; // bcn计数
    uint8_t             bcn_suc; // bcn成功计数,接收有效
    uint8_t             dem_cnt; // data 数据包计数
    uint8_t             dem_suc; // data 数据包成功解调计数， 单位为package
    uint8_t             toscope; // data 搜索同步位置
    uint8_t             bcn_shift;
    uint8_t             rxbuf_select; // 接收数据缓存采用pingpong的方式，以防止连续RX时隙，读取不及时情况下的数据出错
    uint8_t             bcn_lost_cnt; // 同步模式下，统计连续丢失bcn的次数；超过BCN_RESCAN_CTRL次，则重连
    uint8_t             data_crc_en;
    int8_t              rx_gain;
    uint16_t            rf_gain_code;
    uint16_t            bcn_rssi_reg;
    uint16_t            bcn_snr;   // bcn信号的信噪比
    uint16_t            data_cnt;  // 数据收发计数
    uint16_t            data_crc;  //
    int16_t             bcn_cfo;   // bcn cfo 频偏
    int16_t             bcn_rssi;  // bcn 信号强度
    int16_t             data_rssi; // data 信号强度
    int16_t             data_snr;  // data 信噪比
    int32_t             tk8710_bcn_freq;
    int32_t             tk8710_brd_cfo_ini;
    int32_t             tk8710_rx_cfo_ini;
    int32_t             tk8710_tx_cfo_ini;
    enum rx_stop_ctrl_e rx_stop_ctrl; // rx停止控制
    struct capture      cap;
    uint32_t            power_int; // data 同步质量
    uint32_t            data_shift;
    uint32_t            demod_delay;
    uint32_t            sync_max_pos_total;
    uint32_t            sync_max_pos_cnt;
    uint32_t            max_val;
    uint32_t            frame_idx; // 时隙流转的当前帧序号
    uint32_t            tx_slot_missed_cnt;
#ifdef BCN_BITS_FREE_CTRL
    uint8_t bcn_bits_filter_en;
    uint8_t bcn_bits_filter;
#endif
};

struct slot_ctx_s {
    slot_type_e slot_type;  // 时隙工作类型
    uint8_t     slot_pilot; // 导频控制
    uint8_t     pkt_byte;   // 每个包块几个字节
    uint8_t     pkt_block;  // 每个时隙几个包块
    uint32_t    time_len;   // 时间长度
    uint32_t    byte_len;   // 字节长度
    uint8_t     rate_mode;  // 速率（带宽），范围0~23
    uint32_t    freq;       // 频点（Hz）
};

struct lbt_param_s {
    uint8_t  times;
    uint8_t  chanNum;
    uint8_t  listen_mode;
    uint8_t  start;
    uint8_t  end;
    uint32_t freq_inter;
    uint32_t freq;
    uint16_t chan[TK86XX_SCAN_CHAN_MAX];
    int      rssi[TK86XX_SCAN_CHAN_MAX];
};

struct bbu_ctrl_s {
    uint8_t               tx_pkt_cnt; // 发送的包数量
    uint8_t               rx_pkt_cnt; // 接收的包数量
    uint8_t               slot_num;   // 时隙数量
    uint8_t               rxbcn_suc;  // 是否成功接收BCN
    uint8_t               bcn_mode;
    uint8_t               last_slot_idx; // 上一时隙序号
    uint8_t               time_diff_unit;
    uint32_t              slot_len_offset; // 帧长凑整补偿的时长
    uint16_t              bcn_id;
    uint16_t              bcn_bits;           // bcn携带的信息
    uint16_t              time_diff;          // bcn内两段信号的间隔，唤醒时使用，单位1us
    uint32_t              rxdata_recvd_bytes; // 接收数据的长度
    uint32_t              slot_idx;           // 时隙序号
    uint32_t              frame_cnt;          // 帧计数
    uint32_t              remaining_tx_len;   // tx 时隙剩余待发送的数据量
    enum ts_ctrl_e        ts_ctrl;            // 帧同步控制
    work_mode_e           work_mode;          // 时隙工作模式
    uint8_t               tk8710_flag;        // TK8710模式标志位
    slot_type_e           last_work_type;     // 上一时隙实际充当的时隙类型，主要有 tx/idle 和 rxbcn/scanbcn
    struct phy_dbg_ctrl_s dbg_ctrl;
    struct slot_ctx_s     slot_ctx[BBU_SLOT_NUM_MAX]; // 时隙上下文
    struct lbt_param_s    lbt_param;
};

extern int32_t            bcn_2_1_mode; // BCN 模式
extern struct bbu_param_s bbu_param;
extern const uint32_t     bcn_data[]; // BCN数据
extern struct bbu_ctrl_s  bbu_ctrl;
extern int16_t            lbt_bcn_rssi; // lbt 信号强度
extern uint8_t            bbu_rf_init_mark;
extern uint8_t            bbu_enable_flag;

/**
 * @brief       bcn 本地序列长度
 * @note        咨询张浩
 */
uint32_t bbu_bcn_seglen(uint8_t bcn_mode);

/**
 * @brief       bcn 本地序列生成函数
 * @param[in]   Bcn_mode: 0~11
 * @param[out]  bcn_data1: 本地序列
 * @note        咨询张浩
 */
void bcn2_1_pn_gen(uint32_t Bcn_mode, uint32_t SegLen);

/**
 * @brief        bbu 主从设置
 * @param[in]    slave_mode:
 */
void bbu_mst_slv_mode_set(enum bbu_mode_e slave_mode);

/**
 * @brief        配置下一个时隙trx mode
 * @param[in]    tx_mode: MAC层发送模式
 * @param[in]    rx_mode: MAC层接收模式
 */
void bbu_trx_mode_next_set(enum bbu_tx_mode_e tx_mode, enum bbu_rx_mode_e rx_mode);

/**
 * @brief        bbu 设置gain
 * @param[in]    en: gain模式，自动或者固定
 * @param[in]    fix_gain_val: 仅固定模式时有效
 */
void bbu_gain_set(enum bbu_fix_gain_e en, uint16_t fix_gain_val);

/**
 * @brief        AGC正常工作
 * @param[in]    val: 0 or 1
 * @note         ？？？？
 */
void bbu_nosyncin_set(uint8_t val);

/**
 * @brief        根据数据长度，计算包块数量和包块的长度
 * @param[in]    data_mode:  速率模式
 * @param[in]    data_bytes: 时隙数据长度
 * @param[out]   pkt_byte:   包块长度
 * @param[out]   pkt_block:  包块数量
 */
int bbu_pktlen_cal(uint8_t data_mode, uint16_t data_bytes, uint8_t *pkt_byte, uint8_t *pkt_block);

/**
 * @brief
 *
 * @param[in]    slot_idx:
 * @param[in]    slot_time:
 * @return       int
 */
int bbu_pktlen_cal_by_time(uint8_t slot_idx, uint32_t slot_time);

/**
 * @brief
 * @param[in]    slot_idx:
 */
uint32_t bbu_slotlen_cal(uint8_t slot_idx);

/**
 * @brief        AGC 调整gain后接收数据超时设置
 * @param[in]    en: 0 or 1。 0表示接收数据超时设置，1表示接收BCN超时设置
 */
void bbu_rxagc_timeout_set(uint8_t en);

/**
 * @brief        写数据到硬件缓存
 * @param[in]    buf_id:
 * @param[in]    buf: 数据地址
 * @param[in]    size: 数据长度
 */
void bbu_tx_write(enum intr_type_e buf_id, uint8_t *buf, uint8_t size);

/**
 * @brief        从硬件缓存读数据
 * @param[in]    buf_id:
 * @param[in]    buf: 数据地址
 * @param[in]    size: 数据长度
 */
void bbu_rx_read(enum intr_type_e buf_id, uint8_t *buf, uint8_t size);

/**
 * @brief        清空硬件缓存
 * @param[in]    buf_id:
 * @param[in]    size: 长度
 */
void bbu_tx_clear(enum intr_type_e buf_id, uint8_t size);

/**
 * @brief        配置当前时隙为发送数据模式
 * @param[in]    data_mode
 */
void bbu_txdata_set(uint8_t data_mode);

/**
 * @brief        配置当前时隙为接收数据模式
 * @param[in]    data_mode:
 */
void bbu_rxdata_set(uint8_t data_mode);

/**
 * @brief        获取频偏值
 * @return       频偏值
 */
int16_t bbu_bcn_2_1_cfo(void);

/**
 * @brief        更新DATA RSSI需要的数据
 */
void bbu_data_rssi_intr(void);

/**
 * @brief        获取数据RSSI值
 * @param[in]    slot_index:
 */
int16_t bbu_data_rssi(uint8_t slot_index);

/**
 * @brief        更新BCN RSSI需要的数据
 */
void bbu_bcn_rssi_intr(void);

/**
 * @brief        获取硬件BCN RSSI值
 * @return       RSSI值
 */
int bbu_bcn_rssi(void);

/**
 * @brief        获取硬件BCN SNR值
 * @return       RSSI值
 */
uint32_t bbu_bcn_snr(void);

/**
 * @brief        纠正频偏
 */
void bbu_cfo_track_by_bcn(int16_t bcn_cfo);

/**
 * @brief        获取硬件psk snr
 * @return       SNR值, 有符号数据，后期优化
 */
uint32_t bbu_psk_snr(void);

/**
 * @brief        获取sync max最大位置
 */
uint32_t bbu_sync_max_pos(void);

/**
 * @brief        获取最大q值，q是quality简写
 * @note         用于调试
 */
uint32_t bbu_q_max_val(void);

/**
 * @brief        获取crc校验是否错误标记
 * @return       CRC校验错误标记
 */
uint8_t bbu_crc_err(void);

/**
 * @brief        配置BBU各中断使能
 * @param[in]    intr_type: 中断类型
 * @param[in]    en: 使能
 */
int bbu_intr_ctrl(enum intr_type_e intr_type, enum intr_ctrl_e en);

/**
 * @brief        tone 频率设置
 * @param[in]    freq: 频率值
 * @param[in]    en: 0 or 1   0: 关闭, 1: 打开
 */
void bbu_txtone_freq_set(uint32_t freq, uint8_t en);

/**
 * @brief        清除给定的中断
 * @param[in]    intr: BBU的中断类型
 */
void bbu_intr_clear(enum intr_type_e intr);

/**
 * @brief        获取BBU中断类型
 * @return       中断类型
 */
enum intr_type_e bbu_intr_type(void);

/**
 * @brief        获取bcn sync标记
 * @return       bcn sync -- 咨询张浩
 */
uint8_t bbu_bcn_syncon(void);

/**
 * @brief        获取sf标记
 */
uint8_t bbu_sf(void);

/**
 * @brief       获取master的计数器
 */
uint32_t bbu_master_tim_cnt(void);

/**
 * @brief       获取slave的计数器
 */
uint32_t bbu_slave_tim_cnt(void);

/**
 * @brief        lbt 执行
 */
void bcn2_1_lbt(void);

void bbu_ts_ctrl(enum ts_ctrl_e ts_dir);

/**
 * @brief        采数初始化
 * @note         硬件调试使用
 */
void bbu_cap_init(void);

/**
 * @brief        tx采数配置
 * @note         硬件调试使用
 */
void bbu_hw_cap_tx_cfg(uint8_t en);

/**
 * @brief        rx采数配置
 * @note         硬件调试使用
 */
void bbu_hw_cap_rx_cfg(uint8_t en);

/**
 * @brief        短时中断长度设置
 * @param[in]    us: 短时中断长度，单位us
 * @return       0: success
 */
int bbu_period_len_set(uint32_t us);

/**
 * @brief        interval长度设置
 * @param[in]    intv_len: 长度，单位us
 */
void bbu_intvlen_set(uint32_t intv_len);

/**
 * @brief        tx bcn 数据设置
 * @param[in]    bcn_bits: 数据值，取值范围0~32
 */
void bbu_txbcn_bits_set(uint8_t bcn_bits);

/**
 * @brief        rx bcn 数据获取
 * @return       数据值 范围0~32
 */
uint8_t bbu_rxbcn_bits_out(void);

/**
 * @brief        rf gain code 获取
 * @return       数据值 16bits
 */
uint16_t bbu_rf_gain_code(void);

#endif
