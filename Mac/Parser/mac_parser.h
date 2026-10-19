#ifndef __MAC_PARSER_H__
#define __MAC_PARSER_H__

#include "mac_api.h"

#define MAC_HEADER_LEN  3
#define MAC_VERSION     2
#define MAC_WAN_VERSION 0

typedef enum {
    JOIN_REQUEST,      // 入网请求
    JOIN_ACCEPT,       // 入网响应
    DISASSOCIATION,    // 离网
    CONFIRM_DATA,      // 带确认的上下行数据
    UNCONFIRM_DATA,    // 不带确认的上下行数据
    BROADCAST,         // 广播
    MAC_COMMAND,       // MAC命令
    LOOPBACK_REQUEST,  // 回环测试请求
    LOOPBACK_RESPONSE, // 回环测试响应
    FRAME_TYPE_MAX,
} FrameType;

typedef enum {
    OPTS_SET_SLOT,         // 设置时隙结构
    OPTS_MASTER_CHAN_FREQ, // 主通道频点列表
    OPTS_SLAVE_CHAN_FREQ,  // 从通道频点列表
    OPTS_UP_REMAIN_TAB,    // 全时隙占位bit表，其中上行空闲bit为1，否则bit为0
    OPTS_WAKEUP,           // 唤醒配置
    OPTS_TEST_MODE,        // 测试模式
    OPTS_SET_TXP,          // 设置发送功率挡位
    OPTS_MAX,              // 最大扩展域类型
} OptsType;                // 扩展域类型

typedef enum {
    OPTS_TX_BCN,    // TX_BCN
    OPTS_RX_BCN,    // RX_BCN
    OPTS_TX_DATA,   // TX_DATA
    OPTS_RX_DATA,   // RX_DATA
    OPTS_MS_IDLE,   // IDLE长度采用毫秒单位，此时时隙长度单位是毫秒
    OPTS_BCN_IDLE,  // IDLE长度采用对应速率的BCN时间长度，此时时隙长度无效
    OPTS_DATA_IDLE, // IDLE长度采用对应速率的字节长度计算时间，此时时隙长度单位是字节
    OPTS_BRD_DATA,
} OptsSlotType; // 扩展时隙域的类型

typedef enum {
    OPTS_RATE_MODE_6,  // 速率模式6，传输速率1868bps
    OPTS_RATE_MODE_7,  // 速率模式7，传输速率3736bps
    OPTS_RATE_MODE_8,  // 速率模式8，传输速率7472bps
    OPTS_RATE_MODE_9,  // 速率模式9，传输速率14946bps
    OPTS_RATE_MODE_10, // 速率模式10，传输速率29891bps
    OPTS_RATE_MODE_11, // 速率模式11，传输速率59783bps
    OPTS_RATE_MODE_18, // 速率模式18，传输速率85106bps
    OPTS_RATE_MODE_24, // 速率模式24，传输速率155761bps
} OptsSlotRate;        // 扩展时隙域的速率模式

typedef enum {
    ACTIVE_LEAVE,  // 主动离网
    PASSIVE_LEAVE, // 被动离网
} LeaveMode;       // 离网模式

#pragma pack(1)
typedef struct
{
    uint8_t version    : 2; // 版本号
    uint8_t deviceType : 2; // 设备类型
    uint8_t frameType  : 4; // 帧类型
} MacHeaderPart1;

typedef struct
{
    uint8_t hopCnt   : 4; // 当前跳数
    uint8_t hopLimit : 4; // 最大跳数，大于0
} MacHeaderPart2;

typedef struct
{
    uint8_t rfu          : 3; // 保留
    uint8_t nwkMode      : 1; // 网络模式
    uint8_t addrMode     : 1; // 地址模式
    uint8_t securityMode : 3; // 安全模式
} MacHeaderPart3;

typedef struct
{
    MacHeaderPart1 part1;
    MacHeaderPart2 part2;
    MacHeaderPart3 part3;
} MacHeader;

typedef struct
{
    uint8_t rfu      : 3; // 保留
    uint8_t fOptsNum : 4; // 扩展信息数量
    uint8_t ack      : 1; // 确认标识。0-非确认帧，1-确认帧
} FrameCtrl;

typedef struct
{
    uint8_t num : 4; // 总分包数
    uint8_t idx : 4; // 分包序号。从1开始，即第一个分包序号为1
} SubPkt;

typedef struct
{
    uint8_t num : 4; // 总重传数
    uint8_t idx : 4; // 当前重传序号。0表示正常发包，大于0时表示重传的第几次
} Retrans;

typedef struct
{
    uint16_t len  : 9; // 扩展信息长度
    uint16_t type : 7; // 扩展信息类型，OptsType
} OptsCtrl;

typedef struct
{
    OptsCtrl ctrl;        // 扩展域类型和长度
    uint16_t valueOffset; // 扩展域值相对整包首地址的偏移量
} Opts;

typedef struct
{
    uint32_t  srcAddr;   // 源地址
    uint32_t  dstAddr;   // 目的地址
    FrameCtrl frameCtrl; // 帧控制
    uint8_t   frameCnt;  // 帧序号
    SubPkt    subPkt;    // 分包域
    Retrans   retrans;   // 重传域
    Opts      opts[15];  // 扩展域
} FrameHeader;

typedef struct
{
    uint16_t len  : 10; // 时隙长度
    uint16_t rate : 3;  // 时隙速率。0-RATE_6，1-RATE_7，2-RATE_8，3-RATE_9，4-RATE_10，5-RATE_11，6-RATE_18，7-RATE_24
    uint16_t type : 3;  // 时隙类型。0-TX_BCN，1-RX_BCN，2-TX_DATA，3-RX_DATA，4-MS_IDLE，5-BCN_IDLE
} OptsSetSlotValue;     // 扩展时隙域的负载

typedef struct
{
    uint16_t rfu  : 2;  // 保留
    uint16_t id   : 10; // 唤醒ID
    uint16_t mode : 4;  // 唤醒模式，取值0~3，对应唤醒模式的1~4
} OptsWakeupCtrl;       // 扩展唤醒域的控制字段

typedef struct
{
    OptsWakeupCtrl ctrl;   // 唤醒控制
    uint16_t       period; // 无线唤醒周期，单位毫秒
    uint32_t       freq;   // 唤醒频点
} OptsWakeupValue;         // 扩展唤醒域的负载

typedef struct
{
    uint8_t mode;    // 测试模式
    uint8_t cnt;     // 测试计数
} OptsTestModeValue; // 测试模式域的负载

typedef struct
{
    uint8_t rfu      : 2; // 保留
    uint8_t resNum   : 4; // 申请资源数，默认填充1
    uint8_t joinType : 2; // 入网类型。0-常供电终端，1-低功耗终端，2-中继
} DeviceCapacity;         // 设备能力

typedef struct
{
    DeviceCapacity capacity;       // 设备能力
    uint8_t        deviceEUI[8];   // 设备唯一标识号
    uint8_t        deviceNonce[2]; // 入网随机数
} JoinRequestPayload;

typedef struct
{
    uint8_t rfu      : 2; // 保留
    uint8_t resNum   : 4; // 分配资源数
    uint8_t addrMode : 1; // 地址模式。0-短地址模式，1-长地址模式
    uint8_t status   : 1; // 申请结果。0-成功，1-失败
} JoinResult;             // 入网结果

typedef struct
{
    JoinResult result;       // 入网结果
    uint8_t    upIdx[15];    // 上行时隙号，最多分配资源数为15
    uint8_t    downIdx[15];  // 下行时隙号，最多分配资源数为15
    uint8_t    deviceEUI[8]; // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    uint8_t    gatewayId[8]; // 网关ID
    uint8_t    joinNonce[3]; // 入网随机数
    uint16_t   nwkId;        // 网络ID
    uint16_t   nwkAddr;      // 网络地址
    MacWORCfg  wORCfg;       // 无线唤醒的配置。低功耗终端入网时携带
} JoinAcceptPayload;

typedef struct
{
    uint8_t rfu       : 6; // 保留
    uint8_t leaveMode : 2; // 退出模式。0-主动离网，1-被动离网
} DisassociationStatus;    // 离网状态

typedef struct
{
    uint8_t              deviceEUI[8]; // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    DisassociationStatus status;       // 离网状态
} DisassociationPayload;

typedef struct
{
    MacHeader   macHeader;   // MAC头域
    FrameHeader frameHeader; // 帧头域
    uint8_t     port;        // 端口
    uint8_t    *payload;     // 负载，负载为用户数据
    uint16_t    payloadLen;  // 负载长度
    uint16_t    mic;         // MIC
} MacPkt;

typedef struct
{
    SecurityMode securityMode;   // 安全模式
    uint8_t      resNum;         // 申请资源数，默认填充1
    MacJoinType  joinType;       // 入网类型
    uint8_t      deviceEUI[8];   // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    uint8_t      deviceNonce[2]; // 入网随机数
} MacJoinRequestParam;

typedef struct
{
    MacHeader          macHeader; // MAC头域
    JoinRequestPayload payload;   // 负载
} MacJoinRequest;

typedef struct
{
    MacHeader         macHeader; // MAC头域
    JoinAcceptPayload payload;   // 负载
} MacJoinAccept;

typedef struct
{
    SecurityMode securityMode; // 安全模式
    LeaveMode    leaveMode;    // 退出模式。0-主动离网，1-被动离网
    uint8_t      deviceEUI[8]; // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
} MacDisassociationParam;

typedef struct
{
    MacHeader             macHeader; // MAC头域
    DisassociationPayload payload;   // 负载
} MacDisassociation;

typedef struct
{
    FrameType    frameType;    // 帧类型
    AddrMode     addrMode;     // 地址模式。0-短地址模式，1-长地址模式
    SecurityMode securityMode; // 安全模式
    uint32_t     srcAddr;      // 源地址
    uint32_t     dstAddr;      // 目的地址
    uint8_t      ack;          // 确认标识。0-非确认帧，1-确认帧
    uint8_t      frameCnt;     // 帧序号
    SubPkt       subPkt;       // 分包域
    Retrans      retrans;      // 重传域
    uint8_t      port;         // 端口
    uint8_t     *payload;      // 负载，负载为用户数据
    uint16_t     payloadLen;   // 负载长度
} MacDataRequestParam;

/*********** WAN ***********/
typedef struct
{
    uint8_t hopCnt   : 2; // 当前跳数
    uint8_t hopLimit : 2; // 最大跳数，大于0
    uint8_t qosTtl   : 2; // QoS生存时间等级
    uint8_t qosPri   : 2; // QoS优先级
} MacWanHeaderPart2;

typedef struct
{
    uint8_t rfu          : 1; // 保留
    uint8_t powerCtrl    : 1; // 0-开环功控，1-闭环功控
    uint8_t nwkMode      : 2; // 网络模式
    uint8_t addrMode     : 1; // 地址模式
    uint8_t securityMode : 3; // 安全模式
} MacWanHeaderPart3;

typedef struct
{
    MacHeaderPart1    part1;
    MacWanHeaderPart2 part2;
    MacWanHeaderPart3 part3;
} MacWanHeader;

typedef struct {
    uint8_t rateNum        : 2; // 速率个数
    uint8_t freqGroupNum   : 2; // 频域分组总数
    uint8_t multiAccessIdx : 2; // 当前多址的序号
    uint8_t multiAccessNum : 2; //  多址接入的总数
} AccessCtrl;

typedef struct {
    uint8_t rateMode2 : 4; // 速率模式2
    uint8_t rateMode1 : 4; // 速率模式1
} RateModePart;

typedef struct {
    RateModePart part1;
    RateModePart part2;
} RateModeCtrl;

typedef struct {
    uint8_t downlinkNum : 4; // 下行包块个数
    uint8_t uplinkNum   : 4; // 上行包块个数
} PacketNum;

typedef struct {
    uint8_t mode    : 4; // 测试模式
    uint8_t version : 4; // 测试版本
} TestCtrl;

typedef struct {
    uint8_t      tddNum;     // TDD总数
    uint8_t      tddIdx;     // TDD序号
    uint8_t      freqNum;    // 指定频点总数
    AccessCtrl   accessCtrl; // 多址接入控制
    RateModeCtrl rateCtrl;   // 速率模式控制
    PacketNum    packetNum1; // 速率模式1的包块个数
    PacketNum    packetNum2; // 速率模式2的包块个数
    PacketNum    packetNum3; // 速率模式3的包块个数
    PacketNum    packetNum4; // 速率模式4的包块个数
    TestCtrl     testCtrl;   // 测试控制
    uint8_t      rfu1;       // 保留
    uint8_t      rfu2;       // 保留
} WanBrdHeader;

typedef struct {
    uint8_t rfu        : 6; // 保留
    uint8_t powerClass : 2; // 功率等级。0-正常功率设备，1-功率提升4dB设备，2-功率提升8dB设备，3-功率提升12dB设备
} DevicePower;

typedef struct
{
    DeviceCapacity capacity;       // 设备能力
    uint8_t        deviceEUI[8];   // 设备唯一标识号
    uint8_t        deviceNonce[2]; // 入网随机数
    DevicePower    power;          // 设备功率
} WanJoinRequestPayload;

typedef struct
{
    MacWanHeader          macHeader; // MAC头域
    WanJoinRequestPayload payload;   // 负载
} MacWanJoinRequest;

typedef struct {
    uint8_t rfu          : 2; // 保留
    uint8_t powerIdx     : 4; // 功率序号
    uint8_t freqGroupIdx : 2; // 频域分组序号
} ResCtrl;

typedef struct {
    uint8_t rfu      : 4; // 保留
    uint8_t powerIdx : 4; // 指定速率模式
} ResRate;

typedef struct {
    uint8_t tddNum;         // TDD总数
    uint8_t uplinkTddIdx;   // 上行TDD序号
    uint8_t downlinkTddIdx; // 下行TDD序号
    uint8_t freqIdx;        // 指定频点序号
    ResCtrl resCtrl;        // 资源控制
    ResRate resRate;        // 资源速率
    uint8_t rfu;            // 保留
} ResCfg;

typedef struct
{
    JoinResult result;       // 入网结果
    uint8_t    deviceEUI[8]; // 设备唯一标识号，小数端方式存储。例如设备EUI为字符串0000000000000001时，赋值为{0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
    uint8_t    joinNonce[3]; // 入网随机数
    uint8_t    nwkId;        // 网络ID
    uint8_t    nwkAddr[3];   // 网络地址
    ResCfg     resCfg;       // 时隙资源块
} WanJoinAcceptPayload;

typedef struct
{
    MacWanHeader         macHeader; // MAC头域
    WanJoinAcceptPayload payload;   // 负载
} MacWanJoinAccept;

typedef struct
{
    uint8_t rfu         : 1; // 保留
    uint8_t subPktFlag  : 1; // 分包域标示
    uint8_t retransFlag : 1; // 重传域标示
    uint8_t fOptsNum    : 4; // 扩展信息数量
    uint8_t ack         : 1; // 确认标识。0-非确认帧，1-确认帧
} WanFrameCtrl;

typedef struct {
    uint8_t ack        : 4; // ACK
    uint8_t txPowerIdx : 4; // 发射功率，-40+TxPowerIdx*4
} SendCtrl;

typedef struct
{
    uint32_t     addr;      // 地址
    WanFrameCtrl frameCtrl; // 帧控制
    uint8_t      frameCnt;  // 帧序号
    SubPkt       subPkt;    // 分包域
    Retrans      retrans;   // 重传域
    SendCtrl     sendCtrl;  // 发射控制
} WanFrameHeader;

typedef struct
{
    MacWanHeader   macHeader;   // MAC头域
    WanFrameHeader frameHeader; // 帧头域
    uint8_t        port;        // 端口
    uint8_t       *payload;     // 负载，负载为用户数据
    uint16_t       payloadLen;  // 负载长度
    uint16_t       subPktLen;   // 分包长度
} MacWanPkt;

typedef struct
{
    MacWanHeader          macHeader; // MAC头域
    DisassociationPayload payload;   // 负载
} MacWanDisassociation;

#pragma pack()

MacRet MacDecodeHeader(void *macHeader, uint8_t *data, uint16_t dataLen);
MacRet MacDecode(MacPkt *macPkt, uint8_t *data, uint16_t dataLen);
void   MacEncodeJoin(MacJoinRequestParam *param, uint8_t *data, uint16_t *dataLen);
MacRet MacDecodeJoinPayload(JoinAcceptPayload *joinAcceptPayload, uint8_t *data, uint16_t dataLen);
void   MacEncodeDisassociation(MacDisassociationParam *param, uint8_t *data, uint16_t *dataLen);
MacRet MacDecodeDisassociationPayload(DisassociationPayload *disassociationPayload, uint16_t *nwkId, uint16_t *nwkAddr, uint8_t *data, uint16_t dataLen);
void   MacEncodeData(MacDataRequestParam *param, uint8_t *data, uint16_t *dataLen);
void   MacEncodeTestData(uint8_t ackFlag, AddrMode addrMode, uint32_t srcAddr, uint8_t frameCnt, uint32_t sendNum, uint32_t rcvNum, uint8_t testCnt, uint16_t payloadLen, uint8_t *data, uint16_t *dataLen);
void   MacWanDecodeBrdHeader(WanBrdHeader *brdHeader, uint8_t *data);
void   MacWanEncodeJoin(MacJoinRequestParam *param, uint8_t *data, uint16_t *dataLen);
MacRet MacWanDecodeJoinPayload(WanJoinAcceptPayload *joinAcceptPayload, uint8_t *data, uint16_t dataLen);
MacRet MacWanDecode(MacWanPkt *macPkt, uint8_t *data, uint16_t dataLen);
void   MacWanEncodeDisassociation(MacDisassociationParam *param, uint8_t *data, uint16_t *dataLen);
void   MacWanEncodeData(MacDataRequestParam *param, uint8_t *data, uint16_t *dataLen, SendCtrl sendCtrl, uint16_t sendFirstLen, uint16_t sendMiddleLen);

#endif
