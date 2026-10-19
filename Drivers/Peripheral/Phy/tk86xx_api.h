#ifndef TK86XX_API_H
#define TK86XX_API_H

#ifdef HIGH_CAPACITY
#define MAX_DATA_LENGTH 1536
#define MAX_SLOT_NUM    100
#else
#define MAX_DATA_LENGTH 600
#define MAX_SLOT_NUM    210
#endif

#define TK86XX_SCAN_CHAN_MAX 128

typedef unsigned char      UINT8;
typedef unsigned short int UINT16;
typedef unsigned int       UINT32;

typedef enum {
    API_SUCCESS, // API调用成功
    API_FAILED,  // API调用失败
    API_TIMEOUT, // API调用超时
} APIRet;

typedef enum {
    SYNC,      // 同步模式
    SYNC_8710, // 8710同步模式
    ASYN,      // 异步模式，只用配置一个时隙（数据时隙）
} DeviceMode;

typedef enum {
    IRQ_FIRST_SLOT, // 只开第一时隙中断
    IRQ_LAST_SLOT,  // 只开最后时隙中断
    IRQ_ALL_SLOT,   // 打开所有时隙中断
} IrqMask;

typedef enum {
    SLOT_BCN,  // BCN类型
    SLOT_DATA, // 数据类型
} SlotType;

typedef enum {
    SLOT_TX,   // TX时隙
    SLOT_RX,   // RX时隙
    SLOT_IDLE, // 空闲时隙
} SlotState;

typedef enum {
    N40_DBM = -40, // -40dBm
    N39_DBM,       // -39dBm
    N38_DBM,       // -38dBm
    N37_DBM,       // -37dBm
    N36_DBM,       // -36dBm
    N35_DBM,       // -35dBm
    N34_DBM,       // -34dBm
    N33_DBM,       // -33dBm
    N32_DBM,       // -32dBm
    N31_DBM,       // -31dBm
    N30_DBM,       // -30dBm
    N29_DBM,       // -29dBm
    N28_DBM,       // -28dBm
    N27_DBM,       // -27dBm
    N26_DBM,       // -26dBm
    N25_DBM,       // -25dBm
    N24_DBM,       // -24dBm
    N23_DBM,       // -23dBm
    N22_DBM,       // -22dBm
    N21_DBM,       // -21dBm
    N20_DBM,       // -20dBm
    N19_DBM,       // -19dBm
    N18_DBM,       // -18dBm
    N17_DBM,       // -17dBm
    N16_DBM,       // -16dBm
    N15_DBM,       // -15dBm
    N14_DBM,       // -14dBm
    N13_DBM,       // -13dBm
    N12_DBM,       // -12dBm
    N11_DBM,       // -11dBm
    N10_DBM,       // -10dBm
    N9_DBM,        // -9dBm
    N8_DBM,        // -8dBm
    N7_DBM,        // -7dBm
    N6_DBM,        // -6dBm
    N5_DBM,        // -5dBm
    N4_DBM,        // -4dBm
    N3_DBM,        // -3dBm
    N2_DBM,        // -2dBm
    N1_DBM,        // -1dBm
    P0_DBM,        // 0dBm
    P1_DBM,        // 1dBm
    P2_DBM,        // 2dBm
    P3_DBM,        // 3dBm
    P4_DBM,        // 4dBm
    P5_DBM,        // 5dBm
    P6_DBM,        // 6dBm
    P7_DBM,        // 7dBm
    P8_DBM,        // 8dBm
    P9_DBM,        // 9dBm
    P10_DBM,       // 10dBm
    P11_DBM,       // 11dBm
    P12_DBM,       // 12dBm
    P13_DBM,       // 13dBm
    P14_DBM,       // 14dBm
    P15_DBM,       // 15dBm
    P16_DBM,       // 16dBm
    P17_DBM,       // 17dBm
    P18_DBM,       // 18dBm
    P19_DBM,       // 19dBm
    P20_DBM,       // 20dBm
} TxPower;

typedef enum {
    RATE_MODE_4  = 4,  // 速率模式4，数据类型时传输速率441bps
    RATE_MODE_5  = 5,  // 速率模式5，数据类型时传输速率934bps
    RATE_MODE_6  = 6,  // 速率模式6，数据类型时传输速率1868bps
    RATE_MODE_7  = 7,  // 速率模式7，数据类型时传输速率3736bps
    RATE_MODE_8  = 8,  // 速率模式8，数据类型时传输速率7472bps
    RATE_MODE_9  = 9,  // 速率模式9，数据类型时传输速率14946bps
    RATE_MODE_10 = 10, // 速率模式10，数据类型时传输速率29891bps
    RATE_MODE_11 = 11, // 速率模式11，数据类型时传输速率59783bps
    RATE_MODE_18 = 18, // 速率模式18，数据类型时传输速率85106bps
    RATE_MODE_24 = 24, // 速率模式24，数据类型时传输速率155761bps
} RateMode;

typedef enum {
    TX_DONE,        // 发送完成
    RX_DONE,        // 接收完成
    IDLE_DONE,      // 时隙结束，未产生收发操作
    WAKEUP_DONE,    // 唤醒完成
    SCAN_CHAN_DONE, // 侦听信道完成
} SlotIrq;

typedef enum {
    WAKEUP_GPIO,                // GPIO唤醒
    WAKEUP_TIMER,               // 定时唤醒
    WAKEUP_WIRELESS,            // 无线唤醒
    WAKEUP_GPIO_TIMER,          // GPIO和定时组合唤醒
    WAKEUP_GPIO_WIRELESS,       // GPIO和无线组合唤醒
    WAKEUP_TIMER_WIRELESS,      // 定时和无线组合唤醒
    WAKEUP_GPIO_TIMER_WIRELESS, // GPIO、定时和无线组合唤醒
} WakeUpSrc;

typedef enum {
    CLK_RC,
    CLK_OSC32K,
} ClkSrc;

typedef enum {
    SCAN_MODE_0, // 检测带宽6.25kHz
    SCAN_MODE_1, // 检测带宽12.5kHz
    SCAN_MODE_2, // 检测带宽25kHz
    SCAN_MODE_3, // 检测带宽50kHz
    SCAN_MODE_4, // 检测带宽100kHz
    SCAN_MODE_5, // 检测带宽200kHz
} ScanMode;

typedef enum {
    SINGLE_TONE, // 单TONE测试模式
} TestMode;

typedef enum {
    CASCADE_IN_EN,   // 级联信号输入使能
    CASCADE_OUT_EN,  // 级联信号输出使能
    CASCADE_IN_DIS,  // 级联信号输入禁能
    CASCADE_OUT_DIS, // 级联信号输出禁能
} CascadeSync;

typedef enum {
    SET_FREQ_OFFSET      = 0,  // 设置频率补偿
    SET_MAX_POWER_OFFSET = 1,  // 设置最大功率补偿
    SET_ALL_POWER_OFFSET = 2,  // 设置全功率补偿，61档功率补偿
    SET_RF_SWITCH        = 3,  // 设置射频开关的电平
    GET_FREQ_OFFSET      = 10, // 查询频率补偿
    GET_MAX_POWER_OFFSET = 11, // 查询最大功率补偿
    GET_ALL_POWER_OFFSET = 12, // 查询全功率补偿，61档功率补偿
    GET_RF_SWITCH        = 13, // 查询射频开关的电平
} ICTCtrlMode;

typedef struct
{
    UINT8 pinIdx;   // 引脚序号。取值0~7
    UINT8 trigType; // 触发类型。0-关闭中断；1-下降沿脉冲，持续1.5微秒；2-上升沿脉冲，持续1.5微秒；3-高电平；4-低电平
} IrqCb;

typedef struct
{
    DeviceMode deviceMode;    // 设备模式。0-同步模式，1-异步模式
    UINT32     slotPeriodNum; // 时隙周期数，异步模式无需配置。表明运行多少个时隙周期后停止，0 表示不停止，一直运行下去
    UINT8      slotNum;       // 时隙数，异步模式填充1。表明一个时隙周期中包含的时隙个数
    IrqMask    irqMask;       // 中断掩码。0-只开第一时隙中断，1-只开最后时隙中断，2-打开所有时隙中断
    IrqCb      irqCb;         // 中断回调
    UINT8      addtlFuncMask; // 可选字段开关。Bit0-包长字段开关；Bit1-CRC16校验；Bit2-RX时隙必返回数据且携带包块CRC；Bit3-TX时隙常开，没有用户数据时发送全零；Bit4-TX缓存开关，1-关闭，0-打开；其他保留
} InitCfg;

typedef struct
{
    SlotType  slotType;      // 时隙类型，0-BCN，1-DATA
    SlotState slotState;     // 时隙状态，0-TX，1-RX，2-IDLE
    UINT32    freq;          // 频点
    TxPower   txPower;       // 发射功率
    RateMode  rateMode;      // 速率模式
    UINT16    byteLen;       // DATA类型的字节数，BCN类型时字节数只能是0或者1，单位Byte
    UINT32    timeLen;       // 空闲时隙的时间长度，其他模式下无效，单位微秒
    UINT16    bcnId;         // bcn信道
    UINT32    slotLenOffset; // 帧长凑整补偿的时长
} SlotCfg;

typedef struct
{
    UINT8  chipVer;       // 芯片版本。芯片内部硬件版本号，每次重新流片需更新硬件版本号。此信息储存在efuse中，只读。
    UINT32 chipId;        // 芯片ID。芯片识别码，每个芯片不同，储存在芯片内部efuse中，只读。
    UINT32 sdkVer;        // SDK版本，固件版本号。
    UINT16 flashSize;     // Flash容量，单位KBytes。
    UINT16 remainBufNum;  // 剩余发送缓存数
    UINT32 slotPeriodLen; // 时隙周期长度，单位微秒。
} ChipInfo;

typedef struct
{
    UINT32  slotPeriodCnt; // 时隙周期计数器，对于目前工作的时隙周期计数
    UINT8   slotIdx;       // 时隙序号，目前工作的时隙序号
    SlotIrq slotIrq;       // 时隙产生的中断类型。0-TX_DONE，1-RX_DONE，2-IDLE_DONE，3-WAKEUP_DONE，4-SCAN_CHAN_DONE
} Status;

typedef struct
{
    UINT8 pinIdx;    // IO唤醒引脚号组合，组合方式为：<引脚映射值>|<引脚映射值>。最多支持8个引脚号组合，引脚映射值定义如下：GPIO0的值为0x01，GPIO1的值为0x02，GPIO2的值为0x04，GPIO3的值为0x08，GPIO4的值为0x10，GPIO5的值为0x20，GPIO6的值为0x40，GPIO7的值为0x80
    UINT8 trigLevel; // 触发电平。0-低电平, 1-高电平
} GpioSrcCfg;

typedef struct
{
    UINT32 timer;  // 定时时间（毫秒）
    ClkSrc clkSrc; // 时钟源类型。0-RC，1-OSC32K // todo:
} TimerSrcCfg;

typedef struct
{
    UINT8  mode;   // 无线唤醒类型，取值1~4，默认填充4
    UINT8  id;     // 无线唤醒ID，取值0~255
    UINT32 freq;   // 无线唤醒频点
    UINT32 period; // 无线唤醒周期
} WORCfg;

typedef struct
{
    WakeUpSrc   wakeUpSrc;   // 唤醒源
    GpioSrcCfg  gpioSrcCfg;  // GPIO唤醒的配置
    TimerSrcCfg timerSrcCfg; // 定时唤醒的配置
    WORCfg      wORCfg;      // 无线唤醒的配置
    IrqCb       wakeUpCb;    // 唤醒后中断回调
} SleepCfg;

typedef struct
{
    int rssi; // 接收的信号强度
    int snr;  // 接收的信噪比
    int cfo;  // 接收的频偏
} SignalQuality;

typedef union {
    struct {
        UINT32  freq;    // 频点
        TxPower txPower; // 发射功率
    } singleToneCfg;
} TestCfg;

typedef union {
    struct {
        UINT32 freq;   // 补偿频点
        int    offset; // 补偿值
    } freqOffsetCfg;
    struct {
        int offset; // 补偿值
    } powerOffsetCfg;
    UINT16 powerTable[61][3];
    struct {
        UINT8 pin1Num;     // 引脚1的序号
        UINT8 pin2Num;     // 引脚2的序号
        UINT8 pin1TxState; // RF发送时引脚1的电平状态。0-低电平，1-高电平
    } rfSwitchCfg;
} ICTCtrlCfg;

// 定义版本状态的枚举
typedef enum {
    VERSION_INVALID = 0, // 无效
    VERSION_PENDING,     // 待升级
    VERSION_UPDATED      // 已升级
} VerStatus;

// 定义版本号的结构体
typedef struct {
    UINT8 majVer; // 大版本号 (1字节)
    UINT8 minVer; // 小版本号 (1字节)
    UINT8 revVer; // 修订号 (1字节)
    UINT8 rsvd;   // 保留 (1字节)
} VerNum;

// 定义包含版本信息的结构体
typedef struct {
    UINT8  verStatus;    // 版本状态 (1字节)
    UINT32 verLen;       // 版本长度 (4字节)
    VerNum workVerNum;   // 工作区版本号 (4字节)
    VerNum updateVerNum; // 升级区版本号 (4字节)
    UINT32 crc;          // 效验位 (CRC 32位) (4字节)
} __attribute__((packed)) VerInfo;

// Terminal API
APIRet Tk86xxGetBootMode(UINT8 *bootMode);
APIRet Tk86xxInit(InitCfg *initCfg);
APIRet Tk86xxSetSlot(UINT8 beginSlotIdx, UINT8 slotNum, SlotCfg *slotCfg);
APIRet Tk86xxGetChipInfo(ChipInfo *chipInfo);
APIRet Tk86xxOpenRadio(void);
APIRet Tk86xxCloseRadio(void);
UINT8  Tk86xxCheckStatus(Status *status);                                      // 返回值：0-未产生中断，1-产生中断
UINT16 Tk86xxRcvData(UINT8 *buf, UINT16 bufLen, SignalQuality *signalQuality); // 返回实际数据长度，当BCN长度配置1字节时也可以接收BCN负载数据
APIRet Tk86xxSendData(UINT8 slotIdx, UINT8 *data, UINT16 len);                 // 0-最近的发送时隙发送；其他-指定时隙发送
APIRet Tk86xxSleep(SleepCfg *sleepCfg);
APIRet Tk86xxWakeUp(WORCfg *wORCfg);
APIRet Tk86xxScanChan(UINT32 freq, ScanMode scanMode, UINT8 times, UINT16 *chan, UINT16 chanNum);
UINT16 Tk86xxGetScanChanResult(int *rssi, UINT16 rssiNum); // 返回实际rssi的个数
APIRet Tk86xxGetSignalQuality(SignalQuality *bcnQuality, SignalQuality *dataQuality);
APIRet Tk86xxTestMode(TestMode testMode, TestCfg *testCfg);
APIRet Tk86xxCascadeSync(UINT8 pinIdx, CascadeSync cascadeSync);
APIRet Tk86xxSetReg(UINT32 regAddr, UINT32 regValue);
APIRet Tk86xxICTCtrl(ICTCtrlMode ctrlMode, ICTCtrlCfg *ctrlCfg);
APIRet Tk86xxOtaFlashWrite(UINT32 addr, UINT8 *data, UINT16 len);
APIRet Tk86xxOtaStatusCtrl(VerInfo *versionInfo);

#endif
