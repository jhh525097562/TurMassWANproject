#include <string.h>
#include <stdlib.h>

#include "bbu_param.h"
#include "bbu_func.h"
#include "bbu_trx.h"
#include "bbu_operation.h"
#include "bbu_top.h"
#include "rfu_top.h"
#include "rfu_trx.h"
#include "tk8620_soc.h"
#include "tk86xx_api.h"
#include "efuse_hal.h"
#include "mem.h"
#include "tk_printf.h"
#include "misc.h"

#ifdef TRACE_DEBUG
#include "trace_drv.h"

#define TRACE_DRV_ADD_EVENT(e)  \
    do {                        \
        trace_drv_add_event(e); \
    } while (0)
#else
#define TRACE_DRV_ADD_EVENT(e)
#endif

#define PHY_MAJOR  (2)
#define PHY_MINOR  (0)
#define PHY_REVISE (19)

/******************************************** debug **********************************************/
#define WAKEUP_DBG (0)
#define PHY_DEBUG  (0)
#define SW_CAPTURE (0)

#if PHY_DEBUG
static uint8_t crc_record[255];
static uint8_t sf_record[255];
#endif

// #define SLOT_CIRCULATION_DEBUG
#ifdef SLOT_CIRCULATION_DEBUG
uint8_t           dbg_flag_check_time_stamp = 1;
uint64_t          dbg_slot0_time_stamp_last = 0;
volatile uint32_t dbg_switch_err_cnt        = 0;
uint32_t          dbg_frame_len             = 0;
uint8_t           dbg_simulate_switch_err   = 0;

#define HEADER_GPIO GPIOA
#define HEADER_PIN  GPIO_PIN_A0
#define HEADER_PIN_INIT                                                                                         \
    do {                                                                                                        \
        iomux_set(HEADER_PIN, IOMUX_GPIO);                                                                      \
        gpio_init(HEADER_GPIO, &(gpio_init_t){.pin = HEADER_PIN, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN}); \
        gpio_pin_write(HEADER_GPIO, HEADER_PIN, GPIO_PIN_LOW);                                                  \
    } while (0)

#define HEADER_PIN_HIGH                                         \
    do {                                                        \
        gpio_pin_write(HEADER_GPIO, HEADER_PIN, GPIO_PIN_HIGH); \
    } while (0)

#define HEADER_PIN_LOW                                         \
    do {                                                       \
        gpio_pin_write(HEADER_GPIO, HEADER_PIN, GPIO_PIN_LOW); \
    } while (0)

#define HEADER_PIN_PULSE \
    do {                 \
        HEADER_PIN_HIGH; \
        HEADER_PIN_LOW;  \
    } while (0)

#define SWITCH_GPIO GPIOA
#define SWITCH_PIN  GPIO_PIN_A3
#define SWITCH_PIN_INIT                                                                                         \
    do {                                                                                                        \
        iomux_set(SWITCH_PIN, IOMUX_GPIO);                                                                      \
        gpio_init(SWITCH_GPIO, &(gpio_init_t){.pin = SWITCH_PIN, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN}); \
        gpio_pin_write(SWITCH_GPIO, SWITCH_PIN, GPIO_PIN_LOW);                                                  \
    } while (0)

#define SWITCH_PIN_HIGH                                         \
    do {                                                        \
        gpio_pin_write(SWITCH_GPIO, SWITCH_PIN, GPIO_PIN_HIGH); \
    } while (0)

#define SWITCH_PIN_LOW                                         \
    do {                                                       \
        gpio_pin_write(SWITCH_GPIO, SWITCH_PIN, GPIO_PIN_LOW); \
    } while (0)

#define SWITCH_PIN_PULSE \
    do {                 \
        SWITCH_PIN_HIGH; \
        SWITCH_PIN_LOW;  \
    } while (0)

#define TAIL_GPIO GPIOA
#define TAIL_PIN  GPIO_PIN_A6
#define TAIL_PIN_INIT                                                                                       \
    do {                                                                                                    \
        iomux_set(TAIL_PIN, IOMUX_GPIO);                                                                    \
        gpio_init(TAIL_GPIO, &(gpio_init_t){.pin = TAIL_PIN, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN}); \
        gpio_pin_write(TAIL_GPIO, TAIL_PIN, GPIO_PIN_LOW);                                                  \
    } while (0)

#define TAIL_PIN_HIGH                                       \
    do {                                                    \
        gpio_pin_write(TAIL_GPIO, TAIL_PIN, GPIO_PIN_HIGH); \
    } while (0)

#define TAIL_PIN_LOW                                       \
    do {                                                   \
        gpio_pin_write(TAIL_GPIO, TAIL_PIN, GPIO_PIN_LOW); \
    } while (0)

#define TAIL_PIN_PULSE \
    do {               \
        TAIL_PIN_HIGH; \
        TAIL_PIN_LOW;  \
    } while (0)

#define INDICATE_GPIO GPIOA
#define INDICATE_PIN  GPIO_PIN_A7
#define INDICATE_PIN_INIT                                                                                           \
    do {                                                                                                            \
        iomux_set(INDICATE_PIN, IOMUX_GPIO);                                                                        \
        gpio_init(INDICATE_GPIO, &(gpio_init_t){.pin = INDICATE_PIN, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN}); \
        gpio_pin_write(INDICATE_GPIO, INDICATE_PIN, GPIO_PIN_HIGH);                                                 \
    } while (0)

#define INDICATE_PIN_HIGH                                           \
    do {                                                            \
        gpio_pin_write(INDICATE_GPIO, INDICATE_PIN, GPIO_PIN_HIGH); \
    } while (0)

#define INDICATE_PIN_LOW                                           \
    do {                                                           \
        gpio_pin_write(INDICATE_GPIO, INDICATE_PIN, GPIO_PIN_LOW); \
    } while (0)

#define INDICATE_PIN_PULSE \
    do {                   \
        INDICATE_PIN_LOW;  \
        INDICATE_PIN_HIGH; \
    } while (0)
#endif

#define PHY_ASSERT_RET(condition, ret) \
    do {                               \
        if (!(condition)) {            \
            return ret;                \
        }                              \
    } while (0)

#if PHY_DEBUG
#define PHY_ASSERT_PRINT_RET(condition, str, ret) \
    do {                                          \
        if (!(condition)) {                       \
            tk_printf("%s\r\n", str);             \
            return ret;                           \
        }                                         \
    } while (0)
#else
#define PHY_ASSERT_PRINT_RET(condition, str, ret) PHY_ASSERT_RET(condition, ret)
#endif

#if SW_CAPTURE
typedef struct _data_sw_cap_cfg_ {
    uint32_t cap_clk;
    uint32_t cap_mode;
    uint32_t cap_freq;
    uint32_t gain;
} data_sw_cap_cfg_t;

static int tk86xx_phy_capture_data_sw(uint32_t cap_clk, uint32_t cap_mode, uint32_t cap_freq, uint32_t gain);
#endif

/******************************************************************************************/
#define PHY_FREQ_OFFSET    (8000)
#define BCN_BITS_MAX       (31) // 只使用 5bit

#define MIN_SLOT_NUM_AHEAD (2)
#define TX_FSM_IDLE        (0) /* 空闲，无数据待发 */
#define TX_FSM_CACHED      (1) /* 数据已缓存，未到达发送位置 */
#define TX_FSM_LOADING     (2) /* 数据预装填以及剩余数据存入phy_tx_buf */
#define TX_FSM_READY       (3) /* 数据准备完成，待发送 */
#define TX_DATA_FILL_ZERO  (1)

#define FRAME_CONTINUOUS   (0xFFFFFFFF) // 帧的数量，无限帧
#define WORK_FREQ_MIN      (50000000)
#define WORK_FREQ_MAX      (1040000000)
#define TIMER_TIME_MAX     (86400000) // (24 * 3600 * 1000)
#define WOR_ID_MIN         (0)
#define WOR_ID_MAX         (255)
#define WOR_MODE_MIN       (1)
#define WOR_MODE_MAX       (4)

#ifdef MAC
#define TX_BUF_POLL_SIZE (1300)
#else
#define TX_BUF_POLL_SIZE (4000) // tx_buf_num(2) + tx_buf_len(2) + (slot_idx(1) + cnt(4) + data_len(2) + 600 + addtl_func(4)) * n
#endif

#define CRC16_VALUE_INIT           (0xFFFF)
#define RSSI_MAX                   (-60)

#define BBU_ENABLE_DELAY           (500) // bbu_enable 延时

#define WAKEUP_FSM_IDLE            (0)
/* 无线唤醒主机端的状态变化 */
#define WAKEUP_FSM_AWAKEN          (1)
// #define WAKEUP_FSM_AWAKEN_DONE     (4)
/* 无线唤醒从机端的状态变化 */
#define WAKEUP_FSM_CHECK_STAGE_ONE (2)
#define WAKEUP_FSM_CHECK_STAGE_TWO (3)

typedef void (*irq_cb_t)(gpio_pin_e pin);

typedef enum {
    PILOT_DISABLE, // 关闭导频
    PILOT_ENABLE,  // 开启导频
} pilot_mode_e;

typedef enum {
    SLOT_LEN_TIME, // 时隙长度按时间计算（us）
    SLOT_LEN_BYTE, // 时隙长度按字节计算
} slot_len_type_e;

typedef enum {
    LISTEN_BW_0, // 理论采样时间 131ms 理论检测边界 -124dbm 检测带宽 4K
    LISTEN_BW_1, // 理论采样时间 65ms  理论检测边界 -121dbm 检测带宽 8K
    LISTEN_BW_2, // 理论采样时间 32ms  理论检测边界 -118dbm 检测带宽 16K
    LISTEN_BW_3, // 理论采样时间 16ms  理论检测边界 -115dbm 检测带宽 32K
    LISTEN_BW_4, // 理论采样时间 8ms   理论检测边界 -112dbm 检测带宽 64K
} listen_bw_e;

typedef enum {
    TX_SLOT_STATE_DYNAMIC,
    TX_SLOT_STATE_FIXED,
    TX_SLOT_STATE_MAX
} tx_slot_state_e;

typedef enum {
    WAKEUP_DATA_INIT,
    WAKEUP_DATA_IDLE,
    WAKEUP_DATA_SEND,
} wakeup_data_state_e;

typedef struct
{
    slot_type_e     slot_type;       // 时隙工作类型
    uint32_t        freq;            // 频点（Hz）
    TxPower         rf_pwr;          // 发送功率（dBm）
    RateMode        rate_mode;       // 速率模式，取值范围4 ~ 11，18
    slot_len_type_e len_type;        // 时隙长度的类型，字节数长度或者时间长度
    uint32_t        len_value;       // 时隙长度，字节数长度或者时间长度（us）
    uint16_t        bcn_id;          // BCN ID
    uint32_t        slot_len_offset; // 帧长凑整补偿的时长
} slot_attr_t;

typedef struct
{
    tx_slot_state_e tx_slot_ctrl; // 发送时隙状态控制
    irq_cb_t        irq_cb;
    InitCfg         init_cfg;
    slot_attr_t     slot_cfg[BBU_SLOT_NUM_MAX];
    uint8_t         bcn_data[BBU_SLOT_NUM_MAX];
} phy_config_t;

typedef struct _slot_pos_ {
    uint32_t frame_idx;
    uint8_t  slot_idx;
} slot_pos_t;

typedef struct {
    slot_pos_t send_slot_pos;
    uint8_t    tx_fsm;
    uint16_t   tx_len;
    uint8_t    tx_buf[BBU_TRX_MAX];
} slot_tx_data_t;

typedef struct
{
    uint32_t    frame_index;    // 帧序号
    uint8_t     slot_index;     // 时隙序号
    SlotIrq     slot_intr_type; // 时隙中断类型
    slot_type_e slot_work_type; // 时隙工作类型
} slot_index_info_t;

uint32_t gMacPrintMask = 0;
int      gRssiOffset   = 0;

volatile static WaitTimer    my_timer = {0};
volatile static uint8_t      phy_rx_buf[2][BBU_TRX_MAX];
volatile static phy_config_t phy_config = {0};

volatile static uint8_t lost_bcn        = 0;
volatile uint8_t        lbt_enable_mark = 0;
volatile static uint8_t regs_dump_pos   = 0xff;

volatile static slot_tx_data_t      g_slot_tx                       = {0};
volatile static uint8_t             g_slot_intr_cnt                 = 0;
volatile static slot_index_info_t   s_slot_info_report              = {0};
volatile static uint64_t            s_rx_slot_crc                   = 0;
volatile static uint8_t             s_rx_buf_sel                    = 0;
volatile static uint16_t            s_rx_data_crc                   = 0;
volatile static uint32_t            s_rx_data_len                   = 0;
volatile static uint8_t             s_wakeup_flag                   = WAKEUP_FSM_IDLE;
volatile static wakeup_data_state_e s_wakeup_data_state             = WAKEUP_DATA_INIT;
volatile static uint8_t             s_wakeup_data_id                = 0;
volatile static uint8_t             s_phy_init                      = 0; // phy初始化状态标志
volatile static uint8_t             s_tx_buf_poll[TX_BUF_POLL_SIZE] = {0};
volatile static uint32_t            s_tx_buf_cnt                    = 0;
volatile static uint16_t            s_tx_buf_remain                 = 0;

static char *const slot_type_str[] = {
    "idle",
    "txbcn",
    "rxbcn",
    "txdata",
    "rxdata",
    "scanbcn",
    "txwakeup",
    "rxwakeup",
    "max",
};

static uint32_t tx_delay_cfg[] = {
    64, 32, 16, 16, // 0~3
    16, 16, 8, 4,   // 4~7
    2, 1, 0, 0,     // 8~11
    64, 64, 64, 64, // 12~15
    64, 64, 0, 0,   // 16~19
    0, 0, 0, 0,     // 20~23
    0};             // 24

static void     adapter_bbu_param(DeviceMode deviceMode);
static void     irqcb_positive_pulse(gpio_pin_e pin);
static void     irqcb_negative_pulse(gpio_pin_e pin);
static void     phy_param_init(void);
static void     phy_config_init(phy_config_t *rf_config);
static void     slot_config_set(uint16_t slot_idx, slot_attr_t *attr);
static int      sleep_config_check(SleepCfg *config);
static void     slot_config_display(void);
static int      sleep_config_set(SleepCfg *config);
static int      tk86xx_phy_data_transmit(uint32_t tx_slot_index, uint8_t *data, uint16_t len);
static int      tk86xx_phy_channel_listen(uint32_t center_freq, listen_bw_e bw, uint8_t start_cnt, uint8_t end_cnt, int16_t *rssi);
static int      tk86xx_phy_printmask_set(uint32_t mask);
static int      tk86xx_phy_regs_dump(void);
static int      txtone_set(uint8_t en, uint32_t carrier_freq, uint32_t tone_freq, int32_t txp);
static int      tssync_prepare(void);
static void     header_isr(void);
static uint16_t calc_crc16(uint16_t crc, uint8_t *buf, uint16_t len);
static void     clear_tx_buf_poll(void);
static void     clear_set_tx_buf(uint8_t begin_slot_idx, uint8_t slot_num, uint8_t *clear_tx_buf_flag);
static void     init_tx_buf_poll(uint16_t tx_buf_len);
static void     reset_tx_buf_poll(void);
static void     get_tx_buf_len(uint16_t *tx_buf_len);
static void     get_tx_data(uint8_t tx_slot_idx, uint8_t **data, uint16_t *data_len);
static int      find_free_tx_buf();
static void     fill_tx_buf(int free_tx_buf_idx, uint8_t slot_idx, uint8_t *data, uint16_t data_len, uint16_t crc);
static void     direct_send(uint8_t slot_idx, uint8_t *data, uint16_t data_len, uint16_t crc);
static void     direct_send_tx_buf(uint8_t tx_buf_idx, uint8_t *data, uint16_t data_len, uint16_t crc);
static int      tx_slot_pos_find(uint32_t slot_idx, slot_pos_t *send_pos);
static int      tx_slot_data_cache(slot_pos_t send_pos, uint8_t *data, uint16_t len);
// void            crc_table_init(void);
// void            zero_crc_calc(void);

/****************************************** phy api ***********************************************/
APIRet Tk86xxGetBootMode(UINT8 *bootMode)
{
    *bootMode = pwr_manager_startup_mode_get();

    return API_SUCCESS;
}

APIRet Tk86xxInit(InitCfg *initCfg)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);
    PHY_ASSERT_PRINT_RET(((NULL != initCfg) && (initCfg->deviceMode <= ASYN)), "### deviceMode error!", API_FAILED);
    PHY_ASSERT_PRINT_RET((initCfg->slotNum <= MAX_SLOT_NUM), "### slotNum cfg error!", API_FAILED);
    PHY_ASSERT_PRINT_RET(((initCfg->irqCb.pinIdx <= 7) && (initCfg->irqCb.trigType <= 2)), "### irqCb cfg error!", API_FAILED);
    PHY_ASSERT_PRINT_RET(((0 == initCfg->addtlFuncMask) || (1 == initCfg->addtlFuncMask) || (3 == initCfg->addtlFuncMask) ||
                          (8 == initCfg->addtlFuncMask) || (16 == initCfg->addtlFuncMask)),
                         "### addtlFuncMask cfg error!", API_FAILED);
    mem_phy_t     mem_phy;
    union bcn_6_u bcn_6 = {.data = 0};

    adapter_bbu_param(initCfg->deviceMode);
    if (mem_phy_get(&mem_phy)) {
        tk2201_tx_gain_lut_set((uint16_t **)&mem_phy.power_table);
        rfu_ctrl.offset_ppm    = mem_phy.offset_ppm;
        rfu_ctrl.pin1_num      = mem_phy.pin1_num;
        rfu_ctrl.pin2_num      = mem_phy.pin2_num;
        rfu_ctrl.pin1_tx_state = mem_phy.pin1_tx_state;
    }

    lost_bcn                             = 0;
    bbu_ctrl.dbg_ctrl.bcn_bits_filter_en = 0;
    bcn_6.data                           = register_read((uint32_t)&BBU_RXTOP->bcn_6);
    bcn_6.b.bcn_bit_mask                 = 0xff00;
    register_write((uint32_t)&BBU_RXTOP->bcn_6, bcn_6.data);
    clear_tx_buf_poll();

    if (s_phy_init) {
        bbu_disable();
        g_slot_intr_cnt = 0;
        s_phy_init      = 0;

        rf_rx_close();
        rfu_ctrl.rf_rx_status = 0;
        rf_tx_close();
        rfu_ctrl.rf_tx_status = 0;
    }

    if (initCfg->irqCb.trigType > 0) {
        /* irq pin init */
        iomux_set(initCfg->irqCb.pinIdx, IOMUX_GPIO);
        gpio_init(GPIOA, &(gpio_init_t){.pin = initCfg->irqCb.pinIdx, .dir = GPIO_DIR_OUT, .pull = ((2 == initCfg->irqCb.trigType) ? GPIO_PULL_DOWN : GPIO_PULL_UP)});
        if (2 == initCfg->irqCb.trigType) {
            phy_config.irq_cb = irqcb_positive_pulse;
        } else {
            phy_config.irq_cb = irqcb_negative_pulse;
        }
    } else {
        phy_config.irq_cb = NULL;
    }

    /* phy cfg init */
    phy_config.init_cfg = *initCfg;
    if (ASYN == initCfg->deviceMode) {
        phy_config.tx_slot_ctrl           = TX_SLOT_STATE_FIXED;
        phy_config.init_cfg.slotPeriodNum = 1;
        phy_config.init_cfg.slotNum       = 2;
    } else {
        if (phy_config.init_cfg.addtlFuncMask & 0x8) {
            phy_config.tx_slot_ctrl = TX_SLOT_STATE_FIXED;
        } else {
            phy_config.tx_slot_ctrl = TX_SLOT_STATE_DYNAMIC;
        }
        if (0 == phy_config.init_cfg.slotPeriodNum) {
            phy_config.init_cfg.slotPeriodNum = FRAME_CONTINUOUS;
        }
    }

    for (int i = 0; i < phy_config.init_cfg.slotNum; i++) {
        phy_config.slot_cfg[i].slot_type = SLOT_TYPE_IDLE;
        phy_config.slot_cfg[i].freq      = 473200000;
        phy_config.slot_cfg[i].rf_pwr    = P20_DBM;
        phy_config.slot_cfg[i].rate_mode = RATE_MODE_6;
        phy_config.slot_cfg[i].len_type  = SLOT_LEN_TIME;
        phy_config.slot_cfg[i].len_value = 10;

        phy_config.bcn_data[i] = 0;
    }
    phy_config_init((phy_config_t *)&phy_config);

    /* bbu and rf init */
    bbu_init();
    if (pwr_manager_wakeup_rf_cal_mode_get() == 0) {
        rf_init();
    }

#ifdef SLOT_CIRCULATION_DEBUG
    dbg_flag_check_time_stamp = 1;
    dbg_slot0_time_stamp_last = 0;
    dbg_switch_err_cnt        = 0;
    dbg_frame_len             = 0;
    dbg_simulate_switch_err   = 0;
    SWITCH_PIN_INIT;
    HEADER_PIN_INIT;
    TAIL_PIN_INIT;
    INDICATE_PIN_INIT;
#endif

    /* init process done */
    s_phy_init = 1;

    return API_SUCCESS;
}

APIRet Tk86xxSetSlot(UINT8 beginSlotIdx, UINT8 slotNum, SlotCfg *slotCfg)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    volatile slot_attr_t slot_cfg = {0};
    uint16_t             addtlLen = ((phy_config.init_cfg.addtlFuncMask & 0x1) ? 2 : 0) + ((phy_config.init_cfg.addtlFuncMask & 0x2) ? 2 : 0);

    if (!s_phy_init) {
        return API_FAILED;
    } else {
        if (ASYN == phy_config.init_cfg.deviceMode) {
            PHY_ASSERT_PRINT_RET(((0 == beginSlotIdx) && (1 == slotNum)), "### param error while async mode!", API_FAILED);
            PHY_ASSERT_PRINT_RET(((slotCfg[0].slotState != SLOT_IDLE) && (SLOT_DATA == slotCfg[0].slotType)), "### slotcfg error while async mode!", API_FAILED);
            /* 频点配置默认偏移8kHz */
            slot_cfg.freq      = slotCfg->freq + PHY_FREQ_OFFSET;
            slot_cfg.rf_pwr    = slotCfg->txPower;
            slot_cfg.rate_mode = slotCfg->rateMode;
            slot_cfg.len_type  = SLOT_LEN_BYTE;
            slot_cfg.bcn_id    = slotCfg->bcnId;
            init_tx_buf_poll(MAX_DATA_LENGTH + addtlLen + 1);
            if (SLOT_TX == slotCfg->slotState) {
                /* close bbu */
                bbu_disable();
                phy_param_init();

                /* slot.0 */
                slot_cfg.slot_type = SLOT_TYPE_TX_BCN;
                slot_cfg.len_value = 0;
                slot_config_set(0, (slot_attr_t *)&slot_cfg);

                /* slot.1 */
                slot_cfg.slot_type = SLOT_TYPE_TX_DATA;
                slot_cfg.len_value = 0; // note: 忽略slotCfg->byteLen，发送时还要再根据实际字节数更新包块参数
                slot_config_set(1, (slot_attr_t *)&slot_cfg);

                tk2201_freq_set(slot_cfg.freq, FREQ_TX_INIT);
            } else {
                /* slot.0 */
                slot_cfg.slot_type = SLOT_TYPE_SCAN_BCN;
                slot_cfg.len_value = 0;
                slot_config_set(0, (slot_attr_t *)&slot_cfg);

                /* slot.1 */
                slot_cfg.slot_type = SLOT_TYPE_RX_DATA;
                slot_cfg.len_value = 0; // note: 忽略slotCfg->byteLen，接收到bcnbits后，会重新更新包块参数
                slot_config_set(1, (slot_attr_t *)&slot_cfg);

                tk2201_freq_set(slot_cfg.freq - RFU_TRX_FREQ_OFFSET, FREQ_RX_INIT);
            }
        } else {
            uint16_t tx_buf_len     = 0;
            uint16_t set_tx_buf_len = 0;
            uint8_t  clear_tx_buf_flag[slotNum];
            for (int i = 0; i < slotNum; i++) {
                slot_cfg.rf_pwr    = slotCfg[i].txPower;
                slot_cfg.rate_mode = slotCfg[i].rateMode;
                if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
                    if (SLOT_BCN == slotCfg[i].slotType) {
                        bbu_ctrl.dbg_ctrl.tk8710_bcn_freq = slotCfg[i].freq;
                    } else if (SLOT_TX == slotCfg[i].slotState) {
                        bbu_ctrl.dbg_ctrl.tk8710_tx_cfo_ini = bbu_ctrl.dbg_ctrl.tk8710_bcn_freq - slotCfg[i].freq;
                    } else {
                        bbu_ctrl.dbg_ctrl.tk8710_rx_cfo_ini = (1e6 + bbu_ctrl.dbg_ctrl.tk8710_bcn_freq - slotCfg[i].freq) / 1e6 * 0x2000000;
                    }
                    slot_cfg.freq            = bbu_ctrl.dbg_ctrl.tk8710_bcn_freq + PHY_FREQ_OFFSET;
                    slot_cfg.slot_len_offset = slotCfg[i].slotLenOffset;
                    if (beginSlotIdx + i > 0) {
                        TRACE_MSG(TRX_PRT_SW, "+hop_freq[%d]:%d, %d\r\n", i, slotCfg[i].freq - bbu_ctrl.dbg_ctrl.tk8710_bcn_freq, slotCfg[i].txPower);
                    }
                } else {
                    /* 频点配置默认偏移8kHz */
                    slot_cfg.freq = slotCfg[i].freq + PHY_FREQ_OFFSET;
                }

                if (SLOT_IDLE == slotCfg[i].slotState) {
                    PHY_ASSERT_PRINT_RET((slotCfg[i].timeLen >= revisable_data_param[slotCfg[i].rateMode].data_intv),
                                         "### time len error for idle slot while sync mode!", API_FAILED);
                    slot_cfg.slot_type = SLOT_TYPE_IDLE;
                    slot_cfg.len_type  = SLOT_LEN_TIME;
                    slot_cfg.len_value = slotCfg[i].timeLen - revisable_data_param[slotCfg[i].rateMode].data_intv;
                } else if (SLOT_BCN == slotCfg[i].slotType) {
                    PHY_ASSERT_PRINT_RET(((0 == slotCfg[i].byteLen) || (1 == slotCfg[i].byteLen)), "### byteLen error for bcn slot while sync mode!", API_FAILED);
                    PHY_ASSERT_PRINT_RET(((slotCfg[i].bcnId >= 0) && (slotCfg[i].bcnId <= 63)), "### bcnId error for bcn slot while sync mode!", API_FAILED);
                    slot_cfg.slot_type = (((slotCfg[i].slotType << 1) & 0x02) | (slotCfg[i].slotState & 0x01)) + 1; // SLOT_TYPE_TX_BCN / SLOT_TYPE_RX_BCN
                    slot_cfg.len_type  = SLOT_LEN_BYTE;
                    slot_cfg.len_value = slotCfg[i].byteLen;
                    slot_cfg.bcn_id    = slotCfg[i].bcnId;
                } else {
                    PHY_ASSERT_PRINT_RET(((slotCfg[i].byteLen <= MAX_DATA_LENGTH) && (slotCfg[i].byteLen > 0) && (slotCfg[i].byteLen + addtlLen <= 1536)), "### byteLen error for data slot while sync mode!", API_FAILED);
                    slot_cfg.slot_type = (((slotCfg[i].slotType << 1) & 0x02) | (slotCfg[i].slotState & 0x01)) + 1; // SLOT_TYPE_TX_DATA / SLOT_TYPE_RX_DATA
                    slot_cfg.len_type  = SLOT_LEN_BYTE;
                    slot_cfg.len_value = slotCfg[i].byteLen + addtlLen;
                    set_tx_buf_len     = (set_tx_buf_len < slot_cfg.len_value) ? slot_cfg.len_value : set_tx_buf_len;
                }
                if ((phy_config.slot_cfg[beginSlotIdx + i].slot_type != slot_cfg.slot_type) ||
                    (phy_config.slot_cfg[beginSlotIdx + i].len_type != slot_cfg.len_type) ||
                    (phy_config.slot_cfg[beginSlotIdx + i].len_value != slot_cfg.len_value)) {
                    clear_tx_buf_flag[i] = 1;
                } else {
                    clear_tx_buf_flag[i] = 0;
                }

                slot_config_set(beginSlotIdx + i, (slot_attr_t *)&slot_cfg);
            }

            get_tx_buf_len(&tx_buf_len);
            if (set_tx_buf_len > tx_buf_len) {
                init_tx_buf_poll(set_tx_buf_len);
            } else {
                clear_set_tx_buf(beginSlotIdx, slotNum, clear_tx_buf_flag);
            }
        }
    }

    return API_SUCCESS;
}

APIRet Tk86xxGetChipInfo(ChipInfo *chipInfo)
{
    if (chipInfo) {
        chip_sn_info_t chip_sn = {0};
        efuse_init();
        efuse_read_sn_info(&chip_sn);

        chipInfo->chipVer       = chip_sn.chip_type;
        chipInfo->chipId        = chip_sn.chip_id;
        chipInfo->sdkVer        = (PHY_MAJOR << 16) | (PHY_MINOR << 8) | PHY_REVISE;
        chipInfo->flashSize     = 512;
        chipInfo->remainBufNum  = s_tx_buf_remain;
        chipInfo->slotPeriodLen = 0;
        if ((SYNC == phy_config.init_cfg.deviceMode) || (SYNC_8710 == phy_config.init_cfg.deviceMode)) {
            for (int i = 0; i < phy_config.init_cfg.slotNum; i++) {
                if ((SLOT_TYPE_TX_BCN == phy_config.slot_cfg[i].slot_type) || (SLOT_TYPE_RX_BCN == phy_config.slot_cfg[i].slot_type) ||
                    (SLOT_TYPE_SCAN_BCN == phy_config.slot_cfg[i].slot_type)) {
                    chipInfo->slotPeriodLen += (bbu_ctrl.slot_ctx[i].time_len + revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
                } else {
                    chipInfo->slotPeriodLen += (bbu_ctrl.slot_ctx[i].time_len + revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_intv);
                }
            }
        }
    }

    return API_SUCCESS;
}

APIRet Tk86xxOpenRadio(void)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);
    PHY_ASSERT_PRINT_RET(s_phy_init, "### should init first!", API_FAILED);

    if ((SYNC == phy_config.init_cfg.deviceMode) || (SYNC_8710 == phy_config.init_cfg.deviceMode)) {
        tk2201_freq_set(phy_config.slot_cfg[0].freq, FREQ_TX_INIT);
        tk2201_freq_set(phy_config.slot_cfg[0].freq - RFU_TRX_FREQ_OFFSET, FREQ_RX_INIT);
        bbu_enable();
    } else {
        if (SLOT_TYPE_SCAN_BCN == phy_config.slot_cfg[0].slot_type) {
            bbu_enable();
        }
    }

    return API_SUCCESS;
}

APIRet Tk86xxCloseRadio(void)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    bbu_disable();
    g_slot_intr_cnt = 0;
    s_phy_init      = 0;

    rf_rx_close();
    rfu_ctrl.rf_rx_status = 0;
    rf_tx_close();
    rfu_ctrl.rf_tx_status = 0;

    pwr_manager_standby_mode();

    return API_SUCCESS;
}

UINT8 Tk86xxCheckStatus(Status *status)
{
    if (g_slot_intr_cnt > 0) {
        slot_index_info_t tmp_slot_info = s_slot_info_report;

        g_slot_intr_cnt--;

        /* 指定位置打印所有寄存器值 */
        if (0xff != regs_dump_pos && tmp_slot_info.slot_index == regs_dump_pos) {
            regs_dump_pos = 0xff;

            tk86xx_phy_regs_dump();
        }

        /* rssi 计算分为两段：时隙末尾的中断里读取必要的中间值， 耗时的计算放在这里*/
        if (SLOT_TYPE_RX_DATA == tmp_slot_info.slot_work_type) {
            bbu_ctrl.dbg_ctrl.data_rssi = bbu_data_rssi(tmp_slot_info.slot_index);
#ifndef MAC
            if (bbu_ctrl.dbg_ctrl.data_rssi > RSSI_MAX) {
                bbu_ctrl.dbg_ctrl.data_rssi = RSSI_MAX;
            }
#endif
            if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                bbu_ctrl.dbg_ctrl.bcn_rssi = bbu_bcn_rssi(); // 异步模式时，不会上报bcn时隙状态，只会上报rx时隙状态，故在此计算更新
            }
        } else if ((SLOT_TYPE_RX_BCN == tmp_slot_info.slot_work_type) || (SLOT_TYPE_SCAN_BCN == tmp_slot_info.slot_work_type)) {
            bbu_ctrl.dbg_ctrl.bcn_rssi = bbu_bcn_rssi();
        } else if (SLOT_TYPE_TX_DATA == tmp_slot_info.slot_work_type) {
            if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                g_slot_tx.tx_fsm = TX_FSM_IDLE;
                if (RATE_MODE_4 == bbu_ctrl.slot_ctx[1].rate_mode || RATE_MODE_5 == bbu_ctrl.slot_ctx[1].rate_mode) {
                    // 4,5实测，还需要多等2ms左右，接收端才处理完接收；
                    init_wait_timer((WaitTimer *)&my_timer, revisable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].data_hwdelay + BBU_ENABLE_DELAY + 2500);
                } else {
                    init_wait_timer((WaitTimer *)&my_timer, revisable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].data_hwdelay + BBU_ENABLE_DELAY);
                    // tk_printf("rate: %d, waittime: %d\r\n", bbu_ctrl.slot_ctx[1].rate_mode, my_timer.wait_duration);
                }
            }
        }

        if (status) {
            /* 返回时隙处理结果 */
            status->slotPeriodCnt = tmp_slot_info.frame_index;
            status->slotIdx       = tmp_slot_info.slot_index;
            status->slotIrq       = tmp_slot_info.slot_intr_type;
            if ((RX_DONE == tmp_slot_info.slot_intr_type) && (SLOT_TYPE_RX_DATA == tmp_slot_info.slot_work_type)) {
                if ((phy_config.init_cfg.addtlFuncMask & 0x1) || (phy_config.init_cfg.addtlFuncMask & 0x2)) {
                    uint16_t realDataLen = *((uint16_t *)&phy_rx_buf[s_rx_buf_sel][0]);
                    uint16_t addtlLen    = ((phy_config.init_cfg.addtlFuncMask & 0x1) ? 2 : 0) + ((phy_config.init_cfg.addtlFuncMask & 0x2) ? 2 : 0);
                    if (((phy_config.init_cfg.addtlFuncMask & 0x1) && (realDataLen + addtlLen > s_rx_data_len)) ||
                        ((phy_config.init_cfg.addtlFuncMask & 0x2) && (s_rx_data_crc != *((uint16_t *)(&phy_rx_buf[s_rx_buf_sel][0] + realDataLen + 2))))) {
                        TRACE_MSG(TRX_PRT_SW, "### len_mask.%d: r_l.%d addtl_l.%d | rx_l.%d\r\n", phy_config.init_cfg.addtlFuncMask & 0x01,
                                  realDataLen, addtlLen, s_rx_data_len);
                        TRACE_MSG(TRX_PRT_SW, "### crc_mask.%d: calc_crc.%X | rx_crc.%X\r\n", (phy_config.init_cfg.addtlFuncMask >> 1) & 0x01,
                                  s_rx_data_crc, *((uint16_t *)(&phy_rx_buf[s_rx_buf_sel][0] + realDataLen + 2)));

                        status->slotIrq = IDLE_DONE;
                        s_rx_data_len   = 0;
                    }
                }
            }

            /* 调试信息打印 */
            TRACE_MSG(FRM_PRT_SW, "\r\n-> slot_status: %d_%d:%d\r\n", tmp_slot_info.frame_index, tmp_slot_info.slot_index, status->slotIrq);
            if (SLOT_TYPE_RX_DATA == tmp_slot_info.slot_work_type) {
                if ((WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) && READ_BIT(g_print_mask, TRX_PRT_SW)) {
#if PHY_DEBUG
                    for (int i = 0; i < bbu_ctrl.dbg_ctrl.pkt_cnt; i++) {
                        TRACE_MSG(TRX_PRT_SW, "-> %d: crc.%d sf.%x\r\n", i, crc_record[i], sf_record[i]);
                    }
#endif
                    TRACE_MSG(TRX_PRT_SW, "-> bcnbits.%d steps.%d min.%d | pkt_byte.%d | rx_bytes.%d | cfo.%d\r\n",
                              bbu_rxbcn_bits_out(),
                              immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].byte_steps,
                              immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].min_bytes_per_pkt,
                              bbu_ctrl.dbg_ctrl.pkt_byte,
                              s_rx_data_len,
                              bbu_ctrl.dbg_ctrl.bcn_cfo);
                }

                TRACE_MSG(TRX_PRT_SW, "+data:%d -%3d | %s,pkt:%d,crc:%x%x,snr:%2d,rssi:%d,data(%d,%d):",
                          tmp_slot_info.frame_index,
                          tmp_slot_info.slot_index,
                          (0 == s_rx_slot_crc ? "s" : "f"),
                          bbu_ctrl.dbg_ctrl.pkt_cnt,
                          (uint32_t)((s_rx_slot_crc >> 32) & 0xFFFFFFFF), (uint32_t)(s_rx_slot_crc & 0xFFFFFFFF),
                          bbu_ctrl.dbg_ctrl.data_snr,
                          bbu_ctrl.dbg_ctrl.data_rssi,
                          s_rx_buf_sel, s_rx_data_len);
                if ((0 == s_rx_slot_crc) && (READ_BIT(g_print_mask, TRX_PRT_SW))) {
                    if (0x3f != g_print_mask) {
                        for (int i = 0; i < (s_rx_data_len > 20 ? 20 : s_rx_data_len); i++) {
                            TRACE_MSG(TRX_PRT_SW, "%02X", phy_rx_buf[s_rx_buf_sel][i]);
                        }
                    } else {
                        for (int i = 0; i < s_rx_data_len; i++) {
                            TRACE_MSG(TRX_PRT_SW, "%02X", phy_rx_buf[s_rx_buf_sel][i]);
                        }
                    }
                }
                TRACE_MSG(TRX_PRT_SW, ".\r\n");
            } else if ((SLOT_TYPE_RX_BCN == tmp_slot_info.slot_work_type) || (SLOT_TYPE_SCAN_BCN == tmp_slot_info.slot_work_type)) {
                if (gMacPrintMask && tmp_slot_info.slot_intr_type) {
                    tk_printf("RX_BCN:%d,%d,%d,%d\r\n", tmp_slot_info.frame_index, bbu_ctrl.dbg_ctrl.bcn_rssi,
                              bbu_ctrl.dbg_ctrl.bcn_snr, bbu_ctrl.dbg_ctrl.bcn_cfo);
                }
                TRACE_MSG(TRX_PRT_SW, "+bcn :%d -%3d | %s,snr:%d,cfo:%d,rssi:%d",
                          tmp_slot_info.frame_index,
                          tmp_slot_info.slot_index,
                          (RX_DONE == tmp_slot_info.slot_intr_type ? "s" : "f"),
                          bbu_ctrl.dbg_ctrl.bcn_snr,
                          bbu_ctrl.dbg_ctrl.bcn_cfo, //(INTR_OPERATION_SUCCESS == info->slot_intr_status ? bbu_ctrl.dbg_ctrl.bcn_cfo : bbu_bcn_2_1_cfo()),
                          bbu_ctrl.dbg_ctrl.bcn_rssi);
                // TRACE_MSG(TRX_PRT_SW, ",gcode:0x%x", bbu_ctrl.dbg_ctrl.rf_gain_code);
                if (0 == s_rx_slot_crc) {
                    TRACE_MSG(TRX_PRT_SW, ",data:%02X\r\n", phy_rx_buf[s_rx_buf_sel][0]);
                } else {
                    TRACE_MSG(TRX_PRT_SW, ".\r\n");
                }
            }
        }

        if (WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) {
            /* 缓存数据发送 */
            if ((g_slot_tx.tx_fsm == TX_FSM_READY) || (g_slot_tx.tx_fsm == TX_FSM_IDLE)) {
                uint8_t *data;
                uint16_t data_len;
                get_tx_data(0, &data, &data_len);
                if (data_len > 0) {
                    tk86xx_phy_data_transmit(0, data, data_len);
                } else if (tmp_slot_info.slot_index + 1 != phy_config.init_cfg.slotNum) {
                    uint8_t tx_slot_idx;
                    if (tmp_slot_info.slot_index + 2 == phy_config.init_cfg.slotNum) {
                        tx_slot_idx = (tmp_slot_info.slot_index + 3) % phy_config.init_cfg.slotNum;
                    } else {
                        tx_slot_idx = (tmp_slot_info.slot_index + 2) % phy_config.init_cfg.slotNum;
                    }
                    if (tx_slot_idx > 0) {
                        get_tx_data(tx_slot_idx, &data, &data_len);
                        if (data_len > 0) {
                            tk86xx_phy_data_transmit(0, data, data_len);
                        }
                    }
                }
            }
        }

        return 1;
    } else {
        // todo 监控时隙流转，主动恢复
        if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
            if (non_blocking_wait((WaitTimer *)&my_timer) && (g_slot_tx.tx_fsm == TX_FSM_IDLE)) {
                uint8_t *data;
                uint16_t data_len;

                get_tx_data(1, &data, &data_len);
                if (data_len > 0) {
                    tk86xx_phy_data_transmit(0, data, data_len);
                }
            } else {
                // 如果定时器未超时，继续等待
            }
        }

        static uint8_t current_channel = 0; // 用于跟踪当前处理的频道
        static uint8_t current_times   = 0; // 用于跟踪当前处理的次数
        bool           loop_executed   = false;

        if (bbu_ctrl.lbt_param.times > 0 && current_channel < bbu_ctrl.lbt_param.chanNum) {
            loop_executed = true;
            int16_t tmp_rssi;
            tk86xx_phy_channel_listen(
                bbu_ctrl.lbt_param.freq + bbu_ctrl.lbt_param.chan[current_channel] * bbu_ctrl.lbt_param.freq_inter,
                bbu_ctrl.lbt_param.listen_mode,
                bbu_ctrl.lbt_param.start,
                bbu_ctrl.lbt_param.end,
                &tmp_rssi);

            if (current_times == 0) {
                bbu_ctrl.lbt_param.rssi[current_channel] = (int)tmp_rssi;
            } else {
                if (tmp_rssi > bbu_ctrl.lbt_param.rssi[current_channel]) {
                    bbu_ctrl.lbt_param.rssi[current_channel] = (int)tmp_rssi;
                }
            }

            current_channel++; // 处理下一个频道

            if (current_channel >= bbu_ctrl.lbt_param.chanNum) {
                current_channel = 0; // 重置频道计数器
                current_times++;     // 增加处理次数
                if (current_times >= bbu_ctrl.lbt_param.times) {
                    bbu_ctrl.lbt_param.times = 0; // 所有次数处理完后设置 times 为 0
                }
            }
        }

        if (loop_executed && bbu_ctrl.lbt_param.times == 0) {
            status->slotIrq = SCAN_CHAN_DONE;
            bbu_agc_init(1);
            current_channel = 0;
            current_times   = 0;
            return 1;
        }

        return 0;
    }
}

UINT16 Tk86xxRcvData(UINT8 *buf, UINT16 bufLen, SignalQuality *signalQuality)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    uint16_t data_len = 0;
    if ((s_rx_data_len > 0) && (s_rx_data_len <= BBU_TRX_MAX)) {
        if (0 == s_rx_slot_crc) {
            if (SLOT_TYPE_RX_BCN != s_slot_info_report.slot_work_type) {
                uint16_t offset = 0;
                if (phy_config.init_cfg.addtlFuncMask & 0x1) {
                    offset   = 2;
                    data_len = *((uint16_t *)&phy_rx_buf[s_rx_buf_sel][0]);
                } else {
                    if (((SYNC == phy_config.init_cfg.deviceMode) || (SYNC_8710 == phy_config.init_cfg.deviceMode)) &&
                        (SLOT_LEN_BYTE == phy_config.slot_cfg[s_slot_info_report.slot_index].len_type)) {
                        data_len = phy_config.slot_cfg[s_slot_info_report.slot_index].len_value;
                    } else {
                        data_len = ((s_rx_data_len > MAX_DATA_LENGTH) ? MAX_DATA_LENGTH : s_rx_data_len);
                    }
                }
                TRACE_MSG(API_PRT_SW, " -> data_len.%d buf_len.%d\r\n", data_len, bufLen);
                if (bufLen >= data_len) {
                    uint16_t crc_offset = (phy_config.init_cfg.addtlFuncMask & 0x2) ? 2 : 0;
                    if ((WAKEUP_DATA_INIT == s_wakeup_data_state) && (3 == pwr_manager_startup_mode_get()) &&
                        (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) &&
                        (phy_config.init_cfg.addtlFuncMask & 0x1) && (data_len > (offset + crc_offset + 1))) {
                        uint8_t peer_wakeup_id  = phy_rx_buf[s_rx_buf_sel][data_len + offset + crc_offset];
                        uint8_t local_wakeup_id = pwr_manager_wakeup_id_get();
                        if (0 == peer_wakeup_id) {
                            local_wakeup_id = 0;
                        } else if (peer_wakeup_id % 32 == 0) {
                            local_wakeup_id = local_wakeup_id / 32 * 32;
                        }
                        if ((s_rx_data_len > (data_len + offset + crc_offset)) && (peer_wakeup_id != local_wakeup_id)) {
                            data_len = 0;
                            wakeup_config_t wakeup_param;
                            ao_wakeup_param_get(&wakeup_param);
                            SleepCfg sleepCfg = {.gpioSrcCfg.pinIdx    = (uint8_t)wakeup_param.wakeup_source,
                                                 .gpioSrcCfg.trigLevel = wakeup_param.io_level,
                                                 .timerSrcCfg.timer    = wakeup_param.timer_time,
                                                 .timerSrcCfg.clkSrc   = CLK_RC,
                                                 .wORCfg.mode          = wakeup_param.wireless_mode,
                                                 .wORCfg.id            = wakeup_param.wakeup_id,
                                                 .wORCfg.freq          = wakeup_param.freq - PHY_FREQ_OFFSET,
                                                 .wORCfg.period        = wakeup_param.period};
                            if ((sleepCfg.gpioSrcCfg.pinIdx > 0) && (wakeup_param.timer_time > 0)) {
                                sleepCfg.wakeUpSrc = WAKEUP_GPIO_TIMER_WIRELESS;
                            } else if (sleepCfg.gpioSrcCfg.pinIdx > 0) {
                                sleepCfg.wakeUpSrc = WAKEUP_GPIO_WIRELESS;
                            } else if (wakeup_param.timer_time > 0) {
                                sleepCfg.wakeUpSrc = WAKEUP_TIMER_WIRELESS;
                            } else {
                                sleepCfg.wakeUpSrc = WAKEUP_WIRELESS;
                            }
                            Tk86xxSleep(&sleepCfg);
                        } else {
                            memcpy(buf, (uint8_t *)&phy_rx_buf[s_rx_buf_sel][0] + offset, data_len);
                        }
                    } else {
                        memcpy(buf, (uint8_t *)&phy_rx_buf[s_rx_buf_sel][0] + offset, data_len);
                    }
                    if (signalQuality) {
                        signalQuality->rssi = bbu_ctrl.dbg_ctrl.data_rssi + gRssiOffset;
                        signalQuality->snr  = bbu_ctrl.dbg_ctrl.data_snr;
                        signalQuality->cfo  = bbu_ctrl.dbg_ctrl.bcn_cfo;
                    }
                } else {
                    data_len = 0;
                }
            } else {
                data_len = 1;
                memcpy(buf, (uint8_t *)&phy_rx_buf[s_rx_buf_sel][0], data_len);
                if (signalQuality) {
                    signalQuality->rssi = bbu_ctrl.dbg_ctrl.bcn_rssi + gRssiOffset;
                    signalQuality->snr  = bbu_ctrl.dbg_ctrl.bcn_snr;
                    signalQuality->cfo  = bbu_ctrl.dbg_ctrl.bcn_cfo;
                }
            }
        }
    }
    s_rx_data_len = 0;
    if (WAKEUP_DATA_INIT == s_wakeup_data_state) {
        s_wakeup_data_state = WAKEUP_DATA_IDLE;
    }

    return data_len;
}

APIRet Tk86xxSendData(UINT8 slotIdx, UINT8 *data, UINT16 len)
{
    APIRet   ret          = API_FAILED;
    uint16_t addtlFuncLen = ((phy_config.init_cfg.addtlFuncMask & 0x1) ? 2 : 0) + ((phy_config.init_cfg.addtlFuncMask & 0x2) ? 2 : 0);

    if ((phy_config.init_cfg.addtlFuncMask & 0x10)) {
        if ((len > 0) && (len <= MAX_DATA_LENGTH) && (len + addtlFuncLen <= 1536)) {
            uint16_t crc = 0;
            if (phy_config.init_cfg.addtlFuncMask & 0x2) {
                crc = calc_crc16(CRC16_VALUE_INIT, data, len);
            }
            direct_send(slotIdx, data, len, crc);
            ret = API_SUCCESS;
        }
    } else {
        int free_tx_buf_idx = find_free_tx_buf();
        if ((len > 0) && (free_tx_buf_idx >= 0)) {
            uint16_t crc = 0;
            if (phy_config.init_cfg.addtlFuncMask & 0x2) {
                crc = calc_crc16(CRC16_VALUE_INIT, data, len);
            }
            if (ASYN == phy_config.init_cfg.deviceMode) {
                if ((len <= MAX_DATA_LENGTH) && (len + addtlFuncLen <= 1536)) {
                    fill_tx_buf(free_tx_buf_idx, 1, data, len, crc);
                    ret = API_SUCCESS;
                }
            } else {
                if ((0 == slotIdx) && ((g_slot_tx.tx_fsm == TX_FSM_READY) || (g_slot_tx.tx_fsm == TX_FSM_IDLE)) &&
                    (s_tx_buf_remain == *((uint16_t *)(&s_tx_buf_poll[0])))) {
                    direct_send_tx_buf(free_tx_buf_idx, data, len, crc);
                    ret = API_SUCCESS;
                } else if ((0 == slotIdx) ||
                           ((slotIdx < phy_config.init_cfg.slotNum) && (SLOT_TYPE_TX_DATA == phy_config.slot_cfg[slotIdx].slot_type) &&
                            (len + addtlFuncLen <= phy_config.slot_cfg[slotIdx].len_value))) {
                    fill_tx_buf(free_tx_buf_idx, slotIdx, data, len, crc);
                    ret = API_SUCCESS;
                }
            }
        }
    }
    s_wakeup_data_state = WAKEUP_DATA_IDLE;

    return ret;
}

APIRet Tk86xxSleep(SleepCfg *sleepCfg)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    if (0 != sleep_config_check(sleepCfg)) {
        return API_FAILED;
    }

    /* 频点配置默认偏移8kHz */
    sleepCfg->wORCfg.freq += PHY_FREQ_OFFSET;

    sleep_config_set(sleepCfg);

    return API_SUCCESS;
}

APIRet Tk86xxWakeUp(WORCfg *wORCfg)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    PHY_ASSERT_PRINT_RET(((wORCfg->mode >= WOR_MODE_MIN) && (wORCfg->mode <= WOR_MODE_MAX)), "### wor mode error!", API_FAILED);
    PHY_ASSERT_PRINT_RET(((wORCfg->id >= WOR_ID_MIN) && (wORCfg->id <= WOR_ID_MAX)), "### wor id error!", API_FAILED);
    PHY_ASSERT_PRINT_RET(((wORCfg->freq >= WORK_FREQ_MIN) && (wORCfg->freq <= WORK_FREQ_MAX)), "### wor freq error!", API_FAILED);
    PHY_ASSERT_PRINT_RET((wORCfg->period > 0), "### wor period error while using wakeUpSrc wireless!", API_FAILED);

    bbu_disable();
    g_slot_intr_cnt = 0;
    s_phy_init      = 0;

    s_wakeup_flag       = WAKEUP_FSM_AWAKEN;
    s_wakeup_data_state = WAKEUP_DATA_SEND;
    s_wakeup_data_id    = wORCfg->id;

    bbu_init();
    bbu_wakeup_bcn_set(WAKEUP_MASTER, wORCfg->mode, wORCfg->id, (wORCfg->freq + PHY_FREQ_OFFSET), wORCfg->period);
    bbu_pn_init(bbu_param.bcn_mode);
    bbu_txbcn_init(bbu_param.bcn_mode);
    bbu_enable();

    return API_SUCCESS;
}

APIRet Tk86xxScanChan(UINT32 freq, ScanMode scanMode, UINT8 times, UINT16 *chan, UINT16 chanNum)
{
    uint32_t    freq_inter = 0;
    listen_bw_e listen_mode;
    uint8_t     start;
    uint8_t     end;

    if ((chanNum == 0) || (chanNum > TK86XX_SCAN_CHAN_MAX)) {
        return API_FAILED;
    }
    /* 频点配置默认偏移8kHz */
    freq += PHY_FREQ_OFFSET;

    if (scanMode == SCAN_MODE_0 || scanMode == SCAN_MODE_1 || scanMode == SCAN_MODE_2) {
        freq_inter  = 0;
        listen_mode = LISTEN_BW_1;
    } else if (scanMode == SCAN_MODE_3) {
        freq_inter  = 31250;
        listen_mode = LISTEN_BW_2;
    } else if (scanMode == SCAN_MODE_4) {
        freq_inter  = 100000;
        listen_mode = LISTEN_BW_3;
    } else if (scanMode == SCAN_MODE_5) {
        freq_inter  = 250000;
        listen_mode = LISTEN_BW_4;
    }

    if (scanMode == SCAN_MODE_0) {
        start = 14;
        end   = 17;
    } else if (scanMode == SCAN_MODE_1) {
        start = 12;
        end   = 18;
    } else if (scanMode == SCAN_MODE_2) {
        start = 9;
        end   = 22;
    } else if (scanMode == SCAN_MODE_3) {
        start = 4;
        end   = 11;
    } else if (scanMode == SCAN_MODE_4) {
        start = 2;
        end   = 5;
    } else if (scanMode == SCAN_MODE_5) {
        start = 1;
        end   = 2;
    }

    if (bbu_rf_init_mark == 0) {
        bbu_init();
        rf_init();
    } else if ((bbu_rf_init_mark & (1 << 0)) && !(bbu_rf_init_mark & (1 << 1))) {
        rf_init();
    } else if (!(bbu_rf_init_mark & (1 << 0)) && (bbu_rf_init_mark & (1 << 1))) {
        bbu_init();
    }

    bbu_pn_init(listen_mode + 20);
    bbu_rxbcn_init(listen_mode + 20);
    bbu_agc_init(0);

    s_slot_info_report.slot_intr_type = IDLE_DONE;

    bbu_ctrl.lbt_param.chanNum     = chanNum;
    bbu_ctrl.lbt_param.end         = end;
    bbu_ctrl.lbt_param.start       = start;
    bbu_ctrl.lbt_param.freq_inter  = freq_inter;
    bbu_ctrl.lbt_param.freq        = freq;
    bbu_ctrl.lbt_param.listen_mode = listen_mode;
    bbu_ctrl.lbt_param.times       = times;
    memcpy(bbu_ctrl.lbt_param.chan, chan, chanNum * sizeof(UINT16));

    return API_SUCCESS;
}

UINT16 Tk86xxGetScanChanResult(int *rssi, UINT16 rssiNum)
{
    if (rssi && (rssiNum >= bbu_ctrl.lbt_param.chanNum)) {
        memcpy(rssi, bbu_ctrl.lbt_param.rssi + gRssiOffset, bbu_ctrl.lbt_param.chanNum * sizeof(int));
    }
    return bbu_ctrl.lbt_param.chanNum;
}

APIRet Tk86xxGetSignalQuality(SignalQuality *bcnQuality, SignalQuality *dataQuality)
{
    if (NULL != bcnQuality) {
        bcnQuality->rssi = bbu_ctrl.dbg_ctrl.bcn_rssi + gRssiOffset;
        bcnQuality->snr  = bbu_ctrl.dbg_ctrl.bcn_snr;
        bcnQuality->cfo  = bbu_ctrl.dbg_ctrl.bcn_cfo;
    }

    if (NULL != dataQuality) {
        dataQuality->rssi = bbu_ctrl.dbg_ctrl.data_rssi + gRssiOffset;
        dataQuality->snr  = bbu_ctrl.dbg_ctrl.data_snr;
        dataQuality->cfo  = bbu_ctrl.dbg_ctrl.bcn_cfo;
    }

    return API_SUCCESS;
}

APIRet Tk86xxTestMode(TestMode testMode, TestCfg *testCfg)
{
    TRACE_MSG(API_PRT_SW, "%s: mode.%d\r\n", __func__, testMode);

    if (SINGLE_TONE == testMode) {
        PHY_ASSERT_PRINT_RET(testCfg, "### testCfg NULL!", API_FAILED);
        PHY_ASSERT_PRINT_RET(((testCfg->singleToneCfg.freq >= WORK_FREQ_MIN) && (testCfg->singleToneCfg.freq <= WORK_FREQ_MAX)), "### freq invalid!", API_FAILED);
        PHY_ASSERT_PRINT_RET(((testCfg->singleToneCfg.txPower >= N40_DBM) && (testCfg->singleToneCfg.txPower <= P20_DBM)), "### txp invalid!", API_FAILED);

        /* 频点配置默认偏移8kHz */
        testCfg->singleToneCfg.freq += PHY_FREQ_OFFSET;
        txtone_set(1, testCfg->singleToneCfg.freq, 0, testCfg->singleToneCfg.txPower);

        return API_SUCCESS;
    } else {
        uint8_t       mode  = (uint8_t)testMode;
        union bcn_6_u bcn_6 = {.data = 0};

        switch (mode) {
            case 0x10:
                if (testCfg) {
                    tk86xx_phy_printmask_set(testCfg->singleToneCfg.freq);
                }
                break;
            case 0x11:
                if (testCfg->singleToneCfg.freq > 31) {
                    bbu_ctrl.dbg_ctrl.bcn_bits_filter_en = 0;
                    bcn_6.data                           = register_read((uint32_t)&BBU_RXTOP->bcn_6);
                    bcn_6.b.bcn_bit_mask                 = 0xff00;
                } else {
                    bbu_ctrl.dbg_ctrl.bcn_bits_filter_en = 1;
                    bbu_ctrl.dbg_ctrl.bcn_bits_filter    = testCfg->singleToneCfg.freq & 0xff;
                    bcn_6.data                           = register_read((uint32_t)&BBU_RXTOP->bcn_6);
                    bcn_6.b.bcn_bit_mask                 = bbu_ctrl.dbg_ctrl.bcn_bits_filter;
                }
                register_write((uint32_t)&BBU_RXTOP->bcn_6, bcn_6.data);
                break;
            default:
                break;
        }

        return API_FAILED;
    }
}

APIRet Tk86xxCascadeSync(UINT8 pinIdx, CascadeSync cascadeSync)
{
    TRACE_MSG(API_PRT_SW, "%s:pin.%d,ctrl.%d\r\n", __func__, pinIdx, cascadeSync);

    if ((pinIdx > 7) || (cascadeSync < CASCADE_IN_EN) || (cascadeSync > CASCADE_OUT_DIS)) {
        return API_FAILED;
    } else {
        if (CASCADE_IN_EN == cascadeSync) {
            iomux_set(pinIdx, IOMUX_TS);
            gpio_init(GPIOA, &(gpio_init_t){.pin = pinIdx, .dir = GPIO_DIR_IN, .pull = GPIO_PULL_DOWN});
            bbu_ts_ctrl(cascadeSync);
            tssync_prepare();
        } else if (CASCADE_OUT_EN == cascadeSync) {
            iomux_set(pinIdx, IOMUX_TS);
            gpio_init(GPIOA, &(gpio_init_t){.pin = pinIdx, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN});
        } else if (CASCADE_IN_DIS == cascadeSync) {
            bbu_ts_ctrl((enum ts_ctrl_e)cascadeSync);
            iomux_set(pinIdx, IOMUX_GPIO);
        } else {
            bbu_ts_ctrl((enum ts_ctrl_e)cascadeSync);
            iomux_set(pinIdx, IOMUX_GPIO);
        }
        bbu_ctrl.ts_ctrl = (enum ts_ctrl_e)cascadeSync;

        return API_SUCCESS;
    }
}

APIRet Tk86xxSetReg(UINT32 regAddr, UINT32 regValue)
{
    register_write(regAddr, regValue);

    return API_SUCCESS;
}

APIRet Tk86xxICTCtrl(ICTCtrlMode ctrlMode, ICTCtrlCfg *ctrlCfg)
{
    switch (ctrlMode) {
        case SET_FREQ_OFFSET: {
            /* 频点配置默认偏移8kHz */
            ctrlCfg->freqOffsetCfg.freq += PHY_FREQ_OFFSET;
            rfu_ctrl.offset_ppm = (int32_t)ctrlCfg->freqOffsetCfg.offset * 16 / (int32_t)(ctrlCfg->freqOffsetCfg.freq / 1000000);
            mem_phy_set();

            return API_SUCCESS;
        }
        case SET_MAX_POWER_OFFSET: {
            uint16_t powerTable[61][3];
            tk2201_tx_gain_lut_get((uint16_t **)powerTable);
            switch (ctrlCfg->powerOffsetCfg.offset) {
                case 4: {
                    powerTable[0][0] = 0x1D;
                    powerTable[0][1] = 0x8000;
                    powerTable[0][2] = 0xFFF;
                    break;
                }
                case 3: {
                    powerTable[0][0] = 0x1E;
                    powerTable[0][1] = 0x200;
                    powerTable[0][2] = 0xEFF;
                    break;
                }
                case 2: {
                    powerTable[0][0] = 0x1F;
                    powerTable[0][1] = 0x100;
                    powerTable[0][2] = 0xEFF;
                    break;
                }
                case 1: {
                    powerTable[0][0] = 0x1F;
                    powerTable[0][1] = 0x100;
                    powerTable[0][2] = 0xCFF;
                    break;
                }
                case -1: {
                    powerTable[0][0] = 0x1A;
                    powerTable[0][1] = 0x2000;
                    powerTable[0][2] = 0xC0E;
                    break;
                }
                case -2: {
                    powerTable[0][0] = 0x1E;
                    powerTable[0][1] = 0x1000;
                    powerTable[0][2] = 0xC0E;
                    break;
                }
                case -3: {
                    powerTable[0][0] = 0x18;
                    powerTable[0][1] = 0x100;
                    powerTable[0][2] = 0xCCF;
                    break;
                }
                case -4: {
                    powerTable[0][0] = 0x1D;
                    powerTable[0][1] = 0x800;
                    powerTable[0][2] = 0xC0E;
                    break;
                }
                default: {
                    powerTable[0][0] = 0x1C;
                    powerTable[0][1] = 0x4000;
                    powerTable[0][2] = 0xC0E;
                    break;
                }
            }
            tk2201_tx_gain_lut_set((uint16_t **)powerTable);
            mem_phy_set();

            return API_SUCCESS;
        }
        case SET_ALL_POWER_OFFSET: {
            tk2201_tx_gain_lut_set((uint16_t **)ctrlCfg->powerTable);
            mem_phy_set();

            return API_SUCCESS;
        }
        case SET_RF_SWITCH: {
            if ((ctrlCfg->rfSwitchCfg.pin1Num > 7) || (ctrlCfg->rfSwitchCfg.pin2Num > 7) || (ctrlCfg->rfSwitchCfg.pin1TxState > 1) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 4) || (ctrlCfg->rfSwitchCfg.pin1Num == 5) || (ctrlCfg->rfSwitchCfg.pin2Num == 4) || (ctrlCfg->rfSwitchCfg.pin2Num == 5) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 0 && (ctrlCfg->rfSwitchCfg.pin2Num == 3 || ctrlCfg->rfSwitchCfg.pin2Num == 6)) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 1 && (ctrlCfg->rfSwitchCfg.pin2Num == 4 || ctrlCfg->rfSwitchCfg.pin2Num == 7)) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 2 && ctrlCfg->rfSwitchCfg.pin2Num == 5) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 3 && (ctrlCfg->rfSwitchCfg.pin2Num == 0 || ctrlCfg->rfSwitchCfg.pin2Num == 6)) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 4 && (ctrlCfg->rfSwitchCfg.pin2Num == 1 || ctrlCfg->rfSwitchCfg.pin2Num == 7)) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 5 && ctrlCfg->rfSwitchCfg.pin2Num == 2) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 6 && (ctrlCfg->rfSwitchCfg.pin2Num == 0 || ctrlCfg->rfSwitchCfg.pin2Num == 3)) ||
                (ctrlCfg->rfSwitchCfg.pin1Num == 7 && (ctrlCfg->rfSwitchCfg.pin2Num == 1 || ctrlCfg->rfSwitchCfg.pin2Num == 4))) {
                return API_FAILED;
            } else {
                tk2201_rf_switch_set(ctrlCfg->rfSwitchCfg.pin1Num, ctrlCfg->rfSwitchCfg.pin2Num, ctrlCfg->rfSwitchCfg.pin1TxState);
                mem_phy_set();

                return API_SUCCESS;
            }
        }
        case GET_FREQ_OFFSET: {
            ctrlCfg->freqOffsetCfg.freq   = phy_config.slot_cfg[0].freq - PHY_FREQ_OFFSET;
            ctrlCfg->freqOffsetCfg.offset = rfu_ctrl.offset_ppm * (int32_t)(phy_config.slot_cfg[0].freq / 1000000) / 16;

            return API_SUCCESS;
        }
        case GET_MAX_POWER_OFFSET: {
            uint16_t powerTable[61][3];
            tk2201_tx_gain_lut_get((uint16_t **)powerTable);
            if ((powerTable[0][0] == 0x1D) && (powerTable[0][1] == 0x8000) && (powerTable[0][2] == 0xFFF)) {
                ctrlCfg->powerOffsetCfg.offset = 4;
            } else if ((powerTable[0][0] == 0x1E) && (powerTable[0][1] == 0x200) && (powerTable[0][2] == 0xEFF)) {
                ctrlCfg->powerOffsetCfg.offset = 3;
            } else if ((powerTable[0][0] == 0x1F) && (powerTable[0][1] == 0x100) && (powerTable[0][2] == 0xEFF)) {
                ctrlCfg->powerOffsetCfg.offset = 2;
            } else if ((powerTable[0][0] == 0x1F) && (powerTable[0][1] == 0x100) && (powerTable[0][2] == 0xCFF)) {
                ctrlCfg->powerOffsetCfg.offset = 1;
            } else if ((powerTable[0][0] == 0x1A) && (powerTable[0][1] == 0x2000) && (powerTable[0][2] == 0xC0E)) {
                ctrlCfg->powerOffsetCfg.offset = -1;
            } else if ((powerTable[0][0] == 0x1E) && (powerTable[0][1] == 0x1000) && (powerTable[0][2] == 0xC0E)) {
                ctrlCfg->powerOffsetCfg.offset = -2;
            } else if ((powerTable[0][0] == 0x18) && (powerTable[0][1] == 0x100) && (powerTable[0][2] == 0xCCF)) {
                ctrlCfg->powerOffsetCfg.offset = -3;
            } else if ((powerTable[0][0] == 0x1D) && (powerTable[0][1] == 0x800) && (powerTable[0][2] == 0xC0E)) {
                ctrlCfg->powerOffsetCfg.offset = -4;
            } else {
                ctrlCfg->powerOffsetCfg.offset = 0;
            }

            return API_SUCCESS;
        }
        case GET_ALL_POWER_OFFSET: {
            tk2201_tx_gain_lut_get((uint16_t **)ctrlCfg->powerTable);

            return API_SUCCESS;
        }
        case GET_RF_SWITCH: {
            tk2201_rf_switch_get(&ctrlCfg->rfSwitchCfg.pin1Num, &ctrlCfg->rfSwitchCfg.pin2Num, &ctrlCfg->rfSwitchCfg.pin1TxState);

            return API_SUCCESS;
        }
        default: {
            return API_FAILED;
        }
    }
}

APIRet Tk86xxOtaFlashWrite(UINT32 addr, UINT8 *data, UINT16 len)
{
    // 首包将flash 128K指定区域全部擦除
    if (addr == 0) {
        flash_ota_code_save_zone_erase();
    }

    flash_ota_code_save_zone_write(addr, data, len);
    return API_SUCCESS;
}

APIRet Tk86xxOtaStatusCtrl(VerInfo *verInfo)
{
    // 创建一个缓冲区，用于存储结构体数据
    uint8_t buf[sizeof(VerInfo)];

    if (flash_ota_code_save_zone_crc(verInfo->crc, verInfo->verLen) == -1) {
        return API_FAILED;
    } else {
        flash_ota_param_read(buf, sizeof(VerInfo));

        // 将读取到的版本信息拷贝到 VerInfo 结构体中
        VerInfo *currentVerInfo      = (VerInfo *)buf;
        currentVerInfo->verStatus    = verInfo->verStatus;
        currentVerInfo->verLen       = verInfo->verLen;
        currentVerInfo->updateVerNum = verInfo->updateVerNum;
        currentVerInfo->crc          = verInfo->crc;

        // 将缓冲区数据写入到flash
        flash_ota_param_zone_write(buf, sizeof(VerInfo));
        return API_SUCCESS;
    }
}

/***************************** phy loc api ********************************/
static int tk86xx_phy_data_transmit(uint32_t tx_slot_index, uint8_t *data, uint16_t len)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);
    PHY_ASSERT_PRINT_RET(s_phy_init, "### should init first!", -1);

    if (ASYN == phy_config.init_cfg.deviceMode) {
        PHY_ASSERT_PRINT_RET(SLOT_TYPE_TX_BCN == phy_config.slot_cfg[0].slot_type, "### a send frame is needed while async mode!", -1);
        PHY_ASSERT_PRINT_RET(data, "### no data to send!", -1);
        PHY_ASSERT_PRINT_RET(len <= BBU_TRX_MAX, "### data len overflow!", -52);

        /* 根据发送字节长度，更新 slot cfg，主要是包块配置 */
        phy_config.slot_cfg[1].len_type  = SLOT_LEN_BYTE;
        phy_config.slot_cfg[1].len_value = len;
        slot_config_set(1, (slot_attr_t *)&phy_config.slot_cfg[1]);

        PHY_ASSERT_PRINT_RET(immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].max_bytes_per_pkt >= bbu_ctrl.slot_ctx[1].pkt_byte, "### pkt_byte error!", -1);
        bbu_ctrl.bcn_bits = (immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].max_bytes_per_pkt - bbu_ctrl.slot_ctx[1].pkt_byte) / immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].byte_steps;

        TRACE_MSG(TRX_PRT_SW, "-> pkt_byte.%d | min.%d steps.%d bcnbits.%d\r\n", bbu_ctrl.slot_ctx[1].pkt_byte,
                  immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].min_bytes_per_pkt,
                  immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].byte_steps,
                  bbu_ctrl.bcn_bits);

        /* 填充待发送数据 */
        // 提前填入部分数据，剩余的在txbuf_isr中pingpong发送
        // 一定得在slot_config_set之后才能调用! 否则包块参数不对，导致填充错误 */
#if TX_DATA_FILL_ZERO
        // 补零，则调整为按满载长度发，并将剩余部分置0
        memcpy((uint8_t *)g_slot_tx.tx_buf, data, len);
        memset((uint8_t *)(g_slot_tx.tx_buf + len), 0, (bbu_ctrl.slot_ctx[1].pkt_byte * bbu_ctrl.slot_ctx[1].pkt_block - len));
        len                       = bbu_ctrl.slot_ctx[1].pkt_byte * bbu_ctrl.slot_ctx[1].pkt_block;
        bbu_ctrl.remaining_tx_len = txdata_send(1, (uint8_t *)g_slot_tx.tx_buf, len);
#else
        bbu_ctrl.remaining_tx_len = txdata_send(1, data, len);
#endif

        g_slot_tx.tx_fsm = TX_FSM_READY;

#ifdef SLOT_CIRCULATION_DEBUG
        INDICATE_PIN_LOW;
#endif
        bbu_enable();
#ifdef SLOT_CIRCULATION_DEBUG
        INDICATE_PIN_HIGH;
#endif
    } else {
#ifdef SLOT_CIRCULATION_DEBUG
        INDICATE_PIN_LOW;
#endif

        PHY_ASSERT_PRINT_RET(data, "### no data to send!", -1);
        PHY_ASSERT_PRINT_RET(len <= BBU_TRX_MAX, "### data len overflow!", -52);

        if (s_slot_info_report.frame_index < 1) {
            return 2; // 在时隙模式下，用于提示接收端处于未同步的状态，却要发送数据
        } else {
            slot_pos_t pos_send = {0};

            if ((0 == tx_slot_pos_find(tx_slot_index, &pos_send)) &&
                (0 == tx_slot_data_cache(pos_send, data, len))) {
#ifdef SLOT_CIRCULATION_DEBUG
                INDICATE_PIN_HIGH;
#endif
                return 0;
            } else {
#ifdef SLOT_CIRCULATION_DEBUG
                INDICATE_PIN_HIGH;
#endif
                return -1;
            }
        }
    }

    return 0;
}

static int tk86xx_phy_channel_listen(uint32_t center_freq, listen_bw_e bw, uint8_t start_cnt, uint8_t end_cnt, int16_t *rssi)
{
    uint8_t  lbt_mode = bw + 20;
    uint32_t slot_us  = 5098;
    uint32_t cnt      = 0;
    uint32_t cnt_max  = 40;

    switch (bw) {
        case LISTEN_BW_1: {
            slot_us += 200000;
            cnt_max = 100;
            break;
        }
        case LISTEN_BW_2: {
            slot_us += 32000;
            cnt_max = 10;
            break;
        }
        case LISTEN_BW_3: {
            slot_us += 16000;
            cnt_max = 5;
            break;
        }
        case LISTEN_BW_4: {
            slot_us += 8000;
            cnt_max = 3;
            break;
        }
        default: {
            slot_us += 131000;
            cnt_max = 40;
            break;
        }
    }

    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    if (bw > LISTEN_BW_4 || NULL == rssi) {
        return -1;
    }

    bbu_disable();
    s_phy_init = 0;

    bbu_ctrl.frame_cnt             = 1;
    bbu_ctrl.slot_num              = 1;
    bbu_ctrl.slot_ctx[0].slot_type = SLOT_TYPE_SCAN_BCN;
    bbu_ctrl.slot_ctx[0].freq      = center_freq;
    bbu_ctrl.slot_ctx[0].time_len  = slot_us;

    bbu_param.bcn_mode  = lbt_mode;
    bbu_param.bcn_lbt_s = start_cnt;
    bbu_param.bcn_lbt_e = end_cnt;
    lbt_enable_mark     = 1;
    TRACE_MSG(WAKEUP_PRT_SW, "-> lbt_mode.%d bcn_mode.%d, freq.%u, slot_us.%d\r\n",
              lbt_mode, bbu_param.bcn_mode, center_freq, bbu_ctrl.slot_ctx[0].time_len);
    bbu_nosyncin_set(1);

    bbu_enable();

    while (lbt_enable_mark <= 1 && cnt++ < cnt_max) {
        delay_ms(1);
    }

    if (cnt >= cnt_max) {
        TRACE_MSG(API_PRT_SW, "### listen timeout!\r\n");
    }

    // 注意不要清零，测量超时的情况下（对应未产生bcn_isr，原因未知），则取上次测量结果
    *rssi = lbt_bcn_rssi;

    bbu_disable();
    rf_rx_close();

    rfu_ctrl.rf_rx_status = 0;
    phy_param_init();

    lbt_enable_mark = 0;

    return 0;
}

static int tk86xx_phy_printmask_set(uint32_t mask)
{
    TRACE_MSG(API_PRT_SW, "%s: mask.%x\r\n", __func__, mask);

    g_print_mask = mask;

    return 0;
}

static int tk86xx_phy_regs_dump(void)
{
    uint32_t i;

    /* bbu regs */
    tk_printf("rx top start\r\n");
    for (i = 0; i <= 0x9c; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_RX_TOP + i));
    tk_printf("RO\r\n");
    for (i = 0xac; i <= 0xf4; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_RX_TOP + i));
    tk_printf("####################\r\n");

    tk_printf("rx_agc start\r\n");
    for (i = 0; i <= 0xb8; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_RX_AGC + i));
    tk_printf("RO\r\n");
    for (i = 0xc8; i <= 0xe0; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_RX_AGC + i));
    tk_printf("####################\r\n");

    tk_printf("tx top start\r\n");
    for (i = 0; i <= 0x80; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_TX_TOP + i));
    tk_printf("RO\r\n");
    for (i = 0x84; i <= 0x88; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_TX_TOP + i));
    tk_printf("####################\r\n");

    tk_printf("mac_top start\r\n");
    for (i = 0; i <= 0x4c; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_MAC_TOP + i));
    tk_printf("RO\r\n");
    for (i = 0x50; i <= 0x74; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(BBU_MAC_TOP + i));

    /* rf regs */
    tk_printf("rf start\r\n");
    for (i = 0; i < 0xff; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(RF_BASE + i));

    /* sysctrl regs */
    tk_printf("sys top start\r\n");
    for (i = 0; i <= 0x3c; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(SYSCTRL_BASE + i));
    tk_printf("RO\r\n");
    for (i = 0x80; i <= 0x88; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(SYSCTRL_BASE + i));

    /* ao regs */
    tk_printf("ao top start\r\n");
    for (i = 0; i <= 0x4c; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(AO_BASE + i));
    tk_printf("RO\r\n");
    for (i = 0x50; i <= 0x50; i += 4)
        tk_printf("[0x%x]0x%x\r\n", i, register_read(AO_BASE + i));

    return 0;
}

void tk86xx_phy_wakeup_check(void)
{
    wakeup_config_t wakeup_config;
    uint8_t         mode = 0;

    volatile union mac_config_9_u mac_config_9 = {.data = 0};

    ao_ctrl2_u ao_ctrl2 = {.data = 0};
    ao_ctrl7_u ao_ctrl7 = {.data = 0};
#if WAKEUP_DBG
    uart_init_t uart_cfg = {
        .baud_rate             = BAUD_RATE_115200,
        .word_length           = UART_WL_8B,
        .stop_bits             = UART_STPB_1,
        .parity                = UART_PE_NO,
        .hardware_flow_control = UART_HFCTRL_RTS,
    };

    /* 配置参数 */
    uart_init(UART0, &uart_cfg);

    uart_interrupt_enable(UART0, RXIM_ITNER);
    uart_interrupt_enable(UART0, RTIM_ITNER);
    uart_tx_fifo_level_set(UART0, UART_FF_1_2);
    uart_rx_fifo_level_set(UART0, UART_FF_7_8);
    uart_enable(UART0);
    ECLIC_EnableIRQ(UART0_IRQn);
#endif

    ao_ctrl2.data       = register_read((uint32_t)&AO->ao_ctrl2);
    ao_ctrl2.b.sleep_en = 0;
    register_write((uint32_t)&AO->ao_ctrl2, ao_ctrl2.data);

    ao_ctrl7.data           = register_read((uint32_t)&AO->ao_ctrl7);
    ao_ctrl7.b.CHIP_MODE_PU = 0;
    register_write((uint32_t)&AO->ao_ctrl7, ao_ctrl7.data);

    mode = pwr_manager_startup_mode_get();
    switch (mode) {
        case STARTUP_MODE_WIRELESS_WAKEUP:
            eclic_global_interrupt_enable();
            pwr_manager_wakeup_rf_cal_mode_set(1); // todo: 确认是否还需要？
            ao_wakeup_param_get(&wakeup_config);

            bbu_init();
            bbu_wakeup_bcn_set(WAKEUP_SLAVE_STAGE_ONE, wakeup_config.wireless_mode, wakeup_config.wakeup_id, wakeup_config.freq, wakeup_config.period);
            rf_init();
            s_wakeup_flag = WAKEUP_FSM_CHECK_STAGE_ONE;
            delay_us(100);
            bbu_pn_init(bbu_param.bcn_mode);
            bbu_rxbcn_init(bbu_param.bcn_mode);
            bbu_enable();

            mac_config_9.data         = register_read((uint32_t)&BBU_MAC->mac_config_9.data);
            mac_config_9.b.tim_adj_en = 1; // disable timing adjust
            register_write((uint32_t)&BBU_MAC->mac_config_9.data, mac_config_9.data);

            while (1) {
                if (0 == pwr_manager_wakeup_rf_cal_mode_get()) {
#if WAKEUP_DBG
                    tk_printf(" wakeup success!!!\r\n");
#endif
                    break;
                }
            }
            break;

        case STARTUP_MODE_EXTI_IO_WAKEUP:
#if WAKEUP_DBG
            tk_printf("EXTI IO WAKEUP STARTUP\r\n");
#endif
            ao_wakeup_param_get(&wakeup_config);
            pwr_manager_exti_wakeup_disable(wakeup_config.wakeup_source);

            if (wakeup_config.wakeup_source & WAKEUP_SOURCE_WIRELESS) {
                pwr_manager_wakeup_rf_cal_mode_set(0);
                // pwr_manager_start_mode_set(0);
                pwr_manager_timer_wakeup_disable();
            }

            break;

        case STARTUP_MODE_TIMER_WAKEUP:
#if WAKEUP_DBG
            tk_printf("TIMER WAKEUP STARTUP\r\n");
#endif
            pwr_manager_timer_wakeup_disable();

            ao_wakeup_param_get(&wakeup_config);
            if (wakeup_config.wakeup_source & WAKEUP_SOURCE_WIRELESS) {
                pwr_manager_wakeup_rf_cal_mode_set(0);
                // pwr_manager_start_mode_set(0);
            }

            break;

        case STARTUP_MODE_NORMAL:
#if WAKEUP_DBG
            tk_printf("NORMAL STARTUP\r\n");
#endif
            break;

        default:
            break;
    }
}

int tk86xx_retention_set(uint8_t *data, uint8_t bytes_len)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    return 0;
}

int tk86xx_retention_get(uint8_t *data)
{
    TRACE_MSG(API_PRT_SW, "%s\r\n", __func__);

    return 0;
}

int tk86xx_phy_pktlen_get(uint8_t slot_idx, uint8_t *pkt_byte, uint8_t *pkt_block)
{
    TRACE_MSG(API_PRT_SW, "%s: idx.%d\r\n", __func__, slot_idx);

    PHY_ASSERT_PRINT_RET((pkt_byte && pkt_block), "null point!", -1);

    *pkt_byte  = bbu_ctrl.slot_ctx[slot_idx].pkt_byte;
    *pkt_block = bbu_ctrl.slot_ctx[slot_idx].pkt_block;

    return 0;
}

int tk86xx_phy_pilot_control(uint8_t slot_index, pilot_mode_e mode)
{
    TRACE_MSG(API_PRT_SW, "%s: %d -> %d\r\n", __func__, slot_index, mode);

    bbu_ctrl.slot_ctx[slot_index].slot_pilot = mode;

    return 0;
}

#if SW_CAPTURE
static int tk86xx_phy_capture_data_sw(uint32_t cap_clk, uint32_t cap_mode, uint32_t cap_freq, uint32_t gain)
{
    int              ret = 0;
    enum intr_type_e intr_type;
    static uint32_t  capture_cnt;
    int32_t          discard_rxcnt = 8;
    uint32_t         i;
    uint32_t        *p;
    uint32_t         rx_cap_buf[4096];

    TRACE_MSG(API_PRT_SW, "%s: cap_clk.%d, cap_mode.%d, cap_freq.%d, gain.%x\r\n", __func__, cap_clk, cap_mode, cap_freq, gain);

    if (cap_mode <= 7) {
        capture_cnt = 0;
        // bbu_pn_init(bbu_param.bcn_mode);
        // bbu_rxbcn_init(bbu_param.bcn_mode);

        bbu_cap_init();
        bbu_hw_cap_rx_cfg(cap_mode);
        bbu_gain_set(BBU_FIX_GAIN, gain);
        __disable_irq();
        bbu_enable();
        if (cap_clk == 1) {
            while (1) {
                intr_type = bbu_intr_type();
                if ((intr_type >> 2) & 1) { // rxbuf 0
                    bbu_intr_clear(intr_type & 0x04);
                    memcpy(&rx_cap_buf[capture_cnt * 32], (uint32_t *)BBU_RXBUF0_BASE, sizeof(uint32_t) * 32);
                    if ((discard_rxcnt--) <= 0) {
                        capture_cnt += 1;
                    }
                }

                if ((intr_type >> 3) & 1) { // rxbuf 1
                    bbu_intr_clear(intr_type & 0x08);
                    memcpy(&rx_cap_buf[capture_cnt * 32], (uint32_t *)BBU_RXBUF1_BASE, sizeof(uint32_t) * 32);
                    if ((discard_rxcnt--) <= 0) {
                        capture_cnt += 1;
                    }
                }

                if (128 == capture_cnt) {
                    bbu_ctrl.rxdata_recvd_bytes = 0; // to avoid print mass rx content
                    break;
                }
            }
            bbu_disable();
            g_slot_intr_cnt = 0;
            rf_rx_close();
            rfu_ctrl.rf_rx_status = 0;

            for (uint32_t ck1 = 0; ck1 < 4096; ck1++) {
                tk_printf("%08x\n", rx_cap_buf[ck1]);
                wdt_feed();
            }
        } else if (cap_clk == 16) { // 16M
            while (1) {
                intr_type = bbu_intr_type();
                if ((intr_type >> 2) & 1) { // rxbuf 0
                    intr_type = bbu_intr_type();
                    // intr_type = bbu_intr_type();
                    //	register_write(REG_HW, (uint32_t)&sysctrl_regs->sys_ctrl14.data,1);
                    //	register_write(REG_HW, (uint32_t)&sysctrl_regs->sys_ctrl14.data,0);

                    *(uint32_t *)0xc3050038 = 0;
                    // bbu_disable();
                }
                if ((intr_type >> 2) & 1) { // rxbuf 0
                    p = (uint32_t *)BBU_RXBUF0_BASE;

                    for (i = 4; i < 32; i++) {
                        tk_printf("%08x\n", p[i]);
                    }

                    p = (uint32_t *)BBU_RXBUF1_BASE;

                    for (i = 0; i < 32; i++) {
                        tk_printf("%08x\n", p[i]);
                    }

                    capture_cnt += 1;

                    break;
                }

                if (capture_cnt >= 2) {
                    bbu_ctrl.rxdata_recvd_bytes = 0; // to avoid print mass rx content
                    break;
                }
            }
            bbu_disable();
            g_slot_intr_cnt = 0;
            rf_rx_close();
            rfu_ctrl.rf_rx_status = 0;
        }
    } else {
        ret = -1;
    }

    __enable_irq();

    return ret;
}
#endif

/**************************** static interface for phy api or phy loc api ***********************************/
static void adapter_bbu_param(DeviceMode deviceMode)
{
    if (SYNC_8710 == deviceMode) {
        immutable_data_param_t immutable_data5 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 10, .dsss_num = 0, .times = 8, .cr = 50, .fs = 2, .fdc_num = 0, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 320, .freq_start = 55456, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[5], &immutable_data5, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data6 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 10, .dsss_num = 0, .times = 7, .cr = 50, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 640, .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[6], &immutable_data6, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data7 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 10, .dsss_num = 0, .times = 6, .cr = 50, .fs = 4, .fdc_num = 0, .ds_flt_bypass = 0x20, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 1280, .freq_start = 55936, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[7], &immutable_data7, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data8 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 10, .dsss_num = 0, .times = 5, .cr = 50, .fs = 5, .fdc_num = 0, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 2560, .freq_start = 56576, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[8], &immutable_data8, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data9 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 20, .dsss_num = 0, .times = 4, .cr = 50, .fs = 6, .fdc_num = 0, .ds_flt_bypass = 0x38, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 4480, .freq_start = 58816, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[9], &immutable_data9, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data10 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 20, .dsss_num = 0, .times = 3, .cr = 50, .fs = 7, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 9280, .freq_start = 60896, .fdc_delta = 0, .src_norm_inrate = 0x400000};
        memcpy(&immutable_data_param[10], &immutable_data10, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data11 = {.max_bytes_per_pkt = 26, .min_bytes_per_pkt = 26, .byte_steps = 2, .max_pkt_num = 20, .dsss_num = 0, .times = 2, .cr = 50, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 0, .freq_start = 0, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[11], &immutable_data11, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data18 = {.max_bytes_per_pkt = 40, .min_bytes_per_pkt = 40, .byte_steps = 3, .max_pkt_num = 20, .dsss_num = 0, .times = 2, .cr = 75, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 0, .freq_start = 0, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[18], &immutable_data18, sizeof(immutable_data_param_t));

        revisable_data_param_t revisable_data5 = {.mode = 5, .toscope = 2, .len_freqcomp = 6, .txdata_agclen = 131071, .data_hwdelay = 21492, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1330};
        memcpy(&revisable_data_param[5], &revisable_data5, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data6 = {.mode = 6, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 65536, .data_hwdelay = 19728, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -336};
        memcpy(&revisable_data_param[6], &revisable_data6, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data7 = {.mode = 7, .toscope = 3, .len_freqcomp = 4, .txdata_agclen = 32768, .data_hwdelay = 12000, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -138};
        memcpy(&revisable_data_param[7], &revisable_data7, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data8 = {.mode = 8, .toscope = 3, .len_freqcomp = 3, .txdata_agclen = 16384, .data_hwdelay = 5600, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -66};
        memcpy(&revisable_data_param[8], &revisable_data8, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data9 = {.mode = 9, .toscope = 3, .len_freqcomp = 2, .txdata_agclen = 8192, .data_hwdelay = 2800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -20};
        memcpy(&revisable_data_param[9], &revisable_data9, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data10 = {.mode = 10, .toscope = 3, .len_freqcomp = 1, .txdata_agclen = 4096, .data_hwdelay = 1400, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -42};
        memcpy(&revisable_data_param[10], &revisable_data10, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data11 = {.mode = 11, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 2048, .data_hwdelay = 800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0};
        memcpy(&revisable_data_param[11], &revisable_data11, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data18 = {.mode = 18, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 2048, .data_hwdelay = 800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0};
        memcpy(&revisable_data_param[18], &revisable_data18, sizeof(revisable_data_param_t));
    } else {
        immutable_data_param_t immutable_data5 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 8, .cr = 50, .fs = 2, .fdc_num = 0, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 320, .freq_start = 55456, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[5], &immutable_data5, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data6 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 7, .cr = 50, .fs = 3, .fdc_num = 1, .ds_flt_bypass = 0x00, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 640, .freq_start = 55616, .fdc_delta = 600, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[6], &immutable_data6, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data7 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 6, .cr = 50, .fs = 4, .fdc_num = 0, .ds_flt_bypass = 0x20, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 1280, .freq_start = 55936, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[7], &immutable_data7, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data8 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 5, .cr = 50, .fs = 5, .fdc_num = 0, .ds_flt_bypass = 0x30, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 2560, .freq_start = 56576, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[8], &immutable_data8, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data9 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 4, .cr = 50, .fs = 6, .fdc_num = 0, .ds_flt_bypass = 0x38, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 4480, .freq_start = 58816, .fdc_delta = 0, .src_norm_inrate = 0x100000};
        memcpy(&immutable_data_param[9], &immutable_data9, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data10 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 3, .cr = 50, .fs = 7, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 9280, .freq_start = 60896, .fdc_delta = 0, .src_norm_inrate = 0x400000};
        memcpy(&immutable_data_param[10], &immutable_data10, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data11 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 2, .byte_steps = 2, .max_pkt_num = 255, .dsss_num = 0, .times = 2, .cr = 50, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 0, .freq_start = 0, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[11], &immutable_data11, sizeof(immutable_data_param_t));
        immutable_data_param_t immutable_data18 = {.max_bytes_per_pkt = 64, .min_bytes_per_pkt = 7, .byte_steps = 3, .max_pkt_num = 255, .dsss_num = 0, .times = 2, .cr = 75, .fs = 8, .fdc_num = 0, .ds_flt_bypass = 0x3f, .acf_bypass = 0, .drift_len = 0, .lensymphase = 256, .drift_s = 0, .drift_i = 0, .freq_inter = 0, .freq_start = 0, .fdc_delta = 0, .src_norm_inrate = 0x200000};
        memcpy(&immutable_data_param[18], &immutable_data18, sizeof(immutable_data_param_t));

        revisable_data_param_t revisable_data5 = {.mode = 5, .toscope = 2, .len_freqcomp = 6, .txdata_agclen = 5120, .data_hwdelay = 21492, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 1330};
        memcpy(&revisable_data_param[5], &revisable_data5, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data6 = {.mode = 6, .toscope = 3, .len_freqcomp = 5, .txdata_agclen = 3072, .data_hwdelay = 19728, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -336};
        memcpy(&revisable_data_param[6], &revisable_data6, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data7 = {.mode = 7, .toscope = 3, .len_freqcomp = 4, .txdata_agclen = 3072, .data_hwdelay = 12000, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -138};
        memcpy(&revisable_data_param[7], &revisable_data7, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data8 = {.mode = 8, .toscope = 3, .len_freqcomp = 3, .txdata_agclen = 2560, .data_hwdelay = 5600, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -66};
        memcpy(&revisable_data_param[8], &revisable_data8, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data9 = {.mode = 9, .toscope = 3, .len_freqcomp = 2, .txdata_agclen = 1536, .data_hwdelay = 2800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -20};
        memcpy(&revisable_data_param[9], &revisable_data9, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data10 = {.mode = 10, .toscope = 3, .len_freqcomp = 1, .txdata_agclen = 1024, .data_hwdelay = 1400, .data_swdelay = 0, .data_intv = 1024, .demod_dly = -42};
        memcpy(&revisable_data_param[10], &revisable_data10, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data11 = {.mode = 11, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 512, .data_hwdelay = 800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0};
        memcpy(&revisable_data_param[11], &revisable_data11, sizeof(revisable_data_param_t));
        revisable_data_param_t revisable_data18 = {.mode = 18, .toscope = 3, .len_freqcomp = 0, .txdata_agclen = 512, .data_hwdelay = 800, .data_swdelay = 0, .data_intv = 1024, .demod_dly = 0};
        memcpy(&revisable_data_param[18], &revisable_data18, sizeof(revisable_data_param_t));
    }
}

static void irqcb_positive_pulse(gpio_pin_e pin)
{
    TRACE_MSG(API_PRT_SW, "%d,pos\r\n", pin);

    gpio_pin_write(GPIOA, pin, GPIO_PIN_LOW);
    gpio_pin_write(GPIOA, pin, GPIO_PIN_HIGH);
    gpio_pin_write(GPIOA, pin, GPIO_PIN_LOW);
}

static void irqcb_negative_pulse(gpio_pin_e pin)
{
    TRACE_MSG(API_PRT_SW, "%d,neg\r\n", pin);

    gpio_pin_write(GPIOA, pin, GPIO_PIN_HIGH);
    gpio_pin_write(GPIOA, pin, GPIO_PIN_LOW);
    gpio_pin_write(GPIOA, pin, GPIO_PIN_HIGH);
}

static void phy_param_init(void)
{
    /* 全局变量重置 */
    s_rx_slot_crc   = ~0; // 0 代表 crc 正确，故初始化为非0
    s_rx_data_len   = 0;
    g_slot_intr_cnt = 0;
    memset((uint8_t *)&g_slot_tx, 0, sizeof(g_slot_tx));
    memset((uint8_t *)&s_slot_info_report, 0, sizeof(s_slot_info_report));

    /* bbu 参数更新 */
    bbu_ctrl.bcn_mode           = 0;
    bbu_ctrl.bcn_bits           = 0;
    bbu_ctrl.slot_idx           = 0;
    bbu_ctrl.rxbcn_suc          = 0;
    bbu_ctrl.dbg_ctrl.frame_idx = 0;
    bbu_param.mode_record       = 0;
}

static void phy_config_init(phy_config_t *config)
{
    int i;

    phy_param_init();

    /* phy_config 更新 */
    // todo: 增加地址判断，原始数据来自自身则略过该步骤，只更新bbu_ctrl
    phy_config.init_cfg = config->init_cfg;
    for (i = 0; i < config->init_cfg.slotNum; i++) {
        phy_config.slot_cfg[i] = config->slot_cfg[i];
        phy_config.bcn_data[i] = config->bcn_data[i];
    }

    bbu_ctrl.work_mode            = (ASYN == config->init_cfg.deviceMode ? WORK_MODE_P2P_BURST : WORK_MODE_P2P_SLOT);
    bbu_ctrl.tk8710_flag          = (SYNC_8710 == config->init_cfg.deviceMode);
    bbu_ctrl.frame_cnt            = config->init_cfg.slotPeriodNum;
    bbu_ctrl.slot_num             = config->init_cfg.slotNum;
    bbu_ctrl.dbg_ctrl.data_crc_en = (config->init_cfg.addtlFuncMask & 0x02) ? 1 : 0;
    TRACE_MSG(API_PRT_SW, "=> work_mode:%d, slot_num:%d, frame_cnt:%X, tx_ctrl:%d, data_crc_en:%d, slot_irq_cb:%d,%d\r\n",
              bbu_ctrl.work_mode, bbu_ctrl.slot_num, bbu_ctrl.frame_cnt, phy_config.tx_slot_ctrl, bbu_ctrl.dbg_ctrl.data_crc_en,
              phy_config.init_cfg.irqCb.pinIdx, phy_config.init_cfg.irqCb.trigType);

    for (i = 0; i < config->init_cfg.slotNum; i++) {
        slot_config_set(i, &config->slot_cfg[i]);
    }
}

static void slot_config_set(uint16_t slot_idx, slot_attr_t *attr)
{
    /* 同步更新phy_config */
    // todo: 同样，增加地址判断，数据来源于自身，则略过该步骤
    phy_config.slot_cfg[slot_idx].slot_type = attr->slot_type;
    phy_config.slot_cfg[slot_idx].rate_mode = attr->rate_mode;
    phy_config.slot_cfg[slot_idx].freq      = attr->freq;
    phy_config.slot_cfg[slot_idx].rf_pwr    = attr->rf_pwr;
    phy_config.slot_cfg[slot_idx].len_type  = attr->len_type; // todo: phy_config ... len_type 记录下来的作用？
    phy_config.slot_cfg[slot_idx].len_value = attr->len_value;

    if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
        /* 对 TX_DATA 时隙的字节长度进行按速率模式对齐:
         *  - 模式5~11：26 字节的整数倍
         *  - 模式18  ：40 字节的整数倍
         */
        if ((attr->slot_type == SLOT_TYPE_TX_DATA) && (attr->len_type == SLOT_LEN_BYTE)) {
            if ((attr->rate_mode >= 5) && (attr->rate_mode <= 11)) {
                /* 若长度已经是 26 的整数倍，则保持不变；否则在补齐到最近倍数后再额外增加一个倍数 */
                uint16_t aligned;
                if (attr->len_value % 26 == 0) {
                    aligned = attr->len_value;
                } else {
                    aligned = ((attr->len_value / 26) + 2) * 26; // (n + 1) * 26
                }
                if (aligned != attr->len_value) {
                    attr->len_value                         = aligned;
                    phy_config.slot_cfg[slot_idx].len_value = aligned;
                }
            } else if (attr->rate_mode == 18) {
                /* 模式18使用 40 字节对齐，同样需要在补齐后再加一个倍数 */
                uint16_t aligned;
                if (attr->len_value % 40 == 0) {
                    aligned = attr->len_value;
                } else {
                    aligned = ((attr->len_value / 40) + 2) * 40;
                }
                if (aligned != attr->len_value) {
                    attr->len_value                         = aligned;
                    phy_config.slot_cfg[slot_idx].len_value = aligned;
                }
            }
        }
        bbu_ctrl.slot_len_offset = attr->slot_len_offset;
    }

    /* 更新bbu slot参数 */
    bbu_ctrl.slot_ctx[slot_idx].slot_type = attr->slot_type;
    bbu_ctrl.slot_ctx[slot_idx].rate_mode = attr->rate_mode;
    bbu_ctrl.slot_ctx[slot_idx].freq      = attr->freq;

    if ((SLOT_TYPE_RX_BCN == attr->slot_type) || (SLOT_TYPE_SCAN_BCN == attr->slot_type) || (SLOT_TYPE_TX_BCN == attr->slot_type)) {
        bbu_ctrl.bcn_id = attr->bcn_id;
        bbu_param_init(attr->rate_mode);

        bbu_ctrl.slot_ctx[slot_idx].pkt_block = 0;
        bbu_ctrl.slot_ctx[slot_idx].pkt_byte  = 0;               // bcn时隙的时间长度计算，与包块参数无关，故可以直接赋值0
        bbu_ctrl.slot_ctx[slot_idx].byte_len  = attr->len_value; // todo: =1，表示可以读取到bcnbits
        bbu_ctrl.slot_ctx[slot_idx].time_len  = bbu_slotlen_cal(slot_idx);

        rfu_ctrl.rf_pwr = attr->rf_pwr;
        /* 速率模式24，涉及到rf部分的改动，为避免模式切换出现问题故而重新调用；注意，依赖于bbu_ctrl.slot_ctx[0]的参数
         * todo: 差异化的部分，是否单独调用配置即可？后续bcn时隙位置非0也会有影响！
         */
        rf_init();
        TRACE_MSG(API_PRT_SW, " -> slot[%d]:%8s | bcn_mode :%2d, bytes:%3d, pkt_len:%2d, pkt_blk:%2d, total_time:%7d | freq:%d txp:%d\r\n",
                  slot_idx, slot_type_str[bbu_ctrl.slot_ctx[slot_idx].slot_type],
                  bbu_param.bcn_mode,
                  bbu_ctrl.slot_ctx[slot_idx].byte_len, bbu_ctrl.slot_ctx[slot_idx].pkt_byte, bbu_ctrl.slot_ctx[slot_idx].pkt_block,
                  (bbu_ctrl.slot_ctx[slot_idx].time_len + revisable_bcn_param[bbu_param.bcn_mode].bcn_intv),
                  bbu_ctrl.slot_ctx[slot_idx].freq,
                  rfu_ctrl.rf_pwr);
        TRACE_MSG(BBU_PRT_SW, "  ## intv:%d, agc:%d, hw_delay:%5d, sw_delay:%d\r\n",
                  revisable_bcn_param[bbu_param.bcn_mode].bcn_intv,
                  revisable_bcn_param[bbu_param.bcn_mode].txbcn_agclen,
                  revisable_bcn_param[bbu_param.bcn_mode].bcn_hwdelay,
                  revisable_bcn_param[bbu_param.bcn_mode].bcn_swdelay);

    } else {
        if (SLOT_LEN_BYTE == attr->len_type) {
            bbu_ctrl.slot_ctx[slot_idx].byte_len = attr->len_value;

            if (bbu_ctrl.slot_ctx[slot_idx].byte_len) {
                bbu_pktlen_cal(bbu_ctrl.slot_ctx[slot_idx].rate_mode, bbu_ctrl.slot_ctx[slot_idx].byte_len,
                               &bbu_ctrl.slot_ctx[slot_idx].pkt_byte, &bbu_ctrl.slot_ctx[slot_idx].pkt_block);
                bbu_ctrl.slot_ctx[slot_idx].time_len = bbu_slotlen_cal(slot_idx);
            } else {
                bbu_ctrl.slot_ctx[slot_idx].pkt_block = 1;
                bbu_ctrl.slot_ctx[slot_idx].pkt_byte  = immutable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].min_bytes_per_pkt;
                bbu_ctrl.slot_ctx[slot_idx].time_len  = bbu_slotlen_cal(slot_idx);
            }
        } else {
            bbu_ctrl.slot_ctx[slot_idx].time_len = attr->len_value;

            bbu_ctrl.slot_ctx[slot_idx].pkt_block = 1;
            bbu_ctrl.slot_ctx[slot_idx].pkt_byte  = immutable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].min_bytes_per_pkt;
            bbu_ctrl.slot_ctx[slot_idx].byte_len  = 0;
        }

        if ((SYNC_8710 == phy_config.init_cfg.deviceMode) && (SLOT_TYPE_TX_DATA == attr->slot_type)) {
            rfu_ctrl.rf_pwr = attr->rf_pwr;
            rf_tx_gain(rfu_ctrl.rf_pwr);
        }
        TRACE_MSG(API_PRT_SW, " -> slot[%u]:%8s | rate_mode:%2u, bytes:%3u, pkt_len:%2u, pkt_blk:%2u, total_time:%7u | freq:%u txp:%d\r\n",
                  slot_idx, slot_type_str[bbu_ctrl.slot_ctx[slot_idx].slot_type],
                  bbu_ctrl.slot_ctx[slot_idx].rate_mode,
                  bbu_ctrl.slot_ctx[slot_idx].byte_len,
                  bbu_ctrl.slot_ctx[slot_idx].pkt_byte, bbu_ctrl.slot_ctx[slot_idx].pkt_block,
                  bbu_ctrl.slot_ctx[slot_idx].time_len + revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].data_intv,
                  bbu_ctrl.slot_ctx[slot_idx].freq,
                  rfu_ctrl.rf_pwr);
        TRACE_MSG(BBU_PRT_SW, "  ## intv:%u, agc:%u, hw_delay:%u, sw_delay:%u, demod_dly:%d, toscope:%u, len_freqcomp:%u\r\n",
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].data_intv,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].txdata_agclen,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].data_hwdelay,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].data_swdelay,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].demod_dly,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].toscope,
                  revisable_data_param[bbu_ctrl.slot_ctx[slot_idx].rate_mode].len_freqcomp);
    }
}

static void slot_config_display(void)
{
    if (!READ_BIT(g_print_mask, API_PRT_SW)) {
        return;
    }

    for (int i = 0; i < bbu_ctrl.slot_num; i++) {
        if ((SLOT_TYPE_RX_BCN == bbu_ctrl.slot_ctx[i].slot_type) || (SLOT_TYPE_SCAN_BCN == bbu_ctrl.slot_ctx[i].slot_type) || (SLOT_TYPE_TX_BCN == bbu_ctrl.slot_ctx[i].slot_type)) {
            TRACE_MSG(BBU_PRT_SW, " -> bcn_intv:%d, bcn_agc:%d, bcn_hwdelay:%d, bcn_swdelay:%d\r\n",
                      revisable_bcn_param[bbu_param.bcn_mode].bcn_intv,
                      revisable_bcn_param[bbu_param.bcn_mode].txbcn_agclen,
                      revisable_bcn_param[bbu_param.bcn_mode].bcn_hwdelay,
                      revisable_bcn_param[bbu_param.bcn_mode].bcn_swdelay);
            TRACE_MSG(API_PRT_SW, " -> slot[%d]:%8s | bcn_mode :%2d, bytes:%3d, pkt_len:%2d, pkt_blk:%2d, total_time:%7d | freq:%d txp:%d\r\n",
                      i, slot_type_str[bbu_ctrl.slot_ctx[i].slot_type],
                      bbu_param.bcn_mode,
                      bbu_ctrl.slot_ctx[i].byte_len, bbu_ctrl.slot_ctx[i].pkt_byte, bbu_ctrl.slot_ctx[i].pkt_block,
                      (bbu_ctrl.slot_ctx[i].time_len + revisable_bcn_param[bbu_param.bcn_mode].bcn_intv),
                      bbu_ctrl.slot_ctx[i].freq,
                      rfu_ctrl.rf_pwr);
        } else {
            TRACE_MSG(BBU_PRT_SW, " -> data_intv:%d, data_agc:%d, data_hwdelay:%d, data_swdelay:%d, demod_dly:%d, toscope:%d, len_freqcomp:%d\r\n",
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_intv,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].txdata_agclen,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_hwdelay,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_swdelay,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].demod_dly,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].toscope,
                      revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].len_freqcomp);
            TRACE_MSG(API_PRT_SW, " -> slot[%d]:%8s | rate_mode:%2d, bytes:%3d, pkt_len:%2d, pkt_blk:%2d, total_time:%7d | freq:%d txp:%d\r\n",
                      i, slot_type_str[bbu_ctrl.slot_ctx[i].slot_type],
                      bbu_ctrl.slot_ctx[i].rate_mode,
                      bbu_ctrl.slot_ctx[i].byte_len,
                      bbu_ctrl.slot_ctx[i].pkt_byte, bbu_ctrl.slot_ctx[i].pkt_block,
                      bbu_ctrl.slot_ctx[i].time_len + revisable_data_param[bbu_ctrl.slot_ctx[i].rate_mode].data_intv,
                      bbu_ctrl.slot_ctx[i].freq,
                      rfu_ctrl.rf_pwr);
        }
    }
}

static int sleep_config_check(SleepCfg *config)
{
    PHY_ASSERT_PRINT_RET((config), "### without config!", -1);
    PHY_ASSERT_PRINT_RET(((config->wakeUpCb.pinIdx <= 7) && (config->wakeUpCb.trigType <= 4)), "### wakeUpCb error!", -1);

    volatile uint8_t check_flag = 0;

    switch (config->wakeUpSrc) {
        case WAKEUP_GPIO:
            SET_BIT(check_flag, BIT(0));
            break;
        case WAKEUP_TIMER:
            SET_BIT(check_flag, BIT(1));
            break;
        case WAKEUP_WIRELESS:
            SET_BIT(check_flag, BIT(2));
            break;
        case WAKEUP_GPIO_TIMER:
            SET_BIT(check_flag, (BIT(0) | BIT(1)));
            break;
        case WAKEUP_GPIO_WIRELESS:
            SET_BIT(check_flag, (BIT(0) | BIT(2)));
            break;
        case WAKEUP_TIMER_WIRELESS:
            SET_BIT(check_flag, (BIT(1) | BIT(2)));
            break;
        case WAKEUP_GPIO_TIMER_WIRELESS:
            SET_BIT(check_flag, (BIT(0) | BIT(1) | BIT(2)));
            break;
        default:
            break;
    }

    if (READ_BIT(check_flag, BIT(0))) {
        // 0xFF: (1 << GPIO_PIN_A0) | (1 << GPIO_PIN_A1) | ... | (1 << GPIO_PIN_A7)
        PHY_ASSERT_PRINT_RET((config->gpioSrcCfg.pinIdx > 0) && (config->gpioSrcCfg.pinIdx <= 0xFF), "### pinIdx error while using wakeUpSrc gpio!", -1);
        PHY_ASSERT_PRINT_RET(((0 == config->gpioSrcCfg.trigLevel) || (1 == config->gpioSrcCfg.trigLevel)), "### trigLevel error while using wakeUpSrc gpio!", -1);
    }

    if (READ_BIT(check_flag, BIT(1))) {
        PHY_ASSERT_PRINT_RET(((config->timerSrcCfg.timer > 0) && (config->timerSrcCfg.timer <= TIMER_TIME_MAX)), "### timer value shouldn't be zero while using wakeUpSrc timer!", -1);
    }

    if (READ_BIT(check_flag, BIT(2))) {
        PHY_ASSERT_PRINT_RET(((config->wORCfg.mode >= WOR_MODE_MIN) && (config->wORCfg.mode <= WOR_MODE_MAX)), "### wor mode error while using wakeUpSrc wireless!", -1);
        PHY_ASSERT_PRINT_RET(((config->wORCfg.id >= WOR_ID_MIN) && (config->wORCfg.id <= WOR_ID_MAX)), "### wor id error while using wakeUpSrc wireless!", -1);
        PHY_ASSERT_PRINT_RET(((config->wORCfg.freq >= WORK_FREQ_MIN) && (config->wORCfg.freq <= WORK_FREQ_MAX)), "### wor freq error while using wakeUpSrc wireless!", -1);
        PHY_ASSERT_PRINT_RET(((config->wORCfg.period > 0) && (config->wORCfg.period <= TIMER_TIME_MAX)), "### wor period error while using wakeUpSrc wireless!", -1);
    }

    return 0;
}

static int sleep_config_set(SleepCfg *config)
{
    PHY_ASSERT_PRINT_RET((config), "### without config!", -1);

    gpio_init_t      gpio_param     = {0};
    uint32_t         sleep_timer_ms = 0;
    volatile uint8_t gpio_used_flag = 0;

    /* 定时唤醒+无线唤醒组合使用时 */
    if (WAKEUP_TIMER_WIRELESS == config->wakeUpSrc || WAKEUP_GPIO_TIMER_WIRELESS == config->wakeUpSrc) {
        if (WAKEUP_GPIO_TIMER_WIRELESS == config->wakeUpSrc) {
            gpio_used_flag = 1;
        }

        // 如果无线唤醒侦听周期大于定时时间，则直接按照仅启用定时唤醒的流程处理
        if (config->timerSrcCfg.timer <= config->wORCfg.period) {
            pwr_manager_wireless_mode_set(0);
            pwr_manager_timer_wakeup_disable();
            pwr_manager_start_mode_set(0);

            pwr_manager_cadperiod_set(config->timerSrcCfg.timer);
            sleep_timer_ms = config->timerSrcCfg.timer;

            TRACE_MSG(WAKEUP_PRT_SW, "--> WAKEUP1_TIMER: time.%d\r\n", config->timerSrcCfg.timer);
        } else {
            bbu_disable();
            pwr_manager_wakeup_freq_set(config->wORCfg.freq);
            pwr_manager_wakeup_id_set(config->wORCfg.id);
            pwr_manager_wireless_mode_set(config->wORCfg.mode);
            pwr_manager_cadperiod_set(config->wORCfg.period);
            tk2201_freq_set(config->wORCfg.freq - RFU_TRX_FREQ_OFFSET, FREQ_RX);

            // --> 先按无线唤醒方式进入休眠，起来后再判断定时时间是否到达
            pwr_manager_start_mode_set(1);
            sleep_timer_ms = config->wORCfg.period;

            // --> 定时唤醒,剩余时间
            pwr_manager_timer_time_set(config->timerSrcCfg.timer - config->wORCfg.period);

            TRACE_MSG(WAKEUP_PRT_SW, "--> WAKEUP_WIRELESS.SLAVE + WAKEUP_TIMER: mode.%d id.%d period.%d freq.%d | timer_time.%d\r\n",
                      config->wORCfg.mode, config->wORCfg.id,
                      config->wORCfg.period, config->wORCfg.freq,
                      config->timerSrcCfg.timer);
        }
    } else {
        /* 单独使用无线唤醒时 */
        if (WAKEUP_WIRELESS == config->wakeUpSrc || WAKEUP_GPIO_WIRELESS == config->wakeUpSrc) {
            if (WAKEUP_GPIO_WIRELESS == config->wakeUpSrc) {
                gpio_used_flag = 1;
            }

            bbu_disable();
            pwr_manager_timer_time_set(0);

            pwr_manager_wakeup_freq_set(config->wORCfg.freq);
            pwr_manager_wakeup_id_set(config->wORCfg.id);
            pwr_manager_wireless_mode_set(config->wORCfg.mode);
            pwr_manager_cadperiod_set(config->wORCfg.period);
            pwr_manager_start_mode_set(1);

            tk2201_freq_set(config->wORCfg.freq - RFU_TRX_FREQ_OFFSET, FREQ_RX);
            sleep_timer_ms = config->wORCfg.period;

            TRACE_MSG(WAKEUP_PRT_SW, "--> WAKEUP_WIRELESS.SLAVE: mode.%d id.%d period.%d freq.%d\r\n",
                      config->wORCfg.mode, config->wORCfg.id,
                      config->wORCfg.period, config->wORCfg.freq);
        } else {
            // 没有使用无线唤醒，则清除其配置状态
            pwr_manager_wireless_mode_set(0);
            pwr_manager_start_mode_set(0);
            pwr_manager_cadperiod_set(0);
            pwr_manager_timer_wakeup_disable();

            /* 单独使用定时唤醒时 */
            if (WAKEUP_TIMER == config->wakeUpSrc || WAKEUP_GPIO_TIMER == config->wakeUpSrc) {
                if (WAKEUP_GPIO_TIMER == config->wakeUpSrc) {
                    gpio_used_flag = 1;
                }

                sleep_timer_ms = config->timerSrcCfg.timer;

                TRACE_MSG(WAKEUP_PRT_SW, "--> WAKEUP_TIMER: time.%d\r\n", config->timerSrcCfg.timer);
            }
            // 也没有使用定时唤醒，清除相关状态
            else {
                sleep_timer_ms = 0;

                if (WAKEUP_GPIO == config->wakeUpSrc) {
                    gpio_used_flag = 1;
                }
            }
        }
    }

    /* GPIO唤醒源单独配置 */
    for (int i = 0; i < 8; i++) {
        if ((gpio_used_flag) && (config->gpioSrcCfg.pinIdx & (1 << i))) {
            pwr_manager_exti_wakeup_enable(config->gpioSrcCfg.trigLevel, (1 << i));

            iomux_set((gpio_pin_e)i, IOMUX_GPIO);
            gpio_param.pin  = (gpio_pin_e)i;
            gpio_param.dir  = GPIO_DIR_IN;
            gpio_param.pull = (GPIO_PIN_A4 == i || GPIO_PIN_A5 == i) ? GPIO_PULL_NONE : (EXTI_LOW == config->gpioSrcCfg.trigLevel ? GPIO_PULL_UP : GPIO_PULL_DOWN);
            gpio_init(GPIOA, &gpio_param);

            TRACE_MSG(WAKEUP_PRT_SW, "--> WAKEUP_EXIT.%d: level.%d\r\n", i, config->gpioSrcCfg.trigLevel);
        } else {
            pwr_manager_exti_wakeup_disable((1 << i));

            if (i == GPIO_PIN_A4 || i == GPIO_PIN_A5) {
                iomux_set((gpio_pin_e)i, IOMUX_GPIO);
                ioout_set((gpio_pin_e)i, GPIO_PIN_LOW);

                gpio_param.pin  = (gpio_pin_e)i;
                gpio_param.dir  = GPIO_DIR_IN;
                gpio_param.pull = GPIO_PULL_DOWN;
                gpio_init(GPIOA, &gpio_param);
            }
        }
    }

    gpio_keep_set(ENABLE);

    /* 最后，进入休眠状态 */
    pwr_manager_sleep(sleep_timer_ms);

    return 0;
}

static int tx_slot_pos_find(uint32_t slot_idx, slot_pos_t *send_pos)
{
    int        ret              = 0;
    uint32_t   cur_abs_slot_idx = 0;
    uint32_t   tmp_abs_slot_idx = 0;
    uint32_t   tmp_rel_slot_idx = 0;
    uint8_t    tmp_slot_type    = 0;
    int        i                = 0;
    slot_pos_t pos_send         = {0};

    // 当前时隙绝对位置
    cur_abs_slot_idx = s_slot_info_report.frame_index * phy_config.init_cfg.slotNum + s_slot_info_report.slot_index;

    // 确定发送时隙的绝对位置，即 tmp_abs_slot_idx
    /* 0: to send immediately */
    if (0 == slot_idx) {
        /* 起始查找位置 */
        tmp_abs_slot_idx = cur_abs_slot_idx + MIN_SLOT_NUM_AHEAD;

        for (i = 0; i < phy_config.init_cfg.slotNum; i++) {
            tmp_rel_slot_idx = tmp_abs_slot_idx % phy_config.init_cfg.slotNum;
            tmp_slot_type    = phy_config.slot_cfg[tmp_rel_slot_idx].slot_type;
            if (SLOT_TYPE_TX_DATA == tmp_slot_type || SLOT_TYPE_GW_TX_DATA == tmp_slot_type) {
                break;
            }

            tmp_abs_slot_idx += 1;
        }

        if (i < phy_config.init_cfg.slotNum) {
            TRACE_MSG(API_PRT_SW, "send immediately: \r\n");
            ret = 0;
        } else {
            TRACE_MSG(API_PRT_SW, "### Can't find a tx slot nearby!\r\n");
            ret = -1;
        }
    } else { /* n: to send by specified slot */
        tmp_rel_slot_idx = slot_idx % phy_config.init_cfg.slotNum;
        tmp_slot_type    = phy_config.slot_cfg[tmp_rel_slot_idx].slot_type;

        if (SLOT_TYPE_TX_DATA != tmp_slot_type && SLOT_TYPE_GW_TX_DATA != tmp_slot_type) {
            TRACE_MSG(API_PRT_SW, "### No available tx-slot to be used!");
            ret = -1;
        } else {
            tmp_abs_slot_idx = (s_slot_info_report.frame_index + (slot_idx / phy_config.init_cfg.slotNum)) * phy_config.init_cfg.slotNum +
                               tmp_rel_slot_idx;

            // 指定的发送位置已错过，或者来不及准备数据，则改为使用下一帧同样的位置发送；
            if ((cur_abs_slot_idx >= tmp_abs_slot_idx) ||
                (cur_abs_slot_idx + MIN_SLOT_NUM_AHEAD > tmp_abs_slot_idx)) {
                tmp_abs_slot_idx += phy_config.init_cfg.slotNum;
            }

            TRACE_MSG(API_PRT_SW, "send specified: \r\n");
            ret = 0;
        }
    }

    if (0 == ret) {
        pos_send.frame_idx = tmp_abs_slot_idx / phy_config.init_cfg.slotNum;
        pos_send.slot_idx  = tmp_abs_slot_idx % phy_config.init_cfg.slotNum;

        if (send_pos) {
            *send_pos = pos_send;
        }

        TRACE_MSG(API_PRT_SW, "send (%d,%d)\r\n", pos_send.frame_idx, pos_send.slot_idx);

        return 0;
    } else {
        return -1;
    }
}

static int tx_slot_data_cache(slot_pos_t send_pos, uint8_t *data, uint16_t len)
{
    /* TX_FSM_LOADING 对应数据从 g_slot_tx.tx_buf 拷贝到 phy_tx_buf 的阶段，需要避开 */
    PHY_ASSERT_PRINT_RET((g_slot_tx.tx_fsm != TX_FSM_LOADING),
                         "### previous data loading remains to be completed!", -1);
    memcpy((uint8_t *)g_slot_tx.tx_buf, data, len);

    // 补零，则调整为按满载长度发，并将剩余部分置0
    memset((uint8_t *)(g_slot_tx.tx_buf + len), 0, (bbu_ctrl.slot_ctx[send_pos.slot_idx].pkt_byte * bbu_ctrl.slot_ctx[send_pos.slot_idx].pkt_block - len));
    len = bbu_ctrl.slot_ctx[send_pos.slot_idx].pkt_byte * bbu_ctrl.slot_ctx[send_pos.slot_idx].pkt_block;

    g_slot_tx.tx_len        = len;
    g_slot_tx.send_slot_pos = send_pos; // 用于时隙类型切换

    g_slot_tx.tx_fsm = TX_FSM_CACHED;
    TRACE_MSG(API_PRT_SW, " slot tx data cached, len.%d\r\n", len);

    return 0;
}

/**
 * @brief
 *
 * @param en tone enable
 * @param carrier_freq
 * @param tone_freq tone frequency offset
 * @param txp tx power
 * @return int
 */
static int txtone_set(uint8_t en, uint32_t carrier_freq, uint32_t tone_freq, int32_t txp)
{
    sys_ctrl14_u sys_ctrl14;

    bbu_disable(); // to ensure trx mode can be activated by solt start
    s_phy_init = 0;

    bbu_init();
    rf_init();
    tk2201_freq_set(carrier_freq, FREQ_TX_INIT);
    bbu_txtone_freq_set(tone_freq, en);
    bbu_trx_mode_next_set(BBU_TX_MODE_TONE, BBU_RX_MODE_IDLE);
    rf_rx_close();
    rfu_ctrl.rf_rx_status = 0;
    rf_tx_gain(txp);
    rf_tx_open();
    rfu_ctrl.rf_tx_status = 1;

    sys_ctrl14.data         = register_read((uint32_t)&SYSCTRL->sys_ctrl14.data);
    sys_ctrl14.b.bbu_enable = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl14.data, sys_ctrl14.data);

    TRACE_MSG(API_PRT_SW, " -> en:%d carrier freq: %d, tone freq: %d, txp:%d\r\n", en, carrier_freq, tone_freq, txp);

    return 0;
}

static int tssync_prepare(void)
{
    union mac_config_5_u mac_config_5 = {.data = 0};
    sys_ctrl14_u         sys_ctrl14   = {.data = 0};

    bbu_disable();
    bbu_intr_ctrl(INTR_TYPE_HDR, INTR_CTRL_DIS);
    phy_param_init();

    // 时隙结构：与bcn时隙等长的idle时隙
    bbu_ctrl.slot_num       = 1;
    mac_config_5.data       = register_read((uint32_t)&BBU_MAC->mac_config_5);
    mac_config_5.b.data_len = bbu_ctrl.slot_ctx[0].time_len; // 按照 tx bcn 时隙的来配置
    register_write((uint32_t)&BBU_MAC->mac_config_5, mac_config_5.data);
    bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_PACKET);
    bbu_nosyncin_set(1);
    bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv); // 按照 tx bcn 时隙的来配置

    // 关rf
    if (rfu_ctrl.rf_tx_status) {
        rf_tx_close();
        rfu_ctrl.rf_tx_status = 0;
    }
    rf_rx_close();
    rfu_ctrl.rf_rx_status = 0;

    // 使能bbu及tssync_intr
    bbu_intr_ctrl(INTR_TYPE_TIMESYNC, INTR_CTRL_EN);
    sys_ctrl14.data         = register_read((uint32_t)&SYSCTRL->sys_ctrl14);
    sys_ctrl14.b.bbu_enable = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl14, sys_ctrl14.data);

    ECLIC_EnableIRQ(BBU_IRQn);
    tk_printf("-> change to idle, waiting for ts signal...\r\n");

    return 0;
}

/**************************************** phy isr **********************************************/
RAMCODE_SECTION static int tx_slot_check(void)
{
    volatile uint8_t send_position_reached = 0;

    if (TX_FSM_CACHED == g_slot_tx.tx_fsm) {
        if ((bbu_ctrl.dbg_ctrl.frame_idx == g_slot_tx.send_slot_pos.frame_idx) &&
            (bbu_ctrl.slot_idx == g_slot_tx.send_slot_pos.slot_idx)) {
            // 到达发送时隙
            send_position_reached = 1;
        } else {
            // 极端情况下，会出现已错过发送时隙的现象，需要进行恢复
            if (bbu_ctrl.dbg_ctrl.frame_idx > g_slot_tx.send_slot_pos.frame_idx ||
                (bbu_ctrl.dbg_ctrl.frame_idx == g_slot_tx.send_slot_pos.frame_idx &&
                 bbu_ctrl.slot_idx > g_slot_tx.send_slot_pos.slot_idx)) {

                // tk_printf("### tx slot missed! now:%d.%d spc:%d.%d\r\n", bbu_ctrl.dbg_ctrl.frame_idx, bbu_ctrl.slot_idx,
                //           g_slot_tx.send_slot_pos.frame_idx, g_slot_tx.send_slot_pos.slot_idx);

                bbu_ctrl.dbg_ctrl.tx_slot_missed_cnt += 1;
                g_slot_tx.tx_fsm = TX_FSM_IDLE;
            }
        }
    }

    if (send_position_reached) {
        // => 当前发送位置处理流程：
        g_slot_tx.tx_fsm = TX_FSM_LOADING;

        /* 在发送位置时：不管动态使用方式还是静态使用方式，都需要开rf */
        rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].freq);

        bbu_ctrl.remaining_tx_len = txdata_send(g_slot_tx.send_slot_pos.slot_idx, (uint8_t *)g_slot_tx.tx_buf, g_slot_tx.tx_len);
        g_slot_tx.tx_len          = 0;
        g_slot_tx.tx_fsm          = TX_FSM_READY;

        return 1;
    } else {
        // => 当前非发送位置处理流程：

        /* 在非发送位置时：动态使用方式下，需关闭rf，用以模拟动态切成IDLE时隙；静态使用方式下，则需要开rf */
        if (TX_SLOT_STATE_DYNAMIC == phy_config.tx_slot_ctrl) {
            rf_idle_next_set();

            return 0;
        } else {
            if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
                uint8_t wr_bytes = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_byte;
                uint8_t test_tx_buf[wr_bytes];
                for (uint8_t i = 0; i < wr_bytes; i++) {
                    test_tx_buf[i] = rand() % 255;
                }
                txdata_send(bbu_ctrl.slot_idx, test_tx_buf, wr_bytes);
            } else {
                txdata_send(bbu_ctrl.slot_idx, NULL, 0);
            }
            rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].freq);

            return 0;
        }
    }
}

RAMCODE_SECTION static slot_type_e slot_cur_handle(void)
{
#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_HIGH;
#endif

    union ddc_u ddc       = {.data = 0};
    slot_type_e work_type = SLOT_TYPE_IDLE; // 实际充当的时隙类型，即上报上一时隙
    slot_type_e slot_type = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].slot_type;
    uint8_t     data_mode = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].rate_mode;

    // tk_printf("->c.%d t.%d\r\n", bbu_ctrl.slot_idx, slot_type);
    switch (slot_type) {
        case SLOT_TYPE_TX_BCN:
            if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode && bbu_ctrl.slot_idx == 0) {
                bbu_txbcn_bits_set(bbu_ctrl.bcn_bits); // 传递包块大小信息
            } else {
                rfu_ctrl.tx_lock_fail_cnt += rftx_next_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].freq);
                if (1 == bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].byte_len) {
                    bbu_txbcn_bits_set(phy_config.bcn_data[bbu_ctrl.slot_idx]);
                } else {
                    bbu_txbcn_bits_set(0);
                }
            }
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
            work_type = SLOT_TYPE_TX_BCN;
            break;

        case SLOT_TYPE_RX_BCN:
        case SLOT_TYPE_SCAN_BCN:
            bbu_agc_init(0);
            register_write((uint32_t)&BBU_RXTOP->ddc, 0);
            {
                union rx_ds_flt_2_u rx_ds_flt_2 = {.data = 0};
                rx_ds_flt_2.data                = register_read((uint32_t)&BBU_RXTOP->rx_ds_flt_2.data);
                rx_ds_flt_2.b.rx_match_bypass   = 0x01;
                register_write((uint32_t)&BBU_RXTOP->rx_ds_flt_2, rx_ds_flt_2.data);
            }

            {
                union dagc2_u            dagc2            = {.data = 0};
                union rx_agc_config_37_u rx_agc_config_37 = {.data = 0};

                dagc2.data          = register_read((uint32_t)&BBU_RXTOP->dagc2);
                dagc2.b.dagc2_alpha = 4;
                register_write((uint32_t)&BBU_RXTOP->dagc2, dagc2.data);

                rx_agc_config_37.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_37);
                rx_agc_config_37.b.gain_adj_tim = 200;
                register_write((uint32_t)&BBU_RXAGC->rx_agc_config_37, rx_agc_config_37.data);
            }

            rfu_ctrl.rx_lock_fail_cnt += rfrx_next_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].freq);
            bbu_rxagc_timeout_set(1);
            if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
                ddc.b.ddc_freq_ini = 0;
                register_write((uint32_t)&BBU_RXTOP->ddc, ddc.data);
            }

            /* 勿删。当前版本BCN和DATA都使用的auto gain方式，故无须重复配置；其他时隙有变更，则需要在此恢复 */
            // bbu_gain_set(BBU_AUTO_GAIN, 0x0f07);

            if (((SLOT_TYPE_RX_BCN == slot_type) && (SLOT_TYPE_MAX == bbu_ctrl.last_work_type)) ||
                (SLOT_TYPE_SCAN_BCN == slot_type)) {
                if (lbt_enable_mark == 0) {
                    bbu_nosyncin_set(0);
                }
                work_type = SLOT_TYPE_SCAN_BCN;
            } else {
                bbu_nosyncin_set(1);
                work_type = SLOT_TYPE_RX_BCN;
            }
            break;

        case SLOT_TYPE_IDLE:
            rf_idle_next_set();
            bbu_nosyncin_set(1);
            work_type = SLOT_TYPE_IDLE;
            break;

        case SLOT_TYPE_RX_DATA:
            bbu_ctrl.rx_pkt_cnt = 0;

            if (WORK_MODE_P2P_BURST != bbu_ctrl.work_mode) {
                rfu_ctrl.rx_lock_fail_cnt += rfrx_next_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].freq);
            }

            uint8_t  dagc2_alpha  = 0;
            uint32_t gain_adj_tim = 0;

            {
                union rx_ds_flt_2_u rx_ds_flt_2 = {.data = 0};
                rx_ds_flt_2.data                = register_read((uint32_t)&BBU_RXTOP->rx_ds_flt_2.data);
                rx_ds_flt_2.b.rx_match_bypass   = 0x0;
                register_write((uint32_t)&BBU_RXTOP->rx_ds_flt_2, rx_ds_flt_2.data);
            }

            if ((RATE_MODE_11 == data_mode) || (RATE_MODE_18 == data_mode) || (RATE_MODE_24 == data_mode)) { // from qiaoming
                dagc2_alpha  = 2;
                gain_adj_tim = 100;
            } else {
                dagc2_alpha  = 4;
                gain_adj_tim = 250;
            }

            {
                union dagc2_u            dagc2            = {.data = 0};
                union rx_agc_config_37_u rx_agc_config_37 = {.data = 0};

                dagc2.data          = register_read((uint32_t)&BBU_RXTOP->dagc2);
                dagc2.b.dagc2_alpha = dagc2_alpha;
                register_write((uint32_t)&BBU_RXTOP->dagc2, dagc2.data);

                rx_agc_config_37.data           = register_read((uint32_t)&BBU_RXAGC->rx_agc_config_37);
                rx_agc_config_37.b.gain_adj_tim = gain_adj_tim;
                register_write((uint32_t)&BBU_RXAGC->rx_agc_config_37, rx_agc_config_37.data);
            }
            bbu_agc_init(1);

            bbu_rxdata_init(bbu_ctrl.slot_idx);
            bbu_rxdata_set(data_mode);

            bbu_rxagc_timeout_set(0); // 50us
            bbu_nosyncin_set(1);

            if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
                ddc.b.ddc_freq_ini = bbu_ctrl.dbg_ctrl.tk8710_rx_cfo_ini;
                register_write((uint32_t)&BBU_RXTOP->ddc, ddc.data);
                bbu_cfo_track_by_bcn(bbu_ctrl.dbg_ctrl.bcn_cfo);
            }

            work_type = SLOT_TYPE_RX_DATA;
            break;

        case SLOT_TYPE_TX_DATA:
            bbu_ctrl.tx_pkt_cnt = 0;

            if (WORK_MODE_P2P_BURST != bbu_ctrl.work_mode) {
                if (tx_slot_check()) {
                    work_type = SLOT_TYPE_TX_DATA;
                } else {
                    work_type = SLOT_TYPE_IDLE;
                }
            } else {
                work_type = SLOT_TYPE_TX_DATA;
            }

            bbu_txdata_init(bbu_ctrl.slot_idx);
            bbu_txdata_set(data_mode);
            if (SYNC_8710 == phy_config.init_cfg.deviceMode) {
                bbu_cfo_track_by_bcn(bbu_ctrl.dbg_ctrl.bcn_cfo);
            }

            bbu_intr_ctrl(INTR_TYPE_TXBUF0, INTR_CTRL_EN);
            if (bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].pkt_block > 1) {
                bbu_intr_ctrl(INTR_TYPE_TXBUF1, INTR_CTRL_EN);
            } else {
                bbu_intr_ctrl(INTR_TYPE_TXBUF1, INTR_CTRL_DIS);
            }
            break;

        case SLOT_TYPE_TX_WAKEUP:
            work_type = SLOT_TYPE_TX_WAKEUP;
            break;

        case SLOT_TYPE_RX_WAKEUP:
            bbu_period_len_set(bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].time_len);
            bbu_intr_ctrl(INTR_TYPE_PERIOD, INTR_CTRL_EN);

            work_type = SLOT_TYPE_RX_WAKEUP;
            break;

        default:
            break;
    }

#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_LOW;
#endif

    return work_type;
}

RAMCODE_SECTION static void slot_next_handle(void)
{
#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_HIGH;
#endif

    slot_type_e slot_type;
    uint8_t     data_mode;

    // slot_idx 指向下一时隙
    bbu_ctrl.slot_idx++;
    bbu_ctrl.slot_idx %= bbu_ctrl.slot_num;

    slot_type = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].slot_type;
    data_mode = bbu_ctrl.slot_ctx[bbu_ctrl.slot_idx].rate_mode;

    // tk_printf("->n.%d t.%d\r\n", bbu_ctrl.slot_idx, slot_type);
    switch (slot_type) {
        case SLOT_TYPE_TX_BCN:
            if (bbu_param.bcn_mode < MAX_P2P_BCN_MODE) {
                bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
            } else {
                tk_printf("### the mode of txbcn can't be %d!\r\n", bbu_param.bcn_mode);
            }
            bbu_txbcn_next_set(bbu_ctrl.slot_idx);

            {
                union mac_config_7_u mac_config_7 = {.data = 0};

                mac_config_7.data       = register_read((uint32_t)&BBU_MAC->mac_config_7);
                mac_config_7.b.tx_delay = 9;
                register_write((uint32_t)&BBU_MAC->mac_config_7, mac_config_7.data);
            }
            break;

        case SLOT_TYPE_SCAN_BCN:
        case SLOT_TYPE_RX_BCN:
            bbu_rxbcn_next_set(bbu_ctrl.slot_idx);
            if (SLOT_TYPE_SCAN_BCN == slot_type) {
                bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_SCAN);
            } else {
                bbu_trx_mode_next_set(BBU_TX_MODE_IDLE, BBU_RX_MODE_BCN_PACKET);
            }

            {
                union mac_config_7_u mac_config_7 = {.data = 0};

                mac_config_7.data       = register_read((uint32_t)&BBU_MAC->mac_config_7);
                mac_config_7.b.tx_delay = 9;
                register_write((uint32_t)&BBU_MAC->mac_config_7, mac_config_7.data);
            }

            if (bbu_param.bcn_mode < MAX_P2P_BCN_MODE) { // bcn for p2p
                if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                    bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
                } else {
                    if (pwr_manager_wakeup_rf_cal_mode_get() == 1) {
                        bbu_intvlen_set(10);
                    } else {
                        bbu_intvlen_set(revisable_bcn_param[bbu_param.bcn_mode].bcn_intv);
                    }
                }
            } else if (bbu_param.bcn_mode >= 20 && bbu_param.bcn_mode <= 24) { // bcn for listen
                bbu_intvlen_set(0);
            } else {
                tk_printf("### the mode of rxbcn/scanbcn can't be %d!\r\n", bbu_param.bcn_mode);
            }

            break;

        case SLOT_TYPE_TX_DATA:
            bbu_intvlen_set(revisable_data_param[data_mode].data_intv);
            bbu_txdata_next_set();
            break;

        case SLOT_TYPE_RX_DATA:
            if (WORK_MODE_P2P_BURST != bbu_ctrl.work_mode) {
                {
                    union mac_config_7_u mac_config_7 = {.data = 0};

                    mac_config_7.data       = register_read((uint32_t)&BBU_MAC->mac_config_7);
                    mac_config_7.b.tx_delay = tx_delay_cfg[data_mode] + 1;
                    register_write((uint32_t)&BBU_MAC->mac_config_7, mac_config_7.data);
                }
            } else {
                bbu_ctrl.slot_ctx[1].pkt_byte  = immutable_data_param[data_mode].max_bytes_per_pkt;
                bbu_ctrl.slot_ctx[1].pkt_block = immutable_data_param[data_mode].max_pkt_num;
                bbu_ctrl.slot_ctx[1].time_len  = bbu_slotlen_cal(1);
            }

            bbu_intvlen_set(revisable_data_param[data_mode].data_intv);
            bbu_rxdata_next_set(); // 70us
            break;

        case SLOT_TYPE_IDLE:
            bbu_intvlen_set(revisable_data_param[data_mode].data_intv);
            bbu_idle_next_set(bbu_ctrl.slot_idx);
            break;

        case SLOT_TYPE_TX_WAKEUP:
        case SLOT_TYPE_RX_WAKEUP:
            break;

        default:
            break;
    }

    /* ts sync ctrl */
    if ((WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) &&
        (TS_CTRL_OUT_EN == bbu_ctrl.ts_ctrl)) {
        // 一帧仅发或收一次帧同步信号
        if (0 == bbu_ctrl.slot_idx) {
            bbu_ts_ctrl(bbu_ctrl.ts_ctrl);
        } else if (1 == bbu_ctrl.slot_idx) {
            bbu_ts_ctrl((enum ts_ctrl_e)(bbu_ctrl.ts_ctrl + 2)); // +2 正好是对应的禁能状态
        } else {
            // pass
        }
    }

#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_LOW;
#endif
}

RAMCODE_SECTION static void slot_last_handle(uint8_t cur_slot_idx, slot_type_e cur_work_type)
{
#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_HIGH;
#endif

    if (0xFF == bbu_ctrl.last_slot_idx) {
        bbu_ctrl.last_slot_idx  = cur_slot_idx;
        bbu_ctrl.last_work_type = cur_work_type;
    } else {
        if ((!lbt_enable_mark) && (WAKEUP_FSM_IDLE == s_wakeup_flag)) { // P2P时隙流转过程
            g_slot_intr_cnt++;

            s_slot_info_report.frame_index    = (((bbu_ctrl.slot_num - 1) == bbu_ctrl.last_slot_idx) ? (bbu_ctrl.dbg_ctrl.frame_idx - 1) : bbu_ctrl.dbg_ctrl.frame_idx);
            s_slot_info_report.slot_index     = bbu_ctrl.last_slot_idx;
            s_slot_info_report.slot_work_type = bbu_ctrl.last_work_type;

            /* 同步模式丢bcn重连时，清空一次缓存 */
            if (WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) {
                if ((1 == lost_bcn) && (1 == s_slot_info_report.frame_index) && (0 == bbu_ctrl.last_slot_idx)) {
                    lost_bcn = 0;
                    reset_tx_buf_poll();
                }
            }

            // 时隙处理结果更新
            // tk_printf("->l.%d t.%d\r\n", bbu_ctrl.last_slot_idx, bbu_ctrl.last_work_type);
            switch (bbu_ctrl.last_work_type) {
                case SLOT_TYPE_IDLE:
                    s_slot_info_report.slot_intr_type = IDLE_DONE;
                    break;

                case SLOT_TYPE_TX_DATA:
                    s_slot_info_report.slot_intr_type = TX_DONE;
                    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                        s_slot_info_report.frame_index = 1;
                        s_slot_info_report.slot_index  = 0;
                    }
                    break;

                case SLOT_TYPE_RX_DATA:
                    bbu_data_monitor();

                    /**
                     * 之所以将crc值再转存一道，是因为：
                     * 当前时隙如果还是RX时隙，则dbg_ctrl.hw_crc会在第一个rxbuf中断中就被重置为0
                     * 使用另外的变量存下来，可保证应用层在当前整个时隙长度内都可以正确获取到上一时隙处理结果
                     * dbg_ctrl.data_cnt, dbg_ctrl.rxbuf_select同理
                     */
                    s_rx_buf_sel  = bbu_ctrl.dbg_ctrl.rxbuf_select;
                    s_rx_slot_crc = bbu_ctrl.dbg_ctrl.hw_crc;
                    if (0 == s_rx_slot_crc) {
                        s_slot_info_report.slot_intr_type = RX_DONE;
                        s_rx_data_len                     = bbu_ctrl.dbg_ctrl.data_cnt;
                        s_rx_data_crc                     = bbu_ctrl.dbg_ctrl.data_crc;
                    } else {
                        s_slot_info_report.slot_intr_type = IDLE_DONE;
                        s_rx_data_len                     = 0;
                    }

                    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                        s_slot_info_report.frame_index = 1;
                        s_slot_info_report.slot_index  = 0;
                    }
                    break;

                case SLOT_TYPE_TX_BCN:
                    s_slot_info_report.slot_intr_type = TX_DONE;
                    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                        g_slot_intr_cnt--;
                    }
                    break;

                case SLOT_TYPE_RX_BCN:
                case SLOT_TYPE_SCAN_BCN:
                    if (bbu_ctrl.rxbcn_suc) {
                        bbu_ctrl.rxbcn_suc = 0;
                        if (WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) {
                            s_slot_info_report.slot_intr_type = RX_DONE;

                            s_rx_slot_crc = bbu_ctrl.dbg_ctrl.hw_crc;
                            s_rx_buf_sel  = bbu_ctrl.dbg_ctrl.rxbuf_select;
                            s_rx_data_len = bbu_ctrl.dbg_ctrl.data_cnt;

                            if (bbu_ctrl.dbg_ctrl.bcn_lost_cnt) {
                                bbu_ctrl.dbg_ctrl.bcn_lost_cnt = 0;
                            }
                        }
                    } else {
                        if ((WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) && (TS_CTRL_IN_EN != bbu_ctrl.ts_ctrl)) {
                            s_slot_info_report.slot_intr_type = IDLE_DONE;

                            if (SLOT_TYPE_RX_BCN == bbu_ctrl.last_work_type) {
                                bbu_ctrl.dbg_ctrl.bcn_lost_cnt++;
                                if (bbu_ctrl.dbg_ctrl.bcn_lost_cnt >= BCN_RESCAN_CTRL) {
                                    TRACE_MSG(TRX_PRT_SW, "no bcn, need start scan ...\r\n");
                                    slot_index_info_t info_report = s_slot_info_report;

                                    bbu_disable();
                                    phy_param_init();
                                    slot_config_display();
                                    bbu_enable();

                                    lost_bcn        = 1;
                                    g_slot_intr_cnt = 1;

                                    s_slot_info_report.frame_index    = info_report.frame_index;
                                    s_slot_info_report.slot_index     = info_report.slot_index;
                                    s_slot_info_report.slot_work_type = info_report.slot_work_type;
                                    s_slot_info_report.slot_intr_type = info_report.slot_intr_type;

#ifdef SLOT_CIRCULATION_DEBUG
                                    SWITCH_PIN_LOW;
#endif

                                    return;
                                } else {
                                    bbu_cfo_track_by_bcn(bbu_ctrl.dbg_ctrl.bcn_cfo);
                                }
                            }
                        }
                    }
                    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
                        g_slot_intr_cnt--;
                    }
                    break;

                default:
                    tk_printf("### unknown slot type.%d!\r\n", bbu_ctrl.last_work_type);
                    s_slot_info_report.slot_intr_type = IDLE_DONE;
                    break;
            }

            // 时隙号异常则不上报！
            if ((g_slot_intr_cnt > 0) && (s_slot_info_report.slot_index >= bbu_ctrl.slot_num)) {
                g_slot_intr_cnt -= 1;

                TRACE_MSG(TRX_PRT_SW, "### slot_idx error.%d-%d!\r\n", bbu_ctrl.slot_idx, s_slot_info_report.slot_index);
            }

#ifndef SLOT_CIRCULATION_DEBUG
            // 时隙中断管脚控制
            if ((phy_config.irq_cb) && (g_slot_intr_cnt) &&
                (((ASYN == phy_config.init_cfg.deviceMode) && (1 == bbu_ctrl.last_slot_idx)) ||
                 (((SYNC == phy_config.init_cfg.deviceMode) || (SYNC_8710 == phy_config.init_cfg.deviceMode)) &&
                  ((IRQ_ALL_SLOT == phy_config.init_cfg.irqMask) ||
                   ((IRQ_FIRST_SLOT == phy_config.init_cfg.irqMask) && (0 == bbu_ctrl.last_slot_idx)) ||
                   ((IRQ_LAST_SLOT == phy_config.init_cfg.irqMask) && ((bbu_ctrl.slot_num - 1) == bbu_ctrl.last_slot_idx)))))) {
                TRACE_MSG(FRM_PRT_SW, "slot.%d irqcb:", bbu_ctrl.last_slot_idx);
                phy_config.irq_cb(phy_config.init_cfg.irqCb.pinIdx);
            }
#endif

            // 同步模式下，最后一帧，需主动关闭BBU
            if ((WORK_MODE_P2P_SLOT == bbu_ctrl.work_mode) && (FRAME_CONTINUOUS != bbu_ctrl.frame_cnt) && ((bbu_ctrl.slot_num - 1) == bbu_ctrl.last_slot_idx)) {
                if (0 == (--bbu_ctrl.frame_cnt)) {
                    TRACE_MSG(FRM_PRT_SW, "-> frame_cnt.0, exit!\r\n");
                    rf_idle_next_set();
                    bbu_disable();
                    s_phy_init = 0;

#ifdef SLOT_CIRCULATION_DEBUG
                    SWITCH_PIN_LOW;
#endif

                    return;
                }
            }

            bbu_ctrl.last_slot_idx  = cur_slot_idx;
            bbu_ctrl.last_work_type = cur_work_type;
        } else if (WAKEUP_FSM_AWAKEN == s_wakeup_flag) { // 发送唤醒信号的流程  // clang-format skip
            // tk_printf("->l.%d t.%d\r\n", bbu_ctrl.last_slot_idx, bbu_ctrl.last_work_type); // clang-format skip
            if (FRAME_CONTINUOUS != bbu_ctrl.frame_cnt) {
                if (0 == (--bbu_ctrl.frame_cnt)) {
                    TRACE_MSG(FRM_PRT_SW, "-> frame_cnt.0, wakeup done!\r\n");
                    s_wakeup_flag = WAKEUP_FSM_IDLE;

                    bbu_disable();
                    s_phy_init = 0;
                    rf_tx_close(); // to make the DC disappearing
                    rfu_ctrl.rf_tx_status = 0;

                    g_slot_intr_cnt                   = 1;
                    s_slot_info_report.frame_index    = 1;
                    s_slot_info_report.slot_index     = 0;
                    s_slot_info_report.slot_intr_type = WAKEUP_DONE;
                }
            }

            bbu_ctrl.last_slot_idx  = cur_slot_idx;
            bbu_ctrl.last_work_type = cur_work_type;
        } else {
            // 侦听流程下不上报时隙处理结果
        }
    }

#ifdef SLOT_CIRCULATION_DEBUG
    SWITCH_PIN_LOW;
#endif
}

CODE_BACK_SECTION static void period_isr(void)
{
#ifdef SLOT_CIRCULATION_DEBUG
    INDICATE_PIN_LOW;
#endif
    bbu_intr_ctrl(INTR_TYPE_PERIOD, INTR_CTRL_DIS);

    if (s_wakeup_flag) { // 无线唤醒接收处理流程
        wakeup_config_t wakeup_config;
        ao_wakeup_param_get(&wakeup_config);

#if WAKEUP_DBG
        tk_printf(" wakeup_src.%x timer_time.%d period.%d\r\n", wakeup_config.wakeup_source, wakeup_config.timer_time, wakeup_config.period);
#endif

        // 未使用定时唤醒，则继续按照无线唤醒进入休眠
        if (0 == (wakeup_config.wakeup_source & WAKEUP_SOURCE_TIMER)) {
            pwr_manager_sleep(wakeup_config.period);
        } else {
            if (wakeup_config.timer_time <= wakeup_config.period) {
                pwr_manager_start_mode_set(0);
                pwr_manager_sleep(wakeup_config.timer_time);
            } else {
                pwr_manager_timer_time_set(wakeup_config.timer_time - wakeup_config.period); // 定时剩余时间
                pwr_manager_sleep(wakeup_config.period);
            }
        }
    }

#ifdef SLOT_CIRCULATION_DEBUG
    INDICATE_PIN_HIGH;
#endif
}

CODE_BACK_SECTION static void timingsync_isr(void)
{
    TRACE_MSG(TRX_PRT_SW, "-> timingsync_isr!\r\n");

    bbu_intr_ctrl(INTR_TYPE_TIMESYNC, INTR_CTRL_DIS);
    bbu_intr_ctrl(INTR_TYPE_HDR, INTR_CTRL_EN);

    // 衔接到正常的时隙流转流程
    bbu_ctrl.slot_num              = phy_config.init_cfg.slotNum;
    bbu_ctrl.dbg_ctrl.frame_idx    = 0;
    bbu_ctrl.dbg_ctrl.bcn_lost_cnt = 0;
    bbu_ctrl.slot_idx              = 0;
    bbu_ctrl.last_slot_idx         = 0xFF;
    bbu_ctrl.last_work_type        = SLOT_TYPE_MAX;

    header_isr();
}

CODE_BACK_SECTION static void txbuf_isr(uint8_t id)
{
#ifdef TRACE_DEBUG
    if (INTR_TYPE_TXBUF0 == id) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_TX0_START);
    } else if (INTR_TYPE_TXBUF1 == id) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_TX1_START);
    }
#endif

#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_HIGH;
#endif

    uint8_t  wr_bytes  = bbu_ctrl.slot_ctx[bbu_ctrl.last_slot_idx].pkt_byte;
    uint8_t  pkt_block = bbu_ctrl.slot_ctx[bbu_ctrl.last_slot_idx].pkt_block;
    uint32_t wr_len    = 0;

    bbu_ctrl.tx_pkt_cnt++;
    if (1 == bbu_ctrl.tx_pkt_cnt) {
        bbu_ctrl.dbg_ctrl.data_cnt = 0;
    }

    /* ignore the extra intr */
    if ((pkt_block > 1) && (bbu_ctrl.tx_pkt_cnt == (pkt_block - 1))) {
        if (bbu_ctrl.tx_pkt_cnt % 2) {
            bbu_intr_ctrl(INTR_TYPE_TXBUF0, INTR_CTRL_DIS);
        } else {
            bbu_intr_ctrl(INTR_TYPE_TXBUF1, INTR_CTRL_DIS);
        }
    }

    if (bbu_ctrl.tx_pkt_cnt >= pkt_block) {
        if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
            bbu_disable();
            rf_tx_close();
            rfu_ctrl.rf_tx_status = 0;

            phy_config.slot_cfg[1].len_type  = SLOT_LEN_BYTE;
            phy_config.slot_cfg[1].len_value = 0;

            slot_last_handle(0xff, 0);
        }
    }

#ifdef PERFORMANCE_TEST
    if (INTR_TYPE_TXBUF0 == id) {
        bbu_tx_write(INTR_TYPE_TXBUF0, g_slot_tx.tx_buf, 64);
    } else if (INTR_TYPE_TXBUF1 == id) {
        bbu_tx_write(INTR_TYPE_TXBUF1, g_slot_tx.tx_buf + 64, 64);
    }
    return;
#endif

    if (0 != bbu_ctrl.remaining_tx_len) {
        wr_len = (bbu_ctrl.remaining_tx_len <= wr_bytes ? bbu_ctrl.remaining_tx_len : wr_bytes);
        txdata_send_post(id, bbu_ctrl.dbg_ctrl.data_cnt, wr_len);
        bbu_ctrl.dbg_ctrl.data_cnt += wr_len;
        bbu_ctrl.remaining_tx_len -= wr_len;
    }

#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_LOW;
#endif
}

CODE_BACK_SECTION static void rxbuf_isr(uint8_t id)
{
#ifdef TRACE_DEBUG
    if (INTR_TYPE_RXBUF0 == id) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_RX0_START);
    } else if (INTR_TYPE_RXBUF1 == id) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_RX1_START);
    }
#endif

#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_HIGH;
#endif

    uint8_t                 read_bytes         = bbu_ctrl.slot_ctx[bbu_ctrl.last_slot_idx].pkt_byte;
    uint8_t                 pkt_block          = bbu_ctrl.slot_ctx[bbu_ctrl.last_slot_idx].pkt_block;
    int16_t                 snr                = 0;
    volatile static uint8_t data_crc_calc_ctrl = 0;
    static uint16_t         payload_len        = 0;
    uint8_t                 payload_offset     = 0;

    bbu_ctrl.rx_pkt_cnt++;
    if (1 == bbu_ctrl.rx_pkt_cnt) {
        bbu_ctrl.dbg_ctrl.sync_max_pos_total += bbu_sync_max_pos();
        bbu_ctrl.dbg_ctrl.sync_max_pos_cnt++;
        bbu_ctrl.dbg_ctrl.hw_crc   = 0;
        bbu_ctrl.dbg_ctrl.pkt_cnt  = 0;
        bbu_ctrl.dbg_ctrl.data_cnt = 0;
        /**
         * RX时隙接收的数据，也采用pingpong的方式进行缓存，
         * 防止连续RX时隙时，缓存的数据未被及时读走，而被下一RX时隙的接收过程破坏掉
         */
        bbu_ctrl.dbg_ctrl.rxbuf_select ^= 1;

        if (bbu_ctrl.dbg_ctrl.data_crc_en) {
            bbu_ctrl.dbg_ctrl.data_crc = CRC16_VALUE_INIT; // 0xffff 是 crc16_modbus 计算中crc的初始值
            payload_offset             = 2;
            data_crc_calc_ctrl         = 1;
        } else {
            data_crc_calc_ctrl = 0;
        }
    }

    snr = bbu_psk_snr();
    if (snr & 0x100) {
        snr -= 512;
    }
    snr >>= 2;

    // todo: crc错误，则不读取数据了
    bbu_ctrl.dbg_ctrl.data_snr = snr;
    bbu_ctrl.dbg_ctrl.hw_crc |= ((uint64_t)bbu_crc_err() << bbu_ctrl.dbg_ctrl.pkt_cnt); // 把每个包块的CRC保存在64bit的变量中
#if PHY_DEBUG
    crc_record[bbu_ctrl.dbg_ctrl.pkt_cnt] = bbu_crc_err(); // debug
    sf_record[bbu_ctrl.dbg_ctrl.pkt_cnt]  = bbu_sf();      // debug
#endif

    bbu_ctrl.dbg_ctrl.pkt_cnt++;

    if ((0 == bbu_ctrl.dbg_ctrl.hw_crc) && (bbu_ctrl.dbg_ctrl.data_cnt + read_bytes <= BBU_TRX_MAX)) {
        bbu_rx_read((enum intr_type_e)id, (uint8_t *)&phy_rx_buf[bbu_ctrl.dbg_ctrl.rxbuf_select][bbu_ctrl.dbg_ctrl.data_cnt], read_bytes);
        if (data_crc_calc_ctrl) {
            if (1 == bbu_ctrl.rx_pkt_cnt) {
                payload_len = *((uint16_t *)&phy_rx_buf[bbu_ctrl.dbg_ctrl.rxbuf_select][bbu_ctrl.dbg_ctrl.data_cnt]);
            }

            if ((bbu_ctrl.dbg_ctrl.data_cnt + read_bytes - 2) < payload_len) {
                bbu_ctrl.dbg_ctrl.data_crc = calc_crc16(bbu_ctrl.dbg_ctrl.data_crc, (uint8_t *)&phy_rx_buf[bbu_ctrl.dbg_ctrl.rxbuf_select][bbu_ctrl.dbg_ctrl.data_cnt + payload_offset],
                                                        (read_bytes - payload_offset));
                // tk_printf("%2d:pos.%3d,len.%2d -> %X\r\n", bbu_ctrl.rx_pkt_cnt, (bbu_ctrl.dbg_ctrl.data_cnt + payload_offset),
                //           (read_bytes - payload_offset), bbu_ctrl.dbg_ctrl.data_crc);
            } else {
                bbu_ctrl.dbg_ctrl.data_crc = calc_crc16(bbu_ctrl.dbg_ctrl.data_crc, (uint8_t *)&phy_rx_buf[bbu_ctrl.dbg_ctrl.rxbuf_select][bbu_ctrl.dbg_ctrl.data_cnt + payload_offset],
                                                        ((payload_len - bbu_ctrl.dbg_ctrl.data_cnt) + (2 - payload_offset)));
                // tk_printf("%2d:pos.%3d,len.%2d -> %X\r\n", bbu_ctrl.rx_pkt_cnt, (bbu_ctrl.dbg_ctrl.data_cnt + payload_offset),
                //           ((payload_len - bbu_ctrl.dbg_ctrl.data_cnt) + (2 - payload_offset)), bbu_ctrl.dbg_ctrl.data_crc);
                data_crc_calc_ctrl = 0;
            }
        }
        bbu_ctrl.dbg_ctrl.data_cnt += read_bytes;
    }

    if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode) {
        if (0 == bbu_sf() || 1 == bbu_sf()) {
            rf_rx_close();
            rfu_ctrl.rf_rx_status = 0;

            // 由于rx时隙的时长及包块是按多包配置的，收全数据后需要主动结束及上报结果
            bbu_disable();
            slot_last_handle(0xff, 0);

            bbu_enable();
        }
    } else {
        if (bbu_ctrl.rx_pkt_cnt >= pkt_block) {
            if (SYNC_8710 != phy_config.init_cfg.deviceMode) {
                if ((0 == bbu_ctrl.dbg_ctrl.hw_crc) &&
                    ((1 == pkt_block) && (bbu_sf() != 1))) {
                    bbu_ctrl.dbg_ctrl.hw_crc = 0xED;
                }
            }

            rf_rx_close();
            rfu_ctrl.rf_rx_status = 0;
        }
    }

#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_LOW;
#endif
}

CODE_BACK_SECTION static void bcn_isr(uint8_t id)
{
#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_HIGH;
#endif

#if MASTER_CNT_AVG
    static uint32_t mst_cnt_sum = 0;
    static uint32_t cnt         = 0;
    mst_cnt_sum += bbu_master_tim_cnt();
    cnt++;
    if (cnt >= 10) {
        tk_printf("MA:%d,BP:%d\n", mst_cnt_sum / cnt, mst_cnt_sum / cnt - BCN_SLOT_INTV_LEN - bbu_ctrl.txbcn_agclen[bbu_param.bcn_mode] - 116);
    }
    // tk_printf("mst:%d,slv:%d\n", bbu_master_tim_cnt(), bbu_slave_tim_cnt());
#endif

    if (!bbu_enable_flag) {
        return;
    }

    if (1 == pwr_manager_wakeup_rf_cal_mode_get()) { // 无线唤醒检测的 bcn 中断处理流程：
        wakeup_config_t wakeup_config;
        uint8_t         bcn_bits = bbu_rxbcn_bits_out();
        uint8_t         id       = 0;

        ao_wakeup_param_get(&wakeup_config);

        pwr_manager_sx_ldo_shutdown(); // todo: 是否还需要？

#if 1
        /* wakeup signal checked! */
        if ((WAKEUP_FSM_CHECK_STAGE_ONE == s_wakeup_flag) && ((0 == bcn_bits) || ((wakeup_config.wakeup_id % 32) == bcn_bits))) {
            TRACE_MSG(WAKEUP_PRT_SW, "bcn_isr, wakeup signal.1 checked!.%d-%d\r\n", bcn_bits, (wakeup_config.wakeup_id % 32));

            // 如果主机使用组id唤醒，则从机第二段扫描时，wakeup_id要修正为组id
            id = (0 == bcn_bits ? ((wakeup_config.wakeup_id / 32) * 32) : wakeup_config.wakeup_id);

            s_wakeup_flag = WAKEUP_FSM_CHECK_STAGE_TWO;
            bbu_disable(); // 如果第一段的扫描成功，则短时中断不会触发；未扫描到，则bcn中断不会触发，只执行短时中断
            bbu_wakeup_bcn_set(WAKEUP_SLAVE_STAGE_TWO, wakeup_config.wireless_mode, id, wakeup_config.freq, wakeup_config.period);
            bbu_enable();
        } else if (WAKEUP_FSM_CHECK_STAGE_TWO == s_wakeup_flag) {
            TRACE_MSG(WAKEUP_PRT_SW, "bcn_isr, wakeup signal.2 checked!.%d\r\n", bbu_rxbcn_bits_out());

            s_wakeup_flag = WAKEUP_FSM_IDLE;
            pwr_manager_wakeup_rf_cal_mode_set(0);
            pwr_manager_timer_wakeup_disable();
            bbu_disable();
        }
#else
        if (1 == bbu_bcn_syncon()) {
            /* wakeup signal 1 checked! */
            if (WAKEUP_FSM_CHECK_STAGE_ONE == s_wakeup_flag) {
#if WAKEUP_DBG
                tk_printf("bcn_isr, wakeup signal.1 checked!.%d\r\n", bbu_rxbcn_bits_out());
#endif
                s_wakeup_flag = WAKEUP_FSM_CHECK_STAGE_TWO;

                bbu_disable();
                bbu_wakeup_bcn_set(WAKEUP_SLAVE_STAGE_TWO, wakeup_config.wireless_mode, wakeup_config.wakeup_id, wakeup_config.freq, 0);
                bbu_enable();
            } else {
#if WAKEUP_DBG
                tk_printf("bcn_isr, wakeup signal.2 checked!.%d\r\n", bbu_rxbcn_bits_out());
#endif
                pwr_manager_wakeup_rf_cal_mode_set(0);
                pwr_manager_timer_wakeup_disable();
                bbu_disable();
            }
        } else {
#if WAKEUP_DBG
            tk_printf(" wakeup_src.%x timer_time.%d period.%d\r\n", wakeup_config.wakeup_source, wakeup_config.timer_time, wakeup_config.period);
#endif
            // 未使用定时唤醒，则继续按照无线唤醒进入休眠
            if (0 == (wakeup_config.wakeup_source & WAKEUP_SOURCE_TIMER)) {
                pwr_manager_sleep(wakeup_config.period);
            } else {
                if (wakeup_config.timer_time <= wakeup_config.period) {
                    pwr_manager_start_mode_set(0);
                    pwr_manager_sleep(wakeup_config.timer_time);
                } else {
                    pwr_manager_timer_time_set(wakeup_config.timer_time - wakeup_config.period); // 定时剩余时间
                    pwr_manager_sleep(wakeup_config.period);
                }
            }
        }
#endif
    } else if (lbt_enable_mark) { // 侦听的 bcn 中断处理流程：
        bbu_disable();
        TRACE_MSG(TRX_PRT_SW, "\r\n+b_i,l!\r\n");
        // count CFO
        int16_t bcn_cfo = bbu_bcn_2_1_cfo();
        bbu_cfo_track_by_bcn(bcn_cfo);

        bcn2_1_lbt();
        lbt_enable_mark++;
    } else { // P2P 通信的 bcn 中断处理流程：
        TRACE_MSG(TRX_PRT_SW, "\r\n+b_i,p!\r\n");
        uint8_t tmp_value = 0;
        uint8_t pkt_bytes = 0;
        uint8_t bcn_bits  = 0;

        bbu_nosyncin_set(1);
        bbu_bcn_rssi_intr();
        bbu_ctrl.dbg_ctrl.bcn_cfo = bbu_bcn_2_1_cfo();
        bbu_ctrl.dbg_ctrl.bcn_snr = (bbu_bcn_snr() >> 6);
        // bbu_ctrl.dbg_ctrl.rf_gain_code = bbu_rf_gain_code();

        // count CFO
        bbu_cfo_track_by_bcn(bbu_ctrl.dbg_ctrl.bcn_cfo);

        if (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode && bbu_ctrl.last_slot_idx == 0) { // 突发模式
            if ((bcn_bits = bbu_rxbcn_bits_out()) > BCN_BITS_MAX) {
                bbu_ctrl.rxbcn_suc = 0;
                TRACE_MSG(TRX_PRT_SW, "#bb_e:%d\r\n", bcn_bits);
            } else {
                tmp_value = bcn_bits * immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].byte_steps;
                if (tmp_value > immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].max_bytes_per_pkt) {
                    bbu_ctrl.rxbcn_suc = 0;
                    TRACE_MSG(TRX_PRT_SW, "#bb_o:%d,%d;%d,%d\r\n", bcn_bits, immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].byte_steps,
                              tmp_value, immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].max_bytes_per_pkt);
                } else {
                    pkt_bytes = immutable_data_param[bbu_ctrl.slot_ctx[1].rate_mode].max_bytes_per_pkt - tmp_value;

                    bbu_ctrl.slot_ctx[1].pkt_byte = pkt_bytes;
                    bbu_ctrl.dbg_ctrl.pkt_byte    = pkt_bytes;

                    bbu_ctrl.rxbcn_suc = 1;
                }
            }

            if (bbu_ctrl.rxbcn_suc != 1) {
                bbu_disable();
                bbu_enable();
            }
        } else { // 时隙模式
            bbu_ctrl.rxbcn_suc = 1;

            // 更新bcndata
            if (1 == bbu_ctrl.slot_ctx[bbu_ctrl.last_slot_idx].byte_len) {
                /**
                 * RX时隙接收的数据，也采用pingpong的方式进行缓存，
                 * 防止连续RX时隙时，缓存的数据未被及时读走，而被下一RX时隙的接收过程破坏掉
                 */
                bbu_ctrl.dbg_ctrl.rxbuf_select ^= 1;

                phy_rx_buf[bbu_ctrl.dbg_ctrl.rxbuf_select][0] = bbu_rxbcn_bits_out();

                bbu_ctrl.dbg_ctrl.hw_crc   = 0;
                bbu_ctrl.dbg_ctrl.data_cnt = 1;
            } else {
                bbu_ctrl.dbg_ctrl.hw_crc   = 1;
                bbu_ctrl.dbg_ctrl.data_cnt = 0;
            }
        }
    }

#ifdef SLOT_CIRCULATION_DEBUG
    TAIL_PIN_LOW;
#endif
}

CODE_BACK_SECTION static void header_isr(void)
{
#ifdef SLOT_CIRCULATION_DEBUG
    HEADER_PIN_HIGH;

    uint64_t dbg_slot0_time_stamp_now  = SysTimer_GetLoadValue();
    uint64_t dbg_slot0_time_stamp_diff = 0;

    if ((WORK_MODE_P2P_BURST != bbu_ctrl.work_mode) && (s_slot_info_report.frame_index > 1) && (0 == bbu_ctrl.last_slot_idx)) {
        if (1 == dbg_flag_check_time_stamp) {
            dbg_flag_check_time_stamp = 0;
            dbg_slot0_time_stamp_last = SysTimer_GetLoadValue();
        } else {
            dbg_slot0_time_stamp_diff = (dbg_slot0_time_stamp_now > dbg_slot0_time_stamp_last) ? (dbg_slot0_time_stamp_now - dbg_slot0_time_stamp_last) : (0xFFFFFFFFFFFFFFFF - 1 - dbg_slot0_time_stamp_last + dbg_slot0_time_stamp_now);
            // slot0的两次header中断之间的时间间隔如果超过帧长太多，则认为出现了时隙流转异常的情况
            if ((dbg_slot0_time_stamp_diff >> 5) > (dbg_frame_len + 2500)) {
                // INDICATE_PIN_PULSE;
                dbg_switch_err_cnt += 1;
            }

            dbg_slot0_time_stamp_last = SysTimer_GetLoadValue();
        }
    }
#endif
    // note: slot_next_handle 之后，bbu_ctrl.slot_idx 值会变更，会指向下一时隙，而不再是当前时隙
    uint8_t cur_slot_idx  = bbu_ctrl.slot_idx;
    uint8_t cur_work_type = SLOT_TYPE_IDLE;

    /* 更新当前帧序号 */
    if (!bbu_ctrl.slot_idx) {
        bbu_ctrl.dbg_ctrl.frame_idx += 1;
    }

    /* 当前时隙配置 */
    cur_work_type = slot_cur_handle();

    /* 下一时隙配置 */
    slot_next_handle();

    /* 上一时隙处理结果 */
    slot_last_handle(cur_slot_idx, cur_work_type);

#ifdef SLOT_CIRCULATION_DEBUG
    HEADER_PIN_LOW;
#endif
}

CODE_BACK_SECTION static void phy_isr(enum intr_type_e irq_idx)
{
    // tk_printf("intr_type:%d\n", irq_idx);
    if (INTR_TYPE_HDR == irq_idx) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_HDR_START);
        header_isr();
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_HDR_END);
    } else if (INTR_TYPE_BCN == irq_idx) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_BCN_START);
        bcn_isr(irq_idx);
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_BCN_END);
    } else if ((INTR_TYPE_RXBUF0 == irq_idx) || (INTR_TYPE_RXBUF1 == irq_idx)) {
        rxbuf_isr(irq_idx);
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_RX_END);
    } else if ((INTR_TYPE_TXBUF0 == irq_idx) || (INTR_TYPE_TXBUF1 == irq_idx)) {
        txbuf_isr(irq_idx);
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_TX_END);
    } else if (INTR_TYPE_PERIOD == irq_idx) {
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_PRD_START);
        period_isr();
        TRACE_DRV_ADD_EVENT(TRACE_EVENT_PRD_END);
    } else if (INTR_TYPE_TIMESYNC == irq_idx) {
        // trace_drv_add_event(TRACE_EVENT_TIMESYNC);
        timingsync_isr();
    }
}

CODE_BACK_SECTION void phy_irq_handler(void)
{
    enum intr_type_e intr_type;
    uint32_t         ck0;

    TRACE_DRV_ADD_EVENT(TRACE_EVENT_BBU_START);
    ECLIC_DisableIRQ(BBU_IRQn);
    intr_type = bbu_intr_type();
    // print("ori BBU_IRQ: Type %x\n", intr_type);
    bbu_intr_clear((enum intr_type_e)(intr_type & 0xff));
    // print("after clr BBU_IRQ: Type %x\n", intr_type);

    for (ck0 = 0; ck0 < INTR_TYPE_MAX; ck0++) {
        if ((intr_type >> ck0) & 0x1)
            phy_isr((enum intr_type_e)ck0);
    }

    ECLIC_EnableIRQ(BBU_IRQn);
    TRACE_DRV_ADD_EVENT(TRACE_EVENT_BBU_END);
}

/****************************************** static interface ***********************************************/
static uint16_t crc_table[256] = {
    0x0000, 0xC0C1, 0xC181, 0x0140, 0xC301, 0x03C0, 0x0280, 0xC241, 0xC601, 0x06C0, 0x0780, 0xC741, 0x0500, 0xC5C1, 0xC481, 0x0440,
    0xCC01, 0x0CC0, 0x0D80, 0xCD41, 0x0F00, 0xCFC1, 0xCE81, 0x0E40, 0x0A00, 0xCAC1, 0xCB81, 0x0B40, 0xC901, 0x09C0, 0x0880, 0xC841,
    0xD801, 0x18C0, 0x1980, 0xD941, 0x1B00, 0xDBC1, 0xDA81, 0x1A40, 0x1E00, 0xDEC1, 0xDF81, 0x1F40, 0xDD01, 0x1DC0, 0x1C80, 0xDC41,
    0x1400, 0xD4C1, 0xD581, 0x1540, 0xD701, 0x17C0, 0x1680, 0xD641, 0xD201, 0x12C0, 0x1380, 0xD341, 0x1100, 0xD1C1, 0xD081, 0x1040,
    0xF001, 0x30C0, 0x3180, 0xF141, 0x3300, 0xF3C1, 0xF281, 0x3240, 0x3600, 0xF6C1, 0xF781, 0x3740, 0xF501, 0x35C0, 0x3480, 0xF441,
    0x3C00, 0xFCC1, 0xFD81, 0x3D40, 0xFF01, 0x3FC0, 0x3E80, 0xFE41, 0xFA01, 0x3AC0, 0x3B80, 0xFB41, 0x3900, 0xF9C1, 0xF881, 0x3840,
    0x2800, 0xE8C1, 0xE981, 0x2940, 0xEB01, 0x2BC0, 0x2A80, 0xEA41, 0xEE01, 0x2EC0, 0x2F80, 0xEF41, 0x2D00, 0xEDC1, 0xEC81, 0x2C40,
    0xE401, 0x24C0, 0x2580, 0xE541, 0x2700, 0xE7C1, 0xE681, 0x2640, 0x2200, 0xE2C1, 0xE381, 0x2340, 0xE101, 0x21C0, 0x2080, 0xE041,
    0xA001, 0x60C0, 0x6180, 0xA141, 0x6300, 0xA3C1, 0xA281, 0x6240, 0x6600, 0xA6C1, 0xA781, 0x6740, 0xA501, 0x65C0, 0x6480, 0xA441,
    0x6C00, 0xACC1, 0xAD81, 0x6D40, 0xAF01, 0x6FC0, 0x6E80, 0xAE41, 0xAA01, 0x6AC0, 0x6B80, 0xAB41, 0x6900, 0xA9C1, 0xA881, 0x6840,
    0x7800, 0xB8C1, 0xB981, 0x7940, 0xBB01, 0x7BC0, 0x7A80, 0xBA41, 0xBE01, 0x7EC0, 0x7F80, 0xBF41, 0x7D00, 0xBDC1, 0xBC81, 0x7C40,
    0xB401, 0x74C0, 0x7580, 0xB541, 0x7700, 0xB7C1, 0xB681, 0x7640, 0x7200, 0xB2C1, 0xB381, 0x7340, 0xB101, 0x71C0, 0x7080, 0xB041,
    0x5000, 0x90C1, 0x9181, 0x5140, 0x9301, 0x53C0, 0x5280, 0x9241, 0x9601, 0x56C0, 0x5780, 0x9741, 0x5500, 0x95C1, 0x9481, 0x5440,
    0x9C01, 0x5CC0, 0x5D80, 0x9D41, 0x5F00, 0x9FC1, 0x9E81, 0x5E40, 0x5A00, 0x9AC1, 0x9B81, 0x5B40, 0x9901, 0x59C0, 0x5880, 0x9841,
    0x8801, 0x48C0, 0x4980, 0x8941, 0x4B00, 0x8BC1, 0x8A81, 0x4A40, 0x4E00, 0x8EC1, 0x8F81, 0x4F40, 0x8D01, 0x4DC0, 0x4C80, 0x8C41,
    0x4400, 0x84C1, 0x8581, 0x4540, 0x8701, 0x47C0, 0x4680, 0x8641, 0x8201, 0x42C0, 0x4380, 0x8341, 0x4100, 0x81C1, 0x8081, 0x4040};

#if 0
static uint16_t zero_crc_table[] = {
    0x40BF, 0xB001, 0xC071, 0x2400, 0x0024, 0x1B00, 0x001B, 0x0B40, 0xF00A, 0x0770, 0xE406, 0x0264, 0xEB03, 0x01AB, 0xBF40, 0xF0BE,
    0x7070, 0xE471, 0x2424, 0x1B24, 0x1B1B, 0x0B5B, 0xFB4A, 0xF77A, 0xE376, 0xE662, 0xE967, 0xEAA8, 0xBEEB, 0x4FFE, 0x80CE, 0x9401,
    0xC055, 0x3F00, 0x003F, 0x1040, 0xF011, 0x0C30, 0x140C, 0x0514, 0x0F05, 0x03CF, 0x5443, 0xF115, 0xCF30, 0x14CF, 0x5454, 0xFF55,
    0x3F3F, 0x107F, 0xE051, 0xFC21, 0x183C, 0x1118, 0x0A11, 0x0CCA, 0x578C, 0xA556, 0x3E25, 0xDBFF, 0x409B, 0xAB01, 0xC06A, 0x2F40,
    0xF02E, 0x1C70, 0xE41D, 0x0924, 0x1B09, 0x06DB, 0x5B46, 0xF2DA, 0x9B73, 0xE5DA, 0x9B64, 0xEB9A, 0x6B6B, 0xEF2A, 0xDF6E, 0xEC5E,
    0xF86D, 0xED39, 0x122D, 0x1DD2, 0x5D9D, 0xA99C, 0x69A9, 0x7EA9, 0x7EBE, 0x70FE, 0x80F1, 0x8441, 0x3044, 0x3330, 0x1433, 0x1554,
    0xFF14, 0x0FFF, 0x404F, 0xF401, 0xC035, 0x1700, 0x0017, 0x0E40, 0xF00F, 0x04B0, 0xB405, 0x0374, 0x2703, 0x0167, 0xEA40, 0xF0EB,
    0x4FB0, 0xB44E, 0x3434, 0xD735, 0x1717, 0x0E57, 0xFE4F, 0xF4BF, 0xB0B5, 0xB771, 0x2477, 0x2664, 0xEB27, 0x1AAB, 0xBF5B, 0xFBFE,
    0x807A, 0xE301, 0xC022, 0x1940, 0xF018, 0x0AF0, 0x440A, 0x07C4, 0x9306, 0x0213, 0xCD43, 0xF18C, 0xA5F0, 0x44A5, 0x7B84, 0x637B,
    0x2323, 0xD962, 0xE958, 0xFAE8, 0x4EFA, 0x43CE, 0x94C2, 0x9115, 0xCF50, 0x3CCF, 0x547C, 0xE155, 0x3F21, 0x18FF, 0x4058, 0xFA41,
    0x303A, 0x13B0, 0xB412, 0x0D34, 0xD70C, 0x05D7, 0x5E45, 0xF39F, 0x68B3, 0xB529, 0xDE74, 0x27DE, 0x58A7, 0xBA19, 0xCA7B, 0x238A,
    0xA7A2, 0xB926, 0xDA38, 0xD2DB, 0x5B92, 0xADDA, 0x9B2C, 0xDD9A, 0x6B5D, 0xF9AA, 0x7F79, 0xE2BE, 0x7062, 0xE9F1, 0x8428, 0x1E84,
    0x631E, 0x08E3, 0x8949, 0xF648, 0x36F6, 0x46B6, 0xB6C7, 0x92F7, 0x86D3, 0x9DC7, 0x92DC, 0x9993, 0x6DD9, 0x9AAC, 0x7D9A, 0x6BFD,
    0x81AA, 0x7F01, 0xC0BE, 0x7040, 0xF071, 0x2430, 0x1424, 0x1B14, 0x0F1B, 0x0B4F, 0xF44A, 0xF775, 0xE736, 0x1667, 0xEA57, 0xFEAB,
    0xBFBF, 0xB0FE, 0x8031, 0xD441, 0x3014, 0x0F30, 0x140F, 0x0454, 0xFF05, 0x033F, 0x1043, 0xF151, 0xFC30, 0x14FC, 0x4114, 0x0F41,
    0x30CF, 0x5470, 0xE455, 0x3F24, 0x1B3F, 0x105B, 0xFB51, 0xFC3A, 0x137C, 0xE112, 0x0D61, 0xE8CC, 0x55E8, 0x4E55, 0x3F8E, 0x64BF,
    0xB025, 0xDB71, 0x241B, 0x0B64, 0xEB0A, 0x076B, 0xEF46, 0xF26E, 0xEC73, 0xE5AD, 0xBD24, 0x1BBD, 0x71DB, 0x5B31, 0xD49A, 0x6B54,
    0xFF6A, 0x2F7F, 0xE06E, 0xEC61, 0xE82D, 0x1D28, 0x1E1D, 0x09DE, 0x5889, 0xA699, 0x6A66, 0x2AEA, 0x8FAB, 0xBFCE, 0x943E, 0xD015,
    0xCF11, 0x0C0F, 0x044C, 0xF505, 0x0335, 0x17C3, 0x5157, 0xFE10, 0xCCFF, 0x408C, 0xA541, 0x3065, 0x2BF0, 0x442B, 0x1F04, 0xC31E,
    0x0843, 0xF149, 0xF630, 0x14F6, 0x4694, 0xAF47, 0x32EF, 0x8C73, 0xE5CD, 0x9524, 0x1B95, 0x6FDB, 0x5B2F, 0xDC1A, 0xCB5D, 0xF90A,
    0x0779, 0xE2C6, 0x5262, 0xE9D3, 0x9DA8, 0xBE9C, 0x69BE, 0x70E9, 0x8EB1, 0x744E, 0x34F4, 0x8735, 0x1747, 0x3257, 0xFE73, 0xE5BF,
    0xB0A4, 0xBBB1, 0x747B, 0x2334, 0xD722, 0x1957, 0xFE58, 0xFAFF, 0x40BA, 0xB3C1, 0x9072, 0x2510, 0xCC24, 0x1BCC, 0x551B, 0x0B15,
    0xCFCA, 0x574F, 0xF416, 0xCE75, 0xE70F, 0x04A7, 0xBA45, 0xF37B, 0x23B3, 0xB562, 0xE934, 0xD7E8, 0x4ED7, 0x5E0E, 0xC4DF, 0x9885,
    0xA359, 0x3A63, 0x297A, 0xE3A8, 0xBEE2, 0x493E, 0xD0C8, 0x96D1, 0x5C56, 0x3EDC, 0x993F, 0x10D9, 0x9AD1, 0x5C5A, 0x3BDC, 0x993A,
    0x1319, 0xCAD2, 0x5D4A, 0xF7DC, 0x99F6, 0x4619, 0xCA87, 0x628A, 0xA7E3, 0x89E6, 0x8A08, 0xC68B, 0x6786, 0xA2E6, 0x8A23, 0xD9CB,
    0x9798, 0xAA96, 0x6E2A, 0xDFEF, 0x8C9E, 0xA80D, 0xC569, 0x2E05, 0x03EE, 0x4C83, 0xA10D, 0xC560, 0x28C5, 0x53E8, 0x4E53, 0x3D0E,
    0xC4BC, 0xB1C5, 0x5371, 0x2493, 0x6D64, 0xEB6C, 0x2DEB, 0x4F6D, 0xED8E, 0x646D, 0xEDA5, 0x7B2D, 0x1DBB, 0x735D, 0xF9B2, 0x7579,
    0xE2B4, 0x77E2, 0x49F7, 0x8608, 0xC687, 0x6286, 0xA2E3, 0x89E3, 0x89C8, 0x9688, 0x6696, 0x6EE6, 0x8AEF, 0x8CCB, 0x97CD, 0x9556,
    0x3E15, 0xCFFF, 0x408F, 0xA401, 0xC065, 0x2B00, 0x002B, 0x1F40, 0xF01E, 0x0870, 0xE409, 0x0624, 0x1B06, 0x029B, 0xAB43, 0xF1EA,
    0x8F70, 0xE48E, 0x6464, 0xEB65, 0x2B2B, 0x1F6B, 0xEF5E, 0xF86E, 0xEC79, 0xE22D, 0x1D22, 0x199D, 0xA9D8, 0x5AA9, 0x7E9A, 0x6BFE,
    0x80EA, 0x8F01, 0xC04E, 0x3440, 0xF035, 0x1730, 0x1417, 0x0E54, 0xFF0F, 0x04BF, 0xB045, 0xF371, 0x2433, 0x1564, 0xEB14, 0x0FEB,
    0x4F4F, 0xF40E, 0xC475, 0xE705, 0x0327, 0x1A43, 0xF15B, 0xFBB0, 0xB4FA, 0x4334, 0xD742, 0x3157, 0xFE70, 0xE4FF, 0x40A4, 0xBB41,
    0x307B, 0x2370, 0xE422, 0x1964, 0xEB18, 0x0AEB, 0x4F4A, 0xF7CE, 0x9476, 0xE615, 0xCF27, 0x1A8F, 0xA45B, 0xFBE5, 0x8B3A, 0x130B,
    0xC752, 0xFD46, 0xF27C, 0xE1F3, 0x45A1, 0xB884, 0x63B8, 0x7263, 0x2932, 0xD5A8, 0xBED4, 0x5FBE, 0x70DF, 0x9831, 0xD459, 0x3A14,
    0x0F3A, 0x138F, 0xA452, 0xFD25, 0xDB3C, 0x11DB, 0x5B51, 0xFC9A, 0x6B7C, 0xE16A, 0x2F61, 0xE8EE, 0x4C68, 0xEE4D, 0x352E, 0x1CB5,
    0xB7DD, 0x5977, 0x2619, 0xCAE7, 0x4A8A, 0xA7CB, 0x97E6, 0x8A16, 0xCE0B, 0xC78F, 0xA486, 0xA225, 0xDB63, 0x299B, 0xAB68, 0xEEAA,
    0x7F6E, 0xECFE, 0x806D, 0xED41, 0x302D, 0x1DF0, 0x441D, 0x0984, 0x6309, 0x06A3, 0x7946, 0xF2F8, 0x82F3, 0x45C2, 0x91C4, 0x9390,
    0x6C93, 0x6D2C, 0xDD6C, 0x2DDD, 0x59ED, 0x4D99, 0x6A8D, 0x65AA};
#endif

void crc_table_init(void)
{
    uint16_t          polynomial = 0xa001; // 0x8005 倒序
    volatile uint16_t crc        = 0;

    for (int i = 0; i < 256; i++) {
        crc = i;
        for (int j = 8; j > 0; j--) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ polynomial;
            } else {
                crc >>= 1;
            }
        }

        crc_table[i] = crc;
    }

    // 打印CRC表以验证
    for (int i = 0; i <= 255; i++) {
        tk_printf("0x%04X,%c", crc_table[i], (0 == ((i + 1) % 16) || i == 255 ? '\n' : ' '));
    }
}

void zero_crc_calc(void)
{
    uint16_t crc_result[600];
    uint8_t  zero_array[600] = {0};

    for (int i = 1; i <= 600; i++) {
        crc_result[i - 1] = calc_crc16(CRC16_VALUE_INIT, zero_array, i);
    }

    tk_printf("uint16_t zero_crc_table[] = {");
    for (int i = 0; i < 600; i++) {
        tk_printf("0x%04X,", crc_result[i]);
        if ((i + 1) % 16 == 0) {
            tk_printf("\n");
        }
    }
    tk_printf("};\n");
}

// crc16_modbus
static uint16_t calc_crc16(uint16_t crc, uint8_t *buf, uint16_t len)
{
    TRACE_DRV_ADD_EVENT(TRACE_EVENT_MEAS_START);
    uint8_t *pdata = buf;

    uint8_t group = len >> 3; // len / 8
    uint8_t left  = len & 7;  // len % 8

    for (int i = 0; i < group; i++) {
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 8) ^ crc_table[((crc & 0xff) ^ *pdata++)];
        }
    }

    for (int i = 0; i < left; i++) {
        crc = (crc >> 8) ^ crc_table[((crc & 0xff) ^ *pdata++)];
    }

    TRACE_DRV_ADD_EVENT(TRACE_EVENT_MEAS_END);

    // tk_printf("-> calc_crc.%X\r\n", crc);

    return crc;
}

static void clear_tx_buf_poll(void)
{
    memset((uint8_t *)s_tx_buf_poll, 0, sizeof(s_tx_buf_poll));
    s_tx_buf_remain = 0;
}

static void clear_set_tx_buf(uint8_t begin_slot_idx, uint8_t slot_num, uint8_t *clear_tx_buf_flag)
{
    uint16_t tx_buf_num = *((uint16_t *)(&s_tx_buf_poll[0]));
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    for (int i = 0; i < tx_buf_num; i++) {
        uint8_t tx_slot_idx = s_tx_buf_poll[4 + tx_buf_ram * i];
        if ((0 != tx_slot_idx) && (tx_slot_idx >= begin_slot_idx) && (tx_slot_idx < begin_slot_idx + slot_num) &&
            clear_tx_buf_flag[tx_slot_idx - begin_slot_idx]) {
            *((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * i + 5])) = 0;
            s_tx_buf_remain++;
        }
    }
}

static void init_tx_buf_poll(uint16_t tx_buf_len)
{
    uint16_t tx_buf_ram = tx_buf_len + 7;
    uint16_t tx_buf_num = (sizeof(s_tx_buf_poll) - 4) / tx_buf_ram;

    memset((uint8_t *)s_tx_buf_poll, 0, sizeof(s_tx_buf_poll));
    *((uint16_t *)(&s_tx_buf_poll[0])) = tx_buf_num;
    *((uint16_t *)(&s_tx_buf_poll[2])) = tx_buf_ram;
    s_tx_buf_remain                    = tx_buf_num;
}

static void reset_tx_buf_poll(void)
{
    uint16_t tx_buf_num = *((uint16_t *)(&s_tx_buf_poll[0]));
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    memset((uint8_t *)s_tx_buf_poll, 0, sizeof(s_tx_buf_poll));
    *((uint16_t *)(&s_tx_buf_poll[0])) = tx_buf_num;
    *((uint16_t *)(&s_tx_buf_poll[2])) = tx_buf_ram;
    s_tx_buf_remain                    = tx_buf_num;
}

static void get_tx_buf_len(uint16_t *tx_buf_len)
{
    if (*((uint16_t *)(&s_tx_buf_poll[2])) > 7) {
        *tx_buf_len = *((uint16_t *)(&s_tx_buf_poll[2])) - 7;
    } else {
        *tx_buf_len = 0;
    }
}

static void get_tx_data(uint8_t tx_slot_idx, uint8_t **data, uint16_t *data_len)
{
    int      tx_buf_idx = -1;
    uint32_t tx_buf_cnt = 0xFFFFFFFF;
    uint16_t tx_buf_num = *((uint16_t *)(&s_tx_buf_poll[0]));
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    for (int i = 0; i < tx_buf_num; i++) {
        uint32_t cnt = *((uint32_t *)(&s_tx_buf_poll[4 + tx_buf_ram * i + 1]));
        if ((*((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * i + 5])) > 0) &&
            (s_tx_buf_poll[4 + tx_buf_ram * i] == tx_slot_idx) && (cnt < tx_buf_cnt)) {
            tx_buf_idx = i;
            tx_buf_cnt = cnt;
        }
    }

    if (tx_buf_idx >= 0) {
        *data     = (uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 7];
        *data_len = *((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 5]));

        *((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 5])) = 0;
        s_tx_buf_remain++;
    } else {
        *data     = NULL;
        *data_len = 0;
    }
}

static int find_free_tx_buf()
{
    uint16_t tx_buf_num = *((uint16_t *)(&s_tx_buf_poll[0]));
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    for (int i = 0; i < tx_buf_num; i++) {
        if (*((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * i + 5])) == 0) {
            return i;
        }
    }

    return -1;
}

static void fill_tx_buf(int free_tx_buf_idx, uint8_t slot_idx, uint8_t *data, uint16_t data_len, uint16_t crc)
{
    uint16_t offset     = 0;
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx]                       = slot_idx;
    *((uint32_t *)(&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 1])) = ++s_tx_buf_cnt;
    if (phy_config.init_cfg.addtlFuncMask & 0x1) {
        memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 7], (uint8_t *)&data_len, 2);
        offset += 2;
    }
    memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 7 + offset], data, data_len);
    if (phy_config.init_cfg.addtlFuncMask & 0x2) {
        memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 7 + offset + data_len], (uint8_t *)&crc, 2);
        offset += 2;
    }
    if ((WAKEUP_DATA_SEND == s_wakeup_data_state) && (WORK_MODE_P2P_BURST == bbu_ctrl.work_mode)) {
        s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 7 + offset + data_len] = s_wakeup_data_id;
        *((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 5]))   = data_len + offset + 1;
    } else {
        *((uint16_t *)(&s_tx_buf_poll[4 + tx_buf_ram * free_tx_buf_idx + 5])) = data_len + offset;
    }
    s_tx_buf_remain--;
}

static void direct_send(uint8_t slot_idx, uint8_t *data, uint16_t data_len, uint16_t crc)
{
    uint16_t offset = 0;

    *((uint16_t *)(&s_tx_buf_poll[0])) = 0;
    *((uint16_t *)(&s_tx_buf_poll[2])) = 0;
    if (phy_config.init_cfg.addtlFuncMask & 0x1) {
        memcpy((uint8_t *)&s_tx_buf_poll[4], (uint8_t *)&data_len, 2);
        offset += 2;
    }
    memcpy((uint8_t *)&s_tx_buf_poll[4 + offset], data, data_len);
    if (phy_config.init_cfg.addtlFuncMask & 0x2) {
        memcpy((uint8_t *)&s_tx_buf_poll[4 + offset + data_len], (uint8_t *)&crc, 2);
        offset += 2;
    }
    tk86xx_phy_data_transmit(slot_idx, (uint8_t *)&s_tx_buf_poll[4], data_len + offset);
}

static void direct_send_tx_buf(uint8_t tx_buf_idx, uint8_t *data, uint16_t data_len, uint16_t crc)
{
    uint16_t offset     = 0;
    uint16_t tx_buf_ram = *((uint16_t *)(&s_tx_buf_poll[2]));

    if (phy_config.init_cfg.addtlFuncMask & 0x1) {
        memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 7], (uint8_t *)&data_len, 2);
        offset += 2;
    }
    memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 7 + offset], data, data_len);
    if (phy_config.init_cfg.addtlFuncMask & 0x2) {
        memcpy((uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 7 + offset + data_len], (uint8_t *)&crc, 2);
        offset += 2;
    }
    tk86xx_phy_data_transmit(0, (uint8_t *)&s_tx_buf_poll[4 + tx_buf_ram * tx_buf_idx + 7], data_len + offset);
}
