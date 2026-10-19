#ifndef __MAC_API_H__
#define __MAC_API_H__

#include <stdint.h>

#define FREQ_MIN               50000000
#define FREQ_MAX               1040000000
#define UP_NUM_MAX             100
#define INVALID_IDX            0xFF
#define FIXED_BRD_SLOT_INDEX   1
#define CHANGED_BRD_SLOT_INDEX 3

#define GW_POWER               24
#define GW_RSSI                -95
#define SNR_BEGIN              7
#define SNR_OFFSET             3

typedef enum {
    MAC_SUCCESS, // MAC调用成功
    MAC_FAILED,  // MAC调用失败
} MacRet;

typedef enum {
    MAC_LAN_SYNC,      // LAN同步模式
    MAC_LAN_ASYN,      // LAN异步模式
    MAC_WAN_SYNC_A,    // WAN同步CLASS A模式
    MAC_WAN_SYNC_C,    // WAN同步CLASS C模式
    MAC_SEND_TEST,     // 发射测试模式
    MAC_RCV_TEST,      // 接收测试模式
    MAC_WAN_SEND_TEST, // WAN接收测试模式
    MAC_WAN_RCV_TEST,  // WAN接收测试模式
} MacDeviceMode;

typedef enum {
    MAC_N40_DBM = -40, // -40dBm
    MAC_N39_DBM,       // -39dBm
    MAC_N38_DBM,       // -38dBm
    MAC_N37_DBM,       // -37dBm
    MAC_N36_DBM,       // -36dBm
    MAC_N35_DBM,       // -35dBm
    MAC_N34_DBM,       // -34dBm
    MAC_N33_DBM,       // -33dBm
    MAC_N32_DBM,       // -32dBm
    MAC_N31_DBM,       // -31dBm
    MAC_N30_DBM,       // -30dBm
    MAC_N29_DBM,       // -29dBm
    MAC_N28_DBM,       // -28dBm
    MAC_N27_DBM,       // -27dBm
    MAC_N26_DBM,       // -26dBm
    MAC_N25_DBM,       // -25dBm
    MAC_N24_DBM,       // -24dBm
    MAC_N23_DBM,       // -23dBm
    MAC_N22_DBM,       // -22dBm
    MAC_N21_DBM,       // -21dBm
    MAC_N20_DBM,       // -20dBm
    MAC_N19_DBM,       // -19dBm
    MAC_N18_DBM,       // -18dBm
    MAC_N17_DBM,       // -17dBm
    MAC_N16_DBM,       // -16dBm
    MAC_N15_DBM,       // -15dBm
    MAC_N14_DBM,       // -14dBm
    MAC_N13_DBM,       // -13dBm
    MAC_N12_DBM,       // -12dBm
    MAC_N11_DBM,       // -11dBm
    MAC_N10_DBM,       // -10dBm
    MAC_N9_DBM,        // -9dBm
    MAC_N8_DBM,        // -8dBm
    MAC_N7_DBM,        // -7dBm
    MAC_N6_DBM,        // -6dBm
    MAC_N5_DBM,        // -5dBm
    MAC_N4_DBM,        // -4dBm
    MAC_N3_DBM,        // -3dBm
    MAC_N2_DBM,        // -2dBm
    MAC_N1_DBM,        // -1dBm
    MAC_P0_DBM,        // 0dBm
    MAC_P1_DBM,        // 1dBm
    MAC_P2_DBM,        // 2dBm
    MAC_P3_DBM,        // 3dBm
    MAC_P4_DBM,        // 4dBm
    MAC_P5_DBM,        // 5dBm
    MAC_P6_DBM,        // 6dBm
    MAC_P7_DBM,        // 7dBm
    MAC_P8_DBM,        // 8dBm
    MAC_P9_DBM,        // 9dBm
    MAC_P10_DBM,       // 10dBm
    MAC_P11_DBM,       // 11dBm
    MAC_P12_DBM,       // 12dBm
    MAC_P13_DBM,       // 13dBm
    MAC_P14_DBM,       // 14dBm
    MAC_P15_DBM,       // 15dBm
    MAC_P16_DBM,       // 16dBm
    MAC_P17_DBM,       // 17dBm
    MAC_P18_DBM,       // 18dBm
    MAC_P19_DBM,       // 19dBm
    MAC_P20_DBM,       // 20dBm
} MacTxPower;

typedef enum {
    MAC_RATE_MODE_5  = 5,  // 速率模式5，传输速率934bps
    MAC_RATE_MODE_6  = 6,  // 速率模式6，传输速率1868bps
    MAC_RATE_MODE_7  = 7,  // 速率模式7，传输速率3736bps
    MAC_RATE_MODE_8  = 8,  // 速率模式8，传输速率7472bps
    MAC_RATE_MODE_9  = 9,  // 速率模式9，传输速率14946bps
    MAC_RATE_MODE_10 = 10, // 速率模式10，传输速率29891bps
    MAC_RATE_MODE_11 = 11, // 速率模式11，传输速率59783bps
    MAC_RATE_MODE_18 = 18, // 速率模式18，传输速率85106bps
    MAC_RATE_MODE_24 = 24, // 速率模式24，传输速率155761bps
} MacRateMode;

typedef enum {
    SEND_DIRECTLY, // 直接发送
    LBT,           // 发包前侦听信道，仅适用于异步模式
} SendPolicy;

typedef enum {
    MAC_SECURITY_NONE, // 不带MIC且不加密
    MAC_MIC,           // MIC校验且不加密
    MAC_TEA,           // 不带MIC且TEA加密
    MAC_MIC_TEA,       // MIC校验且TEA加密
    MAC_AES,           // 不带MIC且AES128加密
    MAC_MIC_AES,       // MIC校验且AES128加密
} SecurityMode;

typedef enum {
    FREQ_HOP_OFF,    // 关闭跳频
    FREQ_HOP_MANUAL, // 指定频点列表的序号跳频，频点列表由MacFreqCfg中定义
    FREQ_HOP_AUTO,   // 自动跳频
} FreqHopMode;

typedef enum {
    POWER_CTRL_OFF,         // 关闭功率控制
    POWER_OPEN_LOOP_CTRL,   // 开环功率控制
    POWER_CLOSED_LOOP_CTRL, // 闭环功率控制
} PowerCtrlMode;

typedef enum {
    RATE_CTRL_OFF, // 关闭速率控制
    RATE_CTRL_ON,  // 打开速率控制
} RateCtrlMode;

typedef enum {
    MAC_WAKEUP_GPIO,                // GPIO唤醒
    MAC_WAKEUP_TIMER,               // 定时唤醒
    MAC_WAKEUP_WIRELESS,            // 无线唤醒
    MAC_WAKEUP_GPIO_TIMER,          // GPIO和定时组合唤醒
    MAC_WAKEUP_GPIO_WIRELESS,       // GPIO和无线组合唤醒
    MAC_WAKEUP_TIMER_WIRELESS,      // 定时和无线组合唤醒
    MAC_WAKEUP_GPIO_TIMER_WIRELESS, // GPIO、定时和无线组合唤醒
} MacWakeUpSrc;

typedef enum {
    MAC_CLK_RC,
    MAC_CLK_OSC32K,
} MacClkSrc;

typedef enum {
    DEVICE_MODE, // 设置后需要重新入网
    DEVICE_EUI,  // 设置后需要重新入网
    FREQ_CFG,    // 设置后需要重新入网
    FREQ_SLOT,   // 设置后需要重新入网
    TX_POWER,    // 设置后需要重新入网
    RATE_MODE,   // 设置后需要重新入网
    SEND_POLICY_CFG,
    SECURITY_CFG, // 设置后需要重新入网
    POWER_CTRL,
    RATE_CTRL,
    SLEEP_CFG,
    TIMEOUT_CFG,
    JOIN_THR,
    OFFSET_FREQ,
    OFFSET_POWER,
    ALL_POWER_OFFSET,
    OFFSET_RSSI,
    WRITE_REG,

    VERSION = 100,   // 版本号，查询返回MacVerInfo结构体
    BOOT_MODE,       // 启动模式，查询返回uint8_t型。0-正常启动，1-GPIO唤醒，2-定时唤醒，3-无线唤醒
    SLOT_PERIOD_LEN, // 时隙周期长度，查询返回uint32_t型，单位微秒
    NWK_STATUS_INFO, // 网络状态信息，查询返回NwkStatusInfo结构体
    TX_STATUS,       // 发送状态，查询返回TxStatus枚举型
} MacParamType;

typedef enum {
    START_DISASSOCIATION, // 开始离网。param填充NULL
    START_JOIN,           // 开始入网。同步模式先搜网再入网，异步模式直接入网。param填充MacJoinType
    ENTER_SLEEP,          // 进入休眠。param填充NULL
    LISTEN,               // 信道侦听
    CASCADE_SYNC,         // 级联同步。param填充MacCascadeSyncInfo
    OTA_FLASH,            // 更新升级区固件。param填充MacOtaFlashInfo
    OTA_START,            // 升级区固件替换到工作区。param填充MacOtaStartInfo
    TEST_SEND,            // 发包测试
    PHY_LOG = 100,        // PHY层日志开关。param填充uint32_t
    MAC_LOG = 101,        // MAC层日志开关。param填充uint32_t
} MacCtrlType;

typedef enum {
    NORMAL_JOIN, // 常供电终端入网
    SLEEP_JOIN,  // 低功耗终端入网
    MOBILE_JOIN, // 移动终端入网
} MacJoinType;

typedef enum {
    MAC_SCAN_MODE_0, // 检测带宽6.25kHz
    MAC_SCAN_MODE_1, // 检测带宽12.5kHz
    MAC_SCAN_MODE_2, // 检测带宽25kHz
    MAC_SCAN_MODE_3, // 检测带宽50kHz
    MAC_SCAN_MODE_4, // 检测带宽100kHz
    MAC_SCAN_MODE_5, // 检测带宽200kHz
} MacScanMode;

typedef enum {
    MAC_CASCADE_IN_EN,   // 级联信号输入使能
    MAC_CASCADE_OUT_EN,  // 级联信号输出使能
    MAC_CASCADE_IN_DIS,  // 级联信号输入禁能
    MAC_CASCADE_OUT_DIS, // 级联信号输出禁能
} MacCascadeSyncType;

typedef enum {
    ADDR_SHORT, // 短地址模式
    ADDR_LONG,  // 长地址模式
} AddrMode;

typedef enum {
    NWK_EVENT,         // 网络事件，终端侧事件
    TX_EVENT,          // 发送事件，终端侧事件
    RX_EVENT,          // 接收事件，终端侧事件。此时MacStatusInfo无效，需要调用函数MacRcvData接收数据
    SLOT_IRQ_EVENT,    // 时隙中断事件，网关侧事件
    RX_DATA_ACK_EVENT, // 接收到数据和ACK事件，终端侧事件。需要调用函数MacRcvData接收数据
} MacStatusEvent;

typedef enum {
    NWK_INIT,              // 初始状态
    NWK_SEARCH_BCN,        // 搜索BCN中
    NWK_SEARCH_BRD,        // 搜索广播中
    NWK_JOIN,              // 入网中
    NWK_SUCCESS,           // 入网成功
    NWK_FAILED,            // 入网失败
    NWK_HEARTBEAT_TIMEOUT, // 监听广播超时
    NWK_ACTIVE_LEAVE,      // 主动离网
    NWK_PASSIVE_LEAVE,     // 被动离网
} NwkStatus;

typedef enum {
    TX_IDLE,     // 空闲
    TX_WAKEUP,   // 唤醒中
    TX_LISTEN,   // 侦听中
    TX_SEND,     // 发送数据中（非重传）
    TX_REPEAT_1, // 第一次丢包重传
    TX_REPEAT_2, // 第二次丢包重传
    TX_REPEAT_3, // 第三次丢包重传
    TX_FINISH,   // 发送完成
    TX_FAILED,   // 发送失败
    TX_TIMEOUT,  // 发送超时
    TX_JOIN,     // 发送入网完成
} TxStatus;

typedef enum {
    MAC_TX_DONE,     // 发送完成
    MAC_RX_DONE,     // 接收完成
    MAC_IDLE_DONE,   // 时隙结束，未产生收发操作
    MAC_WAKEUP_DONE, // 唤醒完成
} MacSlotIrq;

typedef struct
{
    uint8_t  num;      // 频点个数。取值1~64
    uint32_t list[64]; // 频点列表
} MacFreqCfg;

typedef struct
{
    uint32_t freqs[3]; // BCN频点、主通道频点、入网通道频点
    uint8_t  slotIdx;  // 指定上行时隙号
} MacFreqSlot;

typedef struct
{
    MacRateMode rateMode;    // 速率模式
    uint16_t    uplinkLen;   // 用户上行数据长度
    uint16_t    downlinkLen; // 用户下行数据长度
} MacRateLen;

typedef struct
{
    SendPolicy policy; // 发包策略
    uint8_t    arqNum; // 丢包重传次数。取值0~3。注：丢包重传开关由函数MacSendData参数MacSendDataInfo中定义
} SendPolicyCfg;

typedef struct
{
    SecurityMode mode;        // 安全模式
    uint8_t      rootKey[16]; // 根密钥
} SecurityCfg;

typedef struct
{
    FreqHopMode mode;        // 跳频模式
    uint8_t     freqListIdx; // 频点列表序号，跳频模式为FREQ_HOP_MANUAL时生效，注：从0开始，即0表示第一个频点
} FreqHopCfg;

typedef struct
{
    PowerCtrlMode mode;    // 功率控制模式
    int           gwPower; // 网关功率
    int           gwRssi;  // 网关RSSI
} PowerCtrl;

typedef struct
{
    RateCtrlMode mode;      // 速率控制模式
    uint8_t      snrBegin;  // SNR开始阈值
    uint8_t      snrOffset; // SNR偏移阈值
} RateCtrl;

typedef struct
{
    uint8_t pinIdx;    // IO唤醒引脚号组合，组合方式为：<引脚映射值>|<引脚映射值>。最多支持8个引脚号组合，引脚映射值定义如下：GPIO0的值为0x01，GPIO1的值为0x02，GPIO2的值为0x04，GPIO3的值为0x08，GPIO4的值为0x10，GPIO5的值为0x20，GPIO6的值为0x40，GPIO7的值为0x80
    uint8_t trigLevel; // 触发电平。0-低电平, 1-高电平
} MacGpioSrcCfg;

typedef struct
{
    uint32_t  timer;  // 定时时间（毫秒）
    MacClkSrc clkSrc; // 时钟源类型。0-RC，1-OSC32K // todo:
} MacTimerSrcCfg;

typedef struct
{
    uint8_t  mode;   // 无线唤醒类型，取值1~4，默认填充4
    uint8_t  id;     // 无线唤醒ID，取值0~255
    uint32_t freq;   // 无线唤醒频点
    uint32_t period; // 无线唤醒周期
} MacWORCfg;

typedef struct
{
    uint8_t pinIdx;   // 引脚序号。取值0~7
    uint8_t trigType; // 触发类型。0-关闭中断；1-下降沿脉冲，持续1.5微秒；2-上升沿脉冲，持续1.5微秒；3-高电平；4-低电平
} MacIrqCb;

typedef struct
{
    MacWakeUpSrc   wakeUpSrc;   // 唤醒源
    MacGpioSrcCfg  gpioSrcCfg;  // GPIO唤醒的配置
    MacTimerSrcCfg timerSrcCfg; // 定时唤醒的配置
    MacWORCfg      wORCfg;      // 无线唤醒的配置
    MacIrqCb       wakeUpCb;    // 唤醒后中断回调
} MacSleepCfg;

typedef struct
{
    uint32_t searchTimeout;  // 同步搜网超时时间
    uint32_t joinTimeout;    // 同步入网超时时间
    uint32_t monitorTimeout; // 同步侦听广播超时时间（即脱网判断）
    uint32_t sendTimeout;    // 同步发包超时（仅带确认数据包有效）
} SyncTimeoutCfg;

typedef struct
{
    uint32_t joinTimeout; // 异步入网超时时间
    uint32_t sendTimeout; // 异步发包超时（仅带确认数据包有效）
} AsynTimeoutCfg;

typedef struct
{
    uint32_t searchTimeout;  // 搜网超时时间
    uint32_t sendTimeout;    // 发包超时（仅带确认数据包有效）
    uint32_t monitorTimeout; // 侦听广播超时时间（即脱网判断，仅适用于同步模式）
} MacTimeoutCfg;

typedef struct
{
    int rssiThr; // RSSI的阈值
    int snrThr;  // SNR的阈值
} JoinThr;

typedef struct
{
    MacDeviceMode deviceMode;   // 设备模式。0-LAN同步模式，1-LAN异步模式，2-WAN同步CLASS A模式，3-WAN同步CLASS C模式，4-发射测试模式，5-接收测试模式
    uint8_t       deviceEUI[8]; // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    MacFreqCfg    freqCfg;      // BCN频点配置。网关配置无效
    MacFreqSlot   freqSlot;     // 指定入网频点及上行时隙号。当设置成全0时表示关闭，开启时优先级高于BCN频点配置，仅适用于同步模式终端
    MacTxPower    txPower;      // 发射功率
    MacRateLen    rateLen;      // 速率模式和用户数据长度
} MacBasicCfg;

typedef struct
{
    SendPolicyCfg sendPolicyCfg; // 发包策略的配置
    SecurityCfg   securityCfg;   // 安全配置
    FreqHopCfg    freqHopCfg;    // 跳频配置
    PowerCtrl     powerCtrl;     // 功率控制
    RateCtrl      rateCtrl;      // 速率控制
    MacSleepCfg   sleepCfg;      // 休眠配置
    MacTimeoutCfg timeoutCfg;    // 超时配置
    JoinThr       joinThr;       // 搜网阈值
    int           rssiOffset;    // RSSI补偿
} MacAdvancedCfg;

typedef struct
{
    MacBasicCfg    basicCfg;
    MacAdvancedCfg advancedCfg;
} MacInitCfg;

typedef struct
{
    uint8_t major;  // 主版本号
    uint8_t minor;  // 次版本号
    uint8_t revise; // 修订版本号
} MacVerInfo;

typedef struct
{
    uint32_t    freq;
    MacScanMode scanMode;
    uint8_t     times;
    uint16_t    chanNum;
    uint16_t   *chan;
} MacListenInfo;

typedef struct
{
    uint8_t            pinIdx; // 引脚序号。取值0~7
    MacCascadeSyncType type;   // 级联同步类型
} MacCascadeSyncInfo;

typedef struct
{
    uint32_t addr;
    uint8_t *data;
    uint16_t len;
} MacOtaFlashInfo;

typedef struct
{
    uint8_t  majVer; // 大版本号 (1字节)
    uint8_t  minVer; // 小版本号 (1字节)
    uint8_t  revVer; // 修订号 (1字节)
    uint32_t crc;    // 效验位 (CRC 32位) (4字节)
    uint32_t verLen; // 版本长度 (4字节)
} MacOtaStartInfo;

typedef struct
{
    uint32_t freq; // 频点
    int      rssi; // 接收的信号强度
    int      snr;  // 接收的信噪比
} SignalInfo;

typedef struct
{
    MacJoinType joinType;     // 入网类型
    int         rssi;         // 接收的信号强度
    int         snr;          // 接收的信噪比
    AddrMode    addrMode;     // 地址模式。0-短地址模式，1-长地址模式
    uint16_t    nwkId;        // 网络ID
    uint32_t    nwkAddr;      // 网络地址
    uint8_t     tddNum;       // TDD个数，仅适用于同步模式
    uint8_t     tddIdx;       // TDD序号，仅适用于同步模式
    uint8_t     upNum;        // 上行时隙数，仅适用于同步模式
    uint8_t     upIdx;        // 同步模式终端为上行时隙号，异步模式终端为频点列表序号
    uint8_t     downNum;      // 下行时隙数，仅适用于同步模式
    uint8_t     brdNum;       // 广播时隙数，仅适用于同步模式
    uint8_t     downIdx;      // 同步模式终端为下行时隙号，异步模式终端为频点列表序号
    uint8_t     gatewayId[8]; // 网关ID。星型网络时有效，其他无效
} JoinInfo;

typedef struct
{
    NwkStatus  status;   // 网络状态
    SignalInfo bcnInfo;  // BCN信号信息
    SignalInfo brdInfo;  // 广播信号信息
    JoinInfo   joinInfo; // 入网信息
    MacWORCfg  wORCfg;   // 入网响应携带的无线唤醒配置，period为0时表示未携带
} NwkStatusInfo;

typedef struct
{
    uint32_t   slotPeriodCnt; // 时隙周期计数器
    uint8_t    slotIdx;       // 时隙序号
    MacSlotIrq slotIrq;       // 时隙产生的中断类型。0-TX_DONE，1-RX_DONE，2-IDLE_DONE，3-WAKEUP_DONE
    uint8_t    slotNum;       // 时隙数
    uint8_t    downIdx;       // 下行时隙序号
    uint8_t    downNum;       // 下行时隙数
} SlotIrqInfo;

typedef union {
    NwkStatusInfo nwkStatusInfo; // 网络状态信息，终端侧状态
    TxStatus      txStatus;      // 发送状态，终端侧状态
    SlotIrqInfo   slotIrqInfo;   // 时隙中断信息，网关侧状态
} MacStatusInfo;

typedef struct
{
    uint32_t dstAddr;    // 目的网络地址。MESH模式使用，星型模式无效
    uint8_t  ackReq;     // 是否需要确认。0-不需要应答，1-需要应答。终端使用，网关类型无效。注：如果需要应答即开启丢包重传
    uint8_t  wakeupFlag; // 是否需要唤醒。0-不需要唤醒，1-需要唤醒。异步网关使用，其他设备类型无效
    uint8_t  port;       // 终端侧是端口号，同步网关侧是时隙号，异步网关侧是唤醒ID
    uint16_t len;        // 数据长度
    uint8_t *data;       // 数据
} MacSendDataInfo;

typedef struct
{
    uint32_t srcAddr; // 源网络地址
    uint32_t dstAddr; // 目的网络地址
    int      rssi;    // 接收的信号强度
    int      snr;     // 接收的信噪比
    uint8_t  port;    // 终端侧是端口号，同步网关侧是时隙号，异步网关侧固定为0
    uint16_t len;     // 数据长度
    uint8_t *data;    // 数据，因为MAC最大数据长度2048字节，所以此处准备的缓存需要2048字节
} MacRcvDataInfo;

MacRet  MacInit(MacInitCfg *macInitCfg);
MacRet  MacSet(MacParamType type, void *param);
MacRet  MacGet(MacParamType type, void *param);
MacRet  MacCtrl(MacCtrlType type, void *param);
uint8_t MacCheckStatus(MacStatusEvent *event, MacStatusInfo *info); // 返回值：0-未产生中断，1-产生中断
MacRet  MacSendData(MacSendDataInfo *info);
MacRet  MacRcvData(MacRcvDataInfo *info);
void    MacRestart(void);

#endif
