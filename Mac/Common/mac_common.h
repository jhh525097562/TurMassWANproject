#ifndef __MAC_COMMON_H__
#define __MAC_COMMON_H__

#include "mac_api.h"
#include "mac_parser.h"
#include "tk86xx_api.h"

#define SET_SLOT_MAX               (25)

#define BCN_LENGTH_6               (36404)
#define BCN_LENGTH_7               (19139)
#define BCN_LENGTH_8               (10725)
#define BCN_LENGTH_9               (6507)
#define BCN_LENGTH_10              (3945)

#define SEARCH_DELAY_MAX           10
#define SEARCH_DELAY_UNIT          30

#define SYNC_SEARCH_TIMEOUT        5000 // 默认同步搜网超时，单位毫秒
#define SYNC_SEARCH_TIMEOUT_MOBILE 3000 // 移动终端的默认同步搜网超时，单位毫秒
#define SYNC_SEND_TIMEOUT          5000 // 默认同步发送超时，单位毫秒
#define ASYN_SEARCH_TIMEOUT        1500 // 默认异步搜网超时，单位毫秒
#define ASYN_SEND_TIMEOUT          3000 // 默认异步发送超时，单位毫秒

#define SCAN_TIMEOUT               1000000 // 侦听超时，单位微秒
#define SCAN_TIMES                 3
#define SCAN_DELAY_MAX             30
#define SCAN_DELAY_UNIT            3
#define RSSI_THRESHOLD             (-80)

#define FIXED_BRD_LENGTH           54
#define FIXED_IDLE_LENGTH          10000 // 单位微秒

#define TDD_NUM_MAX                100

#define RSSI_INIT                  (-160)
#define SNR_INIT                   (-100)

typedef struct
{
    int16_t rssi;
    int8_t  snr;
} SearchSignal;

typedef enum {
    SEND_IDLE,           // 发送空闲
    SEND_DATA,           // 发送数据
    SEND_ACK,            // 发送ACK
    SEND_DISASSOCIATION, // 发送离网
    SEND_LOOPBACK,       // 发送回环
} SendType;

typedef struct
{
    uint64_t     timeoutStartTick;                      // 计算超时的开始tick数
    uint8_t      searchMasterGatewayIndex;              // 搜主网关频点序号
    uint8_t      searchMasterChanIndex;                 // 搜主通道频点序号
    uint8_t      searchSlaveChanIndex;                  // 搜从通道频点序号
    uint8_t      searchMasterGatewayFlag[64];           // 搜主网关频点标志
    uint8_t      searchMasterChanFlag[64];              // 搜主通道频点标志
    uint8_t      searchSlaveChanFlag[8];                // 搜从通道频点标志
    SearchSignal searchMasterGatewaySignal[64];         // 搜索主网关信号质量
    uint8_t      masterChanNum;                         // 从网关频点个数
    uint8_t      slaveChanNum;                          // 从通道频点个数
    uint32_t     masterChanlist[64];                    // 从网关频点列表
    uint32_t     slaveChanlist[8];                      // 从通道频点列表
    uint16_t     changedBrdLen;                         // 变长广播时隙长度
    uint8_t      searchSetSlot[MAX_SLOT_NUM * 2 + 100]; // 搜索到的时隙配置
    uint16_t     searchSetSlotNum;                      // 搜索到的时隙配置的个数
    uint16_t     txLenMax;                              // 发送数据最大字节数
    uint16_t     deviceNonce;                           // 入网随机数
    uint8_t      teaNwkSkey[16];                        // TEA加密的密钥
    uint8_t      aesNwkSkey[16];                        // AES加密的密钥
} NwkStatusInfoExt;

typedef struct
{
    NwkStatusInfo    nwkStatusInfo;              // 网络状态信息
    NwkStatusInfoExt nwkStatusInfoExt;           // 网络状态扩展信息
    uint8_t          slotNum;                    // 时隙数
    uint8_t          upIdxMap[UP_NUM_MAX];       // 上行相对时隙映射表，仅适用于同步模式
    uint8_t          downIdxMap[MAX_SLOT_NUM];   // 下行绝对时隙映射表，仅适用于同步模式
    uint8_t          realUpIdx;                  // 上行绝对时隙号，仅适用于同步模式
    uint8_t          realDownIdx;                // 下行绝对时隙号，仅适用于同步模式
    uint32_t         slotPeriodLen;              // 时隙周期长度，单位微秒，仅适用于同步模式
    TxStatus         txStatus;                   // 发送状态
    uint8_t          frameCnt;                   // 发送帧序号
    uint64_t         sendStartTick;              // 发送数据的开始tick数
    SubPkt           sendSubPkt;                 // 发送数据的分包信息
    Retrans          sendRetrans;                // 发送数据的重传域
    uint8_t          sendMic[2];                 // 发送数据计算出的MIC
    uint8_t          sendAckReq;                 // 发送数据是否需要确认。0-不需要应答，1-需要应答。注：如果需要应答即开启丢包重传
    uint8_t          sendPort;                   // 发送数据的端口
    uint16_t         sendDataLen;                // 发送数据的长度
    uint8_t          sendBuf[2050];              // 发送数据的缓存
    uint8_t          rcvSubBuf[MAX_DATA_LENGTH]; // 接收分包数据的缓存
    MacRcvDataInfo   rcvDataInfo;                // 接收数据的信息
    uint8_t          rcvFrameCnt;                // 接收数据的帧序号
    SubPkt           rcvSubPkt;                  // 接收数据的分包信息
    uint16_t         rcvSubFlag;                 // 接收数据的分包标志
    uint8_t          rcvBuf[2050];               // 接收全包数据的缓存
    uint8_t          rcvFinish;                  // 接收数据完成标志
    MacRcvDataInfo   rcvExtBrdDataInfo;          // 接收扩展广播数据的信息
    SubPkt           rcvExtBrdSubPkt;            // 接收扩展广播数据的分包信息
    uint8_t          rcvExtBrdBuf[2048];         // 接收扩展广播全包数据的缓存
    uint8_t          rcvExtBrdFinish;            // 接收扩展广播完成标志
} MacWorkInfo;

void InitNwkStatusInfo(void);
void SetSignalQuality(SignalQuality *bcnQuality, SignalQuality *brdQuality, SignalQuality *joinQuality);
void RcvDataInfo(MacPkt *macPkt, SignalQuality *signalQuality);
void GetScanChanResult(void);
int  GetRandIndex(uint8_t *flagList, uint16_t flagLen, uint16_t seed);

#endif
