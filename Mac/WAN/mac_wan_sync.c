#include <stdlib.h>
#include <string.h>
#include "tk8620_soc.h"
#include "mac_mem.h"
#include "mac_tea.h"
#include "mac_aes.h"
#include "mac_common.h"
#include "mac_parser.h"
#include "tk_printf.h"

#define WAN_PKT_LEN              26
#define WAN_PKT18_LEN            40
#define WAN_BRD_LEN              52
#define WAN_BRD_FREQ_OFFSET      (20000)
#define WAN_DOWNLINK_SLOT_INDEX  3
#define IDLE_TIME_SECOND_NUM_MAX 10
#define IDLE_TIME_FRAME_NUM_MAX  64
#define DATA_QUALITY_NUM         5
#define JOIN_PERIOD_NUM          10
#define MONITOR_PERIOD_NUM       10
#define RCV_PERIOD_NUM           20

#define WAN_SEARCH_TIMEOUT_5     20000
#define WAN_SEARCH_TIMEOUT_6     10000
#define WAN_SEARCH_TIMEOUT_7     5000
#define WAN_SEARCH_TIMEOUT_8     2500
#define WAN_SEARCH_TIMEOUT_9     1500
#define WAN_SEARCH_TIMEOUT_10    1000

#define TEST_HEADER              0xD6A4
#define TEST_JOIN_NUM            100
#define TEST_STABILITY_BASIC     300
#define TEST_STABILITY_RANGE     500

typedef enum {
    NORMAL_MODE,    // 正常工作模式
    ONE_WAY_MODE,   // 单向测试模式
    TWO_WAY_MODE,   // 双向测试模式
    JOIN_MODE,      // 入网测试模式
    STABILITY_MODE, // 稳定性测试模式
} WanTestMode;

typedef enum {
    WAN_RX_BROADCAST_FREQ,
    WAN_RX_UPLINK_FREQ,
    WAN_RX_HELD_UPLINK_FREQ,
} WanRxFreqMode;

extern uint8_t       gInitFlag;
extern MacInitCfg    gMacInitCfg;
extern MacWorkInfo   gMacWorkInfo;
extern uint32_t      gPrintMask;
extern uint32_t      gTimeoutMax;
static int           sJoinRandIndex                = 0;
static uint8_t       sJoinRcvBrdNum                = 0;
static uint8_t       sJoinFlag                     = 0;
static uint8_t       sSuccessFlag                  = 0;
static uint32_t      sRecoveryFreq                 = 0;
static uint8_t       sResyncPending                = 0;
static uint64_t      sNoAckHopDeadline             = 0;
static int32_t       sNoAckHopOffset               = 0;
static SendType      sSendType                     = SEND_IDLE;
static uint8_t       sRcvTimeoutFlag               = 0;
static uint8_t       sMonitorTimeoutFlag           = 0;
static uint32_t      sDefaultSearchTimeout         = WAN_SEARCH_TIMEOUT_6;
static uint8_t       sDefaultSearchTimes           = 1;
static uint16_t      sSendFirstLen                 = 0;
static uint16_t      sSendMiddleLen                = 0;
static uint16_t      sRcvPayloadLen                = 0;
static uint16_t      sRcvPort                      = 0;
static uint8_t       sBcnBits                      = 0;
static uint8_t       sTddIdx                       = 0;
static SignalQuality sBrdQuality[DATA_QUALITY_NUM] = {0};
static uint8_t       sDataQualityIndex             = 0;
static uint8_t       sDataRateIndex                = 0;
static uint8_t       sDataRateMax                  = 0;
static uint32_t      sFreqCfoCtrl                  = 1;
static WanBrdHeader  sBrdHeader                    = {0};
static uint32_t      sWanBcnLen[8]                 = {69583, 36340, 19129, 10732, 6510, 6510, 6510, 6510};

static TestCtrl      sTestCtrl             = {NORMAL_MODE, 0};
static uint8_t       sTestTurn             = 0;
static uint32_t      sTestDataSendNum      = 1;
static uint32_t      sTestDataRcvNum       = 0;
static int           sTestBcnRcvNum        = 0;
static uint8_t       sTestBcnLossNum       = 0;
static uint8_t       sTestBcnLossMax       = 0;
static int           sTestBrdNum           = 0;
static SignalQuality sTestBrdQuality       = {0, 0, 0};
static SignalQuality sTestRcvQuality       = {0, 0, 0};
static uint8_t       sTestJoinNum          = 0;
static uint8_t       sTestJoinSuccessNum   = 0;
static uint64_t      sTestJoinStartTick    = 0;
static uint32_t      sTestJoinTimeSum      = 0;
static uint16_t      sTestJoinTimeMax      = 0;
static uint8_t       sTestJoinFinish       = 0; // 0-未发送，1-发送中，2-发送完成并收到ACK
static int           sTestBrdRssiSum       = 0;
static int           sTestBrdSnrSum        = 0;
static int           sTestStabIndex        = 0;
static uint32_t      sTestStabSendNum      = 0;
static uint32_t      sTestStabRcvNum       = 0;
static uint8_t       sTestOfflineNum       = 0;
static uint64_t      sTestOfflineStartTick = 0;
static uint16_t      sTestRecoveryTimeMax  = 0;
static uint32_t      sTestFrameNum         = 0;
static uint64_t      sTestBcnCfoSum        = 0;
static int           sTestBcnCfoMax        = 0;
static int           sTestBcnCfoMin        = 0;

static void MacCalSearchTimeout(void);
static void MacCtrlWanSyncScan(void);

static void    MacWanSyncBrdSearch(void);
static uint8_t MacWanSyncBrdProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacWanSyncBrdTimeout(MacStatusEvent *event, MacStatusInfo *info);

static MacRet MacWanSyncInitSlot(void);
static APIRet MacWanSyncSetSlot(WanRxFreqMode rxMode, uint8_t slotIdx, int txPower);
static uint32_t MacWanSyncSendTimeoutMs(void);

static uint8_t MacWanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static MacRet  MacWanSyncJoinRequest(void);

static uint8_t MacWanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static void    MacWanSyncMonitorInit(uint8_t firstFlag);
static void    MacWanSyncMonitorTimeoutCb(void);
static uint8_t MacWanSyncMonitorTimeout(MacStatusEvent *event, MacStatusInfo *info);

static uint8_t MacWanSyncDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacWanSyncDisassociationTimeout(MacStatusEvent *event, MacStatusInfo *info);
static void    MacWanSyncDisassociationClear(void);

static MacRet  MacWanSyncSendSubPkt(void);
static MacRet  MacWanSyncSendAck(void);
static MacRet  MacWanSyncSendDisassociation(void);
static uint8_t MacWanSyncSendTimeout(MacStatusEvent *event, MacStatusInfo *info);
static void    MacWanSyncRcvTimeoutInit(void);
static void    MacWanSyncRcvTimeoutCb(void);

static MacRet   MacWanSetSlotBuf(uint8_t dataRateIndex, uint8_t parseSlotFlag);
static void     MacWanParseBrdHeaderSlot(uint8_t rateIdx, PacketNum *packetNum, uint16_t offset);
static uint32_t MacWanCalcGapTime(uint8_t tddNum);
static uint8_t  MacWanAckProcess(MacWanPkt *macPkt, TxStatus *txStatus, MacStatusEvent *event, uint8_t *ret);
static void     MacWanSetResend(uint8_t ackValue);
static int      MacWanPowerCtrl(void);
static void     MacWanRateCtrl(void);
static void     MacWanFreqCfoCtrl(uint32_t ctrl);
static void     MacWanPrintRx(uint8_t slotIdx, uint8_t *rcvBuf, uint16_t len, SignalQuality *signalQuality);

static void MacWanInitTest(TestCtrl testCtrl);
static void MacWanSendTest(void);

MacRet MacInitWanSync(void)
{
    if (gInitFlag) {
        gInitFlag = 0;
        sRecoveryFreq = 0;
        sResyncPending = 0;
        if ((MacParamGet() == MAC_SUCCESS) && (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum >= 4) &&
            (WAN_BRD_LEN == ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[2])->len)) {
            uint8_t dataRateIndex = (MAC_RATE_MODE_18 == gMacInitCfg.basicCfg.rateMode[1]) ? 7 : gMacInitCfg.basicCfg.rateMode[1] - MAC_RATE_MODE_5;

            MacWanDecodeBrdHeader(&sBrdHeader, &gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[MAX_SLOT_NUM * 2]);
            sDataRateMax           = sBrdHeader.rateCtrl.part1.rateMode1;
            gMacWorkInfo.realUpIdx = (dataRateIndex == sBrdHeader.rateCtrl.part1.rateMode1) ? 2 : 0;
            if (sBrdHeader.accessCtrl.rateNum >= 1) {
                if (dataRateIndex == sBrdHeader.rateCtrl.part1.rateMode2) {
                    gMacWorkInfo.realUpIdx = 6;
                }
                sDataRateMax = (sBrdHeader.rateCtrl.part1.rateMode2 > sDataRateMax) ? sBrdHeader.rateCtrl.part1.rateMode2 : sDataRateMax;
            }
            if (sBrdHeader.accessCtrl.rateNum >= 2) {
                if (dataRateIndex == sBrdHeader.rateCtrl.part2.rateMode1) {
                    gMacWorkInfo.realUpIdx = 10;
                }
                sDataRateMax = (sBrdHeader.rateCtrl.part2.rateMode1 > sDataRateMax) ? sBrdHeader.rateCtrl.part2.rateMode1 : sDataRateMax;
            }
            if (sBrdHeader.accessCtrl.rateNum >= 3) {
                if (dataRateIndex == sBrdHeader.rateCtrl.part2.rateMode2) {
                    gMacWorkInfo.realUpIdx = 14;
                }
                sDataRateMax = (sBrdHeader.rateCtrl.part2.rateMode2 > sDataRateMax) ? sBrdHeader.rateCtrl.part2.rateMode2 : sDataRateMax;
            }

            if (gMacWorkInfo.realUpIdx > 0) {
                sDataRateIndex = dataRateIndex;
                MacWanSyncInitSlot();
                Tk86xxOpenRadio();
                MacWanSyncMonitorInit(1);
                gMacWorkInfo.nwkStatusInfo.status = NWK_SUCCESS;
                gMacWorkInfo.txStatus             = TX_IDLE;
            }
        }
    }

    return MAC_SUCCESS;
}

void MacWanSetRateMode(MacRateMode rateMode)
{
    if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
        uint8_t dataRateIndex = (MAC_RATE_MODE_18 == rateMode) ? 7 : rateMode - MAC_RATE_MODE_5;

        if (MacWanSetSlotBuf(dataRateIndex, false) == MAC_SUCCESS) {
            if (sDataRateIndex != dataRateIndex) {
                sNoAckHopDeadline = 0;
            }
            sDataRateIndex = dataRateIndex;
            if (gMacInitCfg.advancedCfg.securityCfg.mode % 2) {
                gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 15;
            } else {
                gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 13;
            }
        }
    }
}

MacRet MacCtrlWanSync(MacCtrlType type, void *param)
{
    switch (type) {
        case START_DISASSOCIATION: {
            sRecoveryFreq = 0;
            sResyncPending = 0;
            if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
                if (MacWanSyncSendDisassociation() != MAC_SUCCESS) {
                    MacWanSyncDisassociationClear();
                    gMacWorkInfo.txStatus = TX_IDLE;
                } else {
                    gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;
                    gMacWorkInfo.sendStartTick        = SysTimer_GetLoadValue() >> 5;
                }
            } else {
                gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;
            }

            return MAC_SUCCESS;
        }
        case START_JOIN: {
            if ((gMacInitCfg.basicCfg.freqCfg.num > 0) || (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0)) {
                sRecoveryFreq = 0;
                timer_disable(TIMER1);
                gMacWorkInfo.sendDataLen = 0;
                memset(&gMacWorkInfo.nwkStatusInfo.bcnInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.bcnInfo));
                memset(&gMacWorkInfo.nwkStatusInfo.brdInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.brdInfo));
                memset(&gMacWorkInfo.nwkStatusInfo.joinInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.joinInfo));
                gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = ADDR_LONG;
                gMacWorkInfo.nwkStatusInfo.joinInfo.joinType = *(MacJoinType *)param;
                sDefaultSearchTimes                          = 1;
                MacCalSearchTimeout();
                delay_ms(((uint32_t)SysTimer_GetLoadValue() % SEARCH_DELAY_MAX) * SEARCH_DELAY_UNIT);
                MacCtrlWanSyncScan();
                tk_printf("+NWKINFO:%d\r\n%u\r\n%u\r\n", NWK_SEARCH_BRD, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq,
                          gMacWorkInfo.nwkStatusInfo.brdInfo.freq);

                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        }
        default:
            return MAC_FAILED;
    }
}

uint8_t MacCheckStatusWanSync(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;
    Status  status;

    if (Tk86xxCheckStatus(&status)) {
        if (SCAN_CHAN_DONE == status.slotIrq) {
            GetScanChanResult();
            gInitFlag = 1;
            MacInitWanSync();
        } else if (NWK_SEARCH_BRD == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncBrdProcess(event, info, &status);
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncJoinProcess(event, info, &status);
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncMonitorProcess(event, info, &status);
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncDisassociationProcess(event, info, &status);
        }
    }

    if (!ret) {
        if (NWK_SEARCH_BRD == gMacWorkInfo.nwkStatusInfo.status) {
            uint32_t searchTimeout;
            if (gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout > 0) {
                searchTimeout = gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout;
            } else {
                searchTimeout = sDefaultSearchTimeout;
            }
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > searchTimeout * 1000) {
                ret = MacWanSyncBrdTimeout(event, info);
            }
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > (gMacWorkInfo.slotPeriodLen * JOIN_PERIOD_NUM + 2000000)) {
                ret = MacWanSyncBrdTimeout(event, info);
            }
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            if (sMonitorTimeoutFlag) {
                if (STABILITY_MODE == sTestCtrl.mode) {
                    if (sTestOfflineNum < 255) {
                        sTestOfflineNum++;
                    }
                    sTestOfflineStartTick = SysTimer_GetLoadValue() >> 5;
                } else {
                    uint32_t delayMs = gMacWorkInfo.slotPeriodLen * (SysTimer_GetLoadValue() % 6);
                    tk_printf("+DELAY_JOIN:%u\r\n", delayMs);
                    delay_ms(delayMs / 1000);
                }
                ret = MacWanSyncMonitorTimeout(event, info);
            } else if ((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) {
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > (uint64_t)MacWanSyncSendTimeoutMs() * 1000) {
                    ret = MacWanSyncSendTimeout(event, info);
                }
            } else if (sRcvTimeoutFlag) {
                sRcvTimeoutFlag = 0;
                MacWanSyncSetSlot(WAN_RX_BROADCAST_FREQ, gMacWorkInfo.realUpIdx, MAC_P20_DBM);
            }
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            if (TX_SEND == gMacWorkInfo.txStatus) {
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > (gMacWorkInfo.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum)) {
                    ret = MacWanSyncDisassociationTimeout(event, info);
                }
            }
        }
    }

    return ret;
}

MacRet MacSendDataWanSync(MacSendDataInfo *info)
{
    if ((NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) && ((TX_IDLE == gMacWorkInfo.txStatus) || (gMacWorkInfo.txStatus >= TX_FINISH)) &&
        (gMacWorkInfo.nwkStatusInfoExt.txLenMax > 0) && (info->len > 0) && !sTestCtrl.mode) {
        uint16_t subPktNum = 1;
        if (info->len > gMacWorkInfo.nwkStatusInfoExt.txLenMax) {
            sSendFirstLen     = (gMacInitCfg.advancedCfg.securityCfg.mode % 2) ? (gMacWorkInfo.nwkStatusInfoExt.txLenMax + 1) : (gMacWorkInfo.nwkStatusInfoExt.txLenMax - 1);
            sSendMiddleLen    = sSendFirstLen + 3;
            uint16_t totalLen = (gMacInitCfg.advancedCfg.securityCfg.mode % 2) ? (info->len + 2) : info->len;
            subPktNum += (totalLen - sSendFirstLen + sSendMiddleLen - 1) / sSendMiddleLen;
        }

        if ((info->len <= 2048) && (subPktNum <= 15)) {
            gMacWorkInfo.sendDataLen     = info->len;
            gMacWorkInfo.sendAckReq      = info->ackReq;
            gMacWorkInfo.sendPort        = info->port;
            gMacWorkInfo.sendSubPkt.num  = subPktNum;
            gMacWorkInfo.sendSubPkt.idx  = 1;
            gMacWorkInfo.sendRetrans.num = gMacInitCfg.advancedCfg.sendPolicyCfg.arqNum;
            gMacWorkInfo.sendRetrans.idx = 0;
            gMacWorkInfo.frameCnt++;
            if (gMacInitCfg.advancedCfg.securityCfg.mode % 2) {
                createMic(&gMacWorkInfo.sendBuf[info->len], info->data, info->len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x00, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, gMacWorkInfo.frameCnt);
            }
            if ((MAC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                memcpy(gMacWorkInfo.sendBuf, info->data, info->len);
                teaEncrypt(gMacWorkInfo.sendBuf, info->len, gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey);
            } else if ((MAC_AES == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                aesEncrypt(gMacWorkInfo.sendBuf, info->data, info->len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x00, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, gMacWorkInfo.frameCnt);
            } else {
                memcpy(gMacWorkInfo.sendBuf, info->data, info->len);
            }
            sSendType                  = SEND_DATA;
            gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
            gMacWorkInfo.txStatus      = TX_SEND;

            return MAC_SUCCESS;
        } else {
            return MAC_FAILED;
        }
    } else {
        return MAC_FAILED;
    }
}

MacRet MacRcvDataWanSync(MacRcvDataInfo *info)
{
    if (info != NULL) {
        if (gMacWorkInfo.rcvFinish) {
            info->srcAddr = gMacWorkInfo.rcvDataInfo.srcAddr;
            info->dstAddr = gMacWorkInfo.rcvDataInfo.dstAddr;
            info->rssi    = gMacWorkInfo.rcvDataInfo.rssi;
            info->snr     = gMacWorkInfo.rcvDataInfo.snr;
            info->port    = gMacWorkInfo.rcvDataInfo.port;
            info->len     = sRcvPayloadLen;
            memcpy(info->data, gMacWorkInfo.rcvBuf, sRcvPayloadLen);
            gMacWorkInfo.rcvDataInfo.len = 0;
            gMacWorkInfo.rcvFinish       = 0;
            sRcvPayloadLen               = 0;

            return MAC_SUCCESS;
        } else {
            return MAC_FAILED;
        }
    } else {
        return MAC_FAILED;
    }
}

void MacRestartWanSync(void)
{
    if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
        MacWanSyncInitSlot();
        Tk86xxOpenRadio();
    }
}

static void MacCalSearchTimeout(void)
{
    switch (gMacInitCfg.basicCfg.rateMode[0]) {
        case MAC_RATE_MODE_5: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_5;
            break;
        }
        case MAC_RATE_MODE_6: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_6;
            break;
        }
        case MAC_RATE_MODE_7: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_7;
            break;
        }
        case MAC_RATE_MODE_8: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_8;
            break;
        }
        case MAC_RATE_MODE_9: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_9;
            break;
        }
        default: {
            sDefaultSearchTimeout = WAN_SEARCH_TIMEOUT_10;
            break;
        }
    }

    sDefaultSearchTimeout *= sDefaultSearchTimes;
}

static void MacCtrlWanSyncScan(void)
{
    gMacWorkInfo.nwkStatusInfo.status              = NWK_SEARCH_BRD;
    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;

    if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
        memset(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag));
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq = gMacInitCfg.basicCfg.freqSlot.freqs[0];
        if (gMacInitCfg.basicCfg.freqSlot.freqs[1] > 0) {
            gMacWorkInfo.nwkStatusInfo.brdInfo.freq = gMacInitCfg.basicCfg.freqSlot.freqs[1];
        } else {
            gMacWorkInfo.nwkStatusInfo.brdInfo.freq = gMacInitCfg.basicCfg.freqSlot.freqs[0] + WAN_BRD_FREQ_OFFSET;
        }
    } else {
        memset(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, 1, gMacInitCfg.basicCfg.freqCfg.num);
        if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) > gMacInitCfg.basicCfg.freqCfg.num) {
            memset(&gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacInitCfg.basicCfg.freqCfg.num], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) - gMacInitCfg.basicCfg.freqCfg.num);
        }
        sJoinRandIndex = 0;
        if (sRecoveryFreq) {
            for (uint8_t i = 0; i < gMacInitCfg.basicCfg.freqCfg.num; i++) {
                if (gMacInitCfg.basicCfg.freqCfg.list[i] == sRecoveryFreq) {
                    sJoinRandIndex = i;
                    break;
                }
            }
        }
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[sJoinRandIndex] = 0;
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq = gMacInitCfg.basicCfg.freqCfg.list[sJoinRandIndex];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq + WAN_BRD_FREQ_OFFSET;
    }

    if (sTestCtrl.mode && (sTestJoinNum < 255)) {
        sTestJoinNum++;
        if (JOIN_MODE == sTestCtrl.mode) {
            tk_printf("+TEST_JOINING:%d,%d,%d,%d,%d,%d,%d\r\n", sTestJoinNum, sTestJoinSuccessNum, sTestJoinTimeMax,
                      sTestBcnRcvNum, sTestBrdNum, sTestBrdRssiSum, sTestBrdSnrSum);
            sTestJoinStartTick = SysTimer_GetLoadValue() >> 5;
        }
    }

    MacWanSyncBrdSearch();
}

static void MacWanSyncBrdSearch(void)
{
    sResyncPending = 0;
    sNoAckHopDeadline = 0;

    InitCfg initCfg = {
        SYNC_8710, 0, 2, IRQ_LAST_SLOT, {0, 0},
            0
    };
    SlotCfg slotCfg[2] = {
        [0] = {.slotType = SLOT_BCN,  .slotState = SLOT_RX, .freq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, .txPower = gMacInitCfg.basicCfg.txPower, .rateMode = gMacInitCfg.basicCfg.rateMode[0], .byteLen = 0,           .timeLen = 0, .bcnId = 0, .slotLenOffset = 0},
        [1] = {.slotType = SLOT_DATA, .slotState = SLOT_RX, .freq = gMacWorkInfo.nwkStatusInfo.brdInfo.freq, .txPower = gMacInitCfg.basicCfg.txPower, .rateMode = gMacInitCfg.basicCfg.rateMode[0], .byteLen = WAN_BRD_LEN, .timeLen = 0, .bcnId = 0, .slotLenOffset = 0},
    };

    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, initCfg.slotNum, slotCfg) == API_SUCCESS)) {
        Tk86xxOpenRadio();
        sFreqCfoCtrl   = 1;
        sJoinRcvBrdNum = 0;
    }
}

static uint8_t MacWanSyncBrdProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if ((0 == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (JOIN_MODE == sTestCtrl.mode) {
            sTestBcnRcvNum++;
        }
    } else if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL) == WAN_BRD_LEN) {
            uint8_t       dataRateIndex = (MAC_RATE_MODE_18 == gMacInitCfg.basicCfg.rateMode[1]) ? 7 : gMacInitCfg.basicCfg.rateMode[1] - MAC_RATE_MODE_5;
            SignalQuality bcnQuality, brdQuality;
            Tk86xxGetSignalQuality(&bcnQuality, &brdQuality);
            MacWanPrintRx(status->slotIdx, gMacWorkInfo.rcvSubBuf, WAN_BRD_LEN, &brdQuality);
            if (JOIN_MODE == sTestCtrl.mode) {
                sTestBrdRssiSum += brdQuality.rssi;
                sTestBrdSnrSum += brdQuality.snr;
                sTestBrdNum++;
            }

            uint8_t *brdConfig = &gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN];
            uint8_t tddNum = brdConfig[0] ? brdConfig[0] : 1;
            uint8_t tddIdx = brdConfig[1];
            if (sRecoveryFreq) {
                MacWanHeader header;
                MacDecodeHeader(&header, gMacWorkInfo.rcvSubBuf, WAN_BRD_LEN);
                if ((BROADCAST != header.part1.frameType) || !tddIdx || (tddIdx > tddNum)) {
                    return 0;
                }
            }
            brdConfig[1] = 0;
            uint8_t *savedConfig = &gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[MAX_SLOT_NUM * 2];
            if (sResyncPending) {
                if ((memcmp(savedConfig, brdConfig, sizeof(WanBrdHeader) - 3) != 0) ||
                    ((WanBrdHeader *)brdConfig)->testCtrl.mode) {
                    return 0;
                }
                sTddIdx = tddIdx;
                sRecoveryFreq = 0;
                sResyncPending = 0;
                sSuccessFlag = 0;
                gMacWorkInfo.nwkStatusInfo.status = NWK_SUCCESS;
                SetSignalQuality(&bcnQuality, &brdQuality, NULL);
                for (int i = 0; i < DATA_QUALITY_NUM; i++) {
                    sBrdQuality[i] = brdQuality;
                }
                sDataQualityIndex = 0;
                MacWanSyncMonitorInit(0);
                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                return 1;
            }

            MacWanDecodeBrdHeader(&sBrdHeader, brdConfig);
            if (MacWanSetSlotBuf(dataRateIndex, true) == MAC_SUCCESS) {
                sDataRateIndex = dataRateIndex;
                memcpy(savedConfig, brdConfig, sizeof(WanBrdHeader));
                if (gMacInitCfg.advancedCfg.securityCfg.mode % 2) {
                    gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 15;
                } else {
                    gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 13;
                }
                SetSignalQuality(&bcnQuality, &brdQuality, NULL);

                if (MacWanSyncInitSlot() != MAC_SUCCESS) {
                    MacWanSyncBrdSearch();
                    return 0;
                }
                uint32_t idleTime = MacWanCalcGapTime(tddNum);
                if (idleTime > 0) {
                    *(uint32_t *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum * 2] = idleTime;
                    gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum++;
                    if (MacWanSyncInitSlot() != MAC_SUCCESS) {
                        MacWanSyncBrdSearch();
                        return 0;
                    }
                }
                sResyncPending = sRecoveryFreq && !sBrdHeader.testCtrl.mode && (tddNum == gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum);
                MacWanFreqCfoCtrl(sResyncPending);
                if (Tk86xxOpenRadio() != API_SUCCESS) {
                    MacWanSyncBrdSearch();
                    return 0;
                }
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                if (sResyncPending) {
                    // Wait for a matching broadcast with the new PHY slot table active.
                    return 0;
                }
                sRecoveryFreq = 0;
                gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = tddNum;
                gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                sJoinFlag                                      = 1;

                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                ret    = 1;
            }
        }
    }

    return ret;
}

static uint8_t MacWanSyncBrdTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    if ((JOIN_MODE == sTestCtrl.mode) || (sJoinRcvBrdNum < JOIN_PERIOD_NUM / 2)) {
        sJoinRandIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, gMacInitCfg.basicCfg.freqCfg.num, gMacInitCfg.basicCfg.deviceEUI[0]);
    }

    if (sJoinRandIndex >= 0) {
        gMacWorkInfo.nwkStatusInfo.status              = NWK_SEARCH_BRD;
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq        = gMacInitCfg.basicCfg.freqCfg.list[sJoinRandIndex];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq        = gMacInitCfg.basicCfg.freqCfg.list[sJoinRandIndex] + WAN_BRD_FREQ_OFFSET;
        gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;

        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[sJoinRandIndex] = 0;
        MacWanSyncBrdSearch();
    } else {
        Tk86xxCloseRadio();
        if (sDefaultSearchTimes < 2) {
            sDefaultSearchTimes++;
            MacCalSearchTimeout();
        }
        MacCtrlWanSyncScan();
    }

    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
    *event = NWK_EVENT;

    return 1;
}

static MacRet MacWanSyncInitSlot(void)
{
    sNoAckHopDeadline = 0;
    ChipInfo info;
    uint8_t  slotNum = gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum / 4 * 4;
    InitCfg  initCfg = {
        SYNC_8710, 0, slotNum, IRQ_LAST_SLOT, {0, 0},
            0x10
    };
    SlotCfg slotCfg[slotNum];

    memset((uint8_t *)slotCfg, 0, initCfg.slotNum * sizeof(SlotCfg));
    for (int i = 0; i < slotNum; i++) {
        OptsSetSlotValue setSlot = *(OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[i * 2];
        slotCfg[i].slotType      = (0 == i) ? SLOT_BCN : SLOT_DATA;
        slotCfg[i].slotState     = (OPTS_TX_DATA == setSlot.type) ? SLOT_TX : SLOT_RX;
        slotCfg[i].txPower       = (POWER_CTRL_OFF == gMacInitCfg.advancedCfg.powerCtrl.mode) ? gMacInitCfg.basicCfg.txPower : MAC_P20_DBM;
        slotCfg[i].rateMode      = (7 == setSlot.rate) ? RATE_MODE_18 : (RATE_MODE_5 + setSlot.rate);
        slotCfg[i].byteLen       = setSlot.len;
        if (OPTS_TX_DATA == setSlot.type) {
            slotCfg[i].slotState = SLOT_TX;
        } else if ((i != 0) && (i % 4 == 0)) {
            slotCfg[i].slotState = SLOT_IDLE;
            slotCfg[i].timeLen   = sWanBcnLen[setSlot.rate];
        } else {
            slotCfg[i].slotState = SLOT_RX;
        }
        if (i % 4 == 0) {
            slotCfg[i].freq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq;
        } else if (i % 4 == 1) {
            slotCfg[i].freq = gMacWorkInfo.nwkStatusInfo.brdInfo.freq;
        } else {
            if (gMacInitCfg.basicCfg.freqSlot.freqs[2] > 0) {
                slotCfg[i].freq = gMacInitCfg.basicCfg.freqSlot.freqs[2];
            } else {
                slotCfg[i].freq = gMacWorkInfo.nwkStatusInfo.brdInfo.freq;
            }
        }
        if ((gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum % 4) && (i + 1 == slotNum)) {
            slotCfg[i].slotLenOffset = *(uint32_t *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[(i + 1) * 2];
        }
    }

    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, initCfg.slotNum, slotCfg) == API_SUCCESS)) {
        Tk86xxGetChipInfo(&info);
        gMacWorkInfo.slotPeriodLen = info.slotPeriodLen;
        sFreqCfoCtrl               = 1;

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint32_t MacWanSyncSendTimeoutMs(void)
{
    uint32_t configured = gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout;
    if (configured) {
        return configured;
    }
    uint32_t frameTimeout = (uint64_t)gMacWorkInfo.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum * 5 / 1000;
    return frameTimeout < SYNC_SEND_TIMEOUT ? SYNC_SEND_TIMEOUT : frameTimeout;
}

static APIRet MacWanSyncSetSlot(WanRxFreqMode rxMode, uint8_t slotIdx, int txPower)
{
    if (WAN_RX_HELD_UPLINK_FREQ != rxMode || gMacInitCfg.basicCfg.freqSlot.freqs[2]) {
        sNoAckHopDeadline = 0;
    }
    if (0 == gMacInitCfg.basicCfg.freqSlot.freqs[2]) {
        SlotCfg slotCfg[2] = {
            [0] = {.slotType = SLOT_DATA, .slotState = SLOT_TX, .txPower = txPower, .timeLen = 0, .bcnId = 0, .slotLenOffset = 0},
            [1] = {.slotType = SLOT_DATA, .slotState = SLOT_RX, .txPower = txPower, .timeLen = 0, .bcnId = 0, .slotLenOffset = 0},
        };
        int              offset       = 0;
        uint32_t         hopFreq      = 60000;
        OptsSetSlotValue uplinkSlot   = *((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[slotIdx * 2]);
        OptsSetSlotValue downlinkSlot = *((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[slotIdx * 2 + 2]);

        slotCfg[0].rateMode = (7 == uplinkSlot.rate) ? RATE_MODE_18 : (RATE_MODE_5 + uplinkSlot.rate);
        slotCfg[1].rateMode = slotCfg[0].rateMode;
        slotCfg[0].byteLen  = uplinkSlot.len;
        slotCfg[1].byteLen  = downlinkSlot.len;
        if (RATE_MODE_6 == slotCfg[0].rateMode) {
            hopFreq = 120000;
        } else if (RATE_MODE_7 == slotCfg[0].rateMode) {
            hopFreq = 240000;
        } else if (RATE_MODE_8 == slotCfg[0].rateMode) {
            hopFreq = 480000;
        } else if (RATE_MODE_9 == slotCfg[0].rateMode) {
            hopFreq = 460000;
        } else if (RATE_MODE_10 == slotCfg[0].rateMode) {
            hopFreq = 440000;
        } else if ((RATE_MODE_11 == slotCfg[0].rateMode) || (RATE_MODE_18 == slotCfg[0].rateMode)) {
            hopFreq = 420000;
        }
        uint64_t now = 0;
        if (WAN_RX_HELD_UPLINK_FREQ == rxMode) {
            now = SysTimer_GetLoadValue() >> 5;
        }
        bool reuseHop = (WAN_RX_HELD_UPLINK_FREQ == rxMode) && (now < sNoAckHopDeadline);
        offset = reuseHop ? sNoAckHopOffset : (int32_t)((uint32_t)rand() % hopFreq) - (int32_t)(hopFreq / 2);
        slotCfg[0].freq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq + offset;
        if ((gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum % 4) && (slotIdx + 3 == gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum)) {
            slotCfg[1].slotLenOffset = *(uint32_t *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[(slotIdx + 2) * 2];
        }
        if (WAN_RX_BROADCAST_FREQ != rxMode) {
            slotCfg[1].freq = slotCfg[0].freq;
        } else {
            slotCfg[1].freq = gMacWorkInfo.nwkStatusInfo.brdInfo.freq;
        }
        APIRet ret = Tk86xxSetSlot(slotIdx, 2, slotCfg);
        if ((API_SUCCESS == ret) && (WAN_RX_HELD_UPLINK_FREQ == rxMode) && !reuseHop) {
            sNoAckHopOffset = offset;
            sNoAckHopDeadline = now + (uint64_t)MacWanSyncSendTimeoutMs() * 1000;
        }
        if (gPrintMask) {
            tk_printf("+HOP_FREQ_POWER:%u,%u,%d,%d,%d\r\n", slotCfg[0].freq, slotCfg[1].freq, offset, txPower, slotCfg[0].rateMode);
        }
        return ret;
    }
    return API_SUCCESS;
}

static uint8_t MacWanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality brdQuality, dataQuality;

    if (0 == status->slotIdx) {
        if (sJoinFlag) {
            if (MacWanSyncJoinRequest() == MAC_SUCCESS) {
                sJoinFlag = 0;
            }
        }
        if ((RX_DONE == status->slotIrq) && (JOIN_MODE == sTestCtrl.mode)) {
            sTestBcnRcvNum++;
        }
    } else if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &brdQuality) == WAN_BRD_LEN) {
            TestCtrl testCtrl = ((WanBrdHeader *)&gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN])->testCtrl;
            if (testCtrl.mode != sTestCtrl.mode) {
                MacWanInitTest(testCtrl);
            } else if (JOIN_MODE == sTestCtrl.mode) {
                sTestBrdRssiSum += brdQuality.rssi;
                sTestBrdSnrSum += brdQuality.snr;
                sTestBrdNum++;
            }
            sJoinRcvBrdNum++;
            sTddIdx = gMacWorkInfo.rcvSubBuf[4];
            MacWanPrintRx(status->slotIdx, gMacWorkInfo.rcvSubBuf, WAN_BRD_LEN, &brdQuality);
        }
    } else if ((WAN_DOWNLINK_SLOT_INDEX == (status->slotIdx % 4)) && (RX_DONE == status->slotIrq)) {
        uint16_t joinAcceptDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL);
        if ((joinAcceptDataLen > 0) && (joinAcceptDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacWanHeader macHeader;
            MacWanPrintRx(status->slotIdx, gMacWorkInfo.rcvSubBuf, joinAcceptDataLen, &dataQuality);
            if ((MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, joinAcceptDataLen) == MAC_SUCCESS) && (JOIN_ACCEPT == macHeader.part1.frameType)) {
                WanJoinAcceptPayload payload = {0};
                if ((MacWanDecodeJoinPayload(&payload, &gMacWorkInfo.rcvSubBuf[sizeof(MacHeader)], joinAcceptDataLen - sizeof(MacHeader)) == MAC_SUCCESS) &&
                    (memcmp(payload.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0)) {
                    if (!payload.result.status) {
                        uint16_t nwkId = payload.nwkId;

                        SetSignalQuality(NULL, NULL, &dataQuality);
                        gMacWorkInfo.nwkStatusInfo.status            = NWK_SUCCESS;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = payload.result.addrMode;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId    = nwkId;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr  = payload.nwkAddr[0] + (((uint32_t)payload.nwkAddr[1]) << 8) + (((uint32_t)payload.nwkAddr[2]) << 16);
                        gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx    = payload.resCfg.uplinkTddIdx;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx  = payload.resCfg.downlinkTddIdx;
                        gMacWorkInfo.txStatus                        = TX_IDLE;
                        gMacWorkInfo.rcvDataInfo.len                 = 0;
                        gMacWorkInfo.rcvSubPkt.num                   = 0;
                        gMacWorkInfo.rcvSubPkt.idx                   = 0;
                        gMacWorkInfo.rcvFinish                       = 0;
                        sRcvPayloadLen                               = 0;
                        sSendType                                    = SEND_IDLE;
                        sDefaultSearchTimes                          = 1;
                        MacCalSearchTimeout();
                        createTeaNwkSkey(gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        createAesNwkSkey(gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        MacWanFreqCfoCtrl(1);
                        Tk86xxCloseRadio();
                        MacParamSet(0);
                        MacWanSyncInitSlot();
                        Tk86xxOpenRadio();
                        sSuccessFlag = 1;
                        MacWanSyncMonitorInit(1);
                    } else {
                        gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
                    }
                }
            }
        }
    } else if (TX_DONE == status->slotIrq) {
        gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
        info->txStatus                                 = TX_JOIN;
        *event                                         = TX_EVENT;
        ret                                            = 1;
    }

    return ret;
}

static MacRet MacWanSyncJoinRequest(void)
{
    uint8_t             joinRequestData[32] = {0};
    uint16_t            joinRequestDataLen  = 0;
    MacJoinRequestParam param               = {gMacInitCfg.advancedCfg.securityCfg.mode, 1, gMacWorkInfo.nwkStatusInfo.joinInfo.joinType, {0}, {0}};
    TxPower             txPower             = (POWER_CTRL_OFF == gMacInitCfg.advancedCfg.powerCtrl.mode) ? gMacInitCfg.basicCfg.txPower : MAC_P20_DBM;

    gMacWorkInfo.nwkStatusInfoExt.deviceNonce = SysTimer_GetLoadValue();
    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    memcpy(param.deviceNonce, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce, sizeof(param.deviceNonce));
    MacWanEncodeJoin(&param, joinRequestData, &joinRequestDataLen);
    MacWanSyncSetSlot(WAN_RX_UPLINK_FREQ, gMacWorkInfo.realUpIdx, txPower);
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, joinRequestData, joinRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint8_t MacWanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality bcnQuality, brdQuality, dataQuality;

    if (0 == status->slotIdx) {
        if (RX_DONE == status->slotIrq) {
            Tk86xxRcvData(&sBcnBits, 1, &bcnQuality);
        }
        if (sTestCtrl.mode) {
            sTestFrameNum++;
            if (RX_DONE == status->slotIrq) {
                sTestBcnRcvNum++;
                sTestBcnLossNum = 0;

                sTestBcnCfoSum += ((bcnQuality.cfo > 0) ? bcnQuality.cfo : -bcnQuality.cfo);
                if ((0 == sTestBcnCfoMin) && (0 == sTestBcnCfoMax)) {
                    sTestBcnCfoMin = bcnQuality.cfo;
                    sTestBcnCfoMax = bcnQuality.cfo;
                } else if (bcnQuality.cfo > sTestBcnCfoMax) {
                    sTestBcnCfoMax = bcnQuality.cfo;
                } else if (bcnQuality.cfo < sTestBcnCfoMin) {
                    sTestBcnCfoMin = bcnQuality.cfo;
                }
            } else {
                sTestBcnLossNum++;
                if (sTestBcnLossNum > sTestBcnLossMax) {
                    sTestBcnLossMax++;
                }
            }
        }
        if (!sTestCtrl.mode && (SEND_DATA == sSendType) && ((sTddIdx + 1) % gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum == gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx)) {
            MacWanFreqCfoCtrl(0);
        }
        if ((gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum <= 1) ||
            (!sTestCtrl.mode && (sTddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx)) ||
            (sTestCtrl.mode && (sTddIdx == 1)) || (STABILITY_MODE == sTestCtrl.mode)) {
            if (sTestCtrl.mode) {
                MacWanSendTest();
            } else {
                if (SEND_DATA == sSendType) {
                    if (MacWanSyncSendSubPkt() != MAC_SUCCESS) {
                        gMacWorkInfo.txStatus = TX_FAILED;
                        info->txStatus        = gMacWorkInfo.txStatus;
                        *event                = TX_EVENT;
                        ret                   = 1;
                    }
                    sSendType = SEND_IDLE;
                } else if (SEND_ACK == sSendType) {
                    MacWanSyncSendAck();
                    sSendType = SEND_IDLE;
                }
            }
        }
        if (!gMacWorkInfo.sendAckReq && (TX_FINISH == gMacWorkInfo.txStatus) && !sFreqCfoCtrl) {
            uint64_t endTick = SysTimer_GetLoadValue() >> 5;
            if ((endTick < gMacWorkInfo.sendStartTick) || (((endTick - gMacWorkInfo.sendStartTick) > (gMacWorkInfo.slotPeriodLen * 4)) &&
                                                           ((endTick - gMacWorkInfo.sendStartTick) < (gMacWorkInfo.slotPeriodLen * 5)))) {
                MacWanFreqCfoCtrl(1);
            }
        }
    } else if (FIXED_BRD_SLOT_INDEX == status->slotIdx) {
        if (RX_DONE == status->slotIrq) {
            if ((Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL) == WAN_BRD_LEN) &&
                (gMacWorkInfo.rcvSubBuf[4] > 0)) {
                sTddIdx = gMacWorkInfo.rcvSubBuf[4];
                Tk86xxGetSignalQuality(&bcnQuality, &brdQuality);
                SetSignalQuality(&bcnQuality, &brdQuality, NULL);
                MacWanPrintRx(status->slotIdx, gMacWorkInfo.rcvSubBuf, WAN_BRD_LEN, &brdQuality);
                if (sTestCtrl.mode) {
                    sTestBrdRssiSum += brdQuality.rssi;
                    sTestBrdSnrSum += brdQuality.snr;
                    memcpy(&sTestBrdQuality, &brdQuality, sizeof(SignalQuality));
                    sTestBrdNum++;
                }

                gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN + 1] = 0;
                if (memcmp(&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[MAX_SLOT_NUM * 2], &gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN], sizeof(WanBrdHeader) - 3) != 0) {
                    timer_disable(TIMER1);
                    sMonitorTimeoutFlag = 1;
                } else {
                    MacWanSyncMonitorInit(0);
                    if (sSuccessFlag) {
                        sSuccessFlag = 0;
                        for (int i = 0; i < DATA_QUALITY_NUM; i++) {
                            memcpy(&sBrdQuality[i], &brdQuality, sizeof(SignalQuality));
                        }
                        sDataQualityIndex = 0;
                        if (JOIN_MODE == sTestCtrl.mode) {
                            uint64_t testJoinEndTick = SysTimer_GetLoadValue() >> 5;
                            uint16_t testJoinTime    = ((testJoinEndTick > sTestJoinStartTick) ? (testJoinEndTick - sTestJoinStartTick) : testJoinEndTick) / 100000;
                            sTestJoinTimeSum += testJoinTime;
                            if (testJoinTime > sTestJoinTimeMax) {
                                sTestJoinTimeMax = testJoinTime;
                            }
                            sTestJoinSuccessNum++;
                        } else if (STABILITY_MODE == sTestCtrl.mode) {
                            if (sTestOfflineStartTick) {
                                uint64_t sTestRecoveryTick = SysTimer_GetLoadValue() >> 5;
                                uint16_t testRecoveryTime  = ((sTestRecoveryTick > sTestOfflineStartTick) ? (sTestRecoveryTick - sTestOfflineStartTick) : sTestRecoveryTick) / 1000000;
                                if (testRecoveryTime > sTestRecoveryTimeMax) {
                                    sTestRecoveryTimeMax = testRecoveryTime;
                                }
                            }
                        }
                        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                        *event = NWK_EVENT;
                        ret    = 1;
                    } else {
                        TestCtrl testCtrl   = ((WanBrdHeader *)&gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN])->testCtrl;
                        uint8_t  payloadLen = gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN + sizeof(WanBrdHeader)];
                        if ((payloadLen > 0) && (payloadLen <= WAN_BRD_LEN - MAC_HEADER_LEN - sizeof(WanBrdHeader) - 1)) {
                            gMacWorkInfo.rcvDataInfo.srcAddr = 0;
                            gMacWorkInfo.rcvDataInfo.dstAddr = 0xFFFFFFFF;
                            gMacWorkInfo.rcvDataInfo.rssi    = brdQuality.rssi;
                            gMacWorkInfo.rcvDataInfo.snr     = brdQuality.snr;
                            gMacWorkInfo.rcvDataInfo.port    = 0;
                            gMacWorkInfo.rcvFinish           = 1;
                            sRcvPayloadLen                   = payloadLen;
                            memcpy(gMacWorkInfo.rcvBuf, &gMacWorkInfo.rcvSubBuf[MAC_HEADER_LEN + sizeof(WanBrdHeader) + 1], payloadLen);

                            info->slotIrqInfo.slotIdx = status->slotIdx;
                            *event                    = RX_EVENT;
                            ret                       = 1;
                        }

                        if (testCtrl.mode != sTestCtrl.mode) {
                            MacWanInitTest(testCtrl);
                        } else if (sTestCtrl.mode) {
                            if ((JOIN_MODE == sTestCtrl.mode) && (sTestJoinNum < TEST_JOIN_NUM)) {
                                MacCtrlWanSyncScan();
                            }
                        }

                        sDataQualityIndex = (sDataQualityIndex + 1) % DATA_QUALITY_NUM;
                        memcpy(&sBrdQuality[sDataQualityIndex], &brdQuality, sizeof(SignalQuality));
                        if (RATE_CTRL_ON == gMacInitCfg.advancedCfg.rateCtrl.mode) {
                            MacWanRateCtrl();
                        }
                    }
                }
            } else {
                sTddIdx = (sTddIdx >= gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum) ? 1 : sTddIdx + 1;
                memset(&sTestBrdQuality, 0, sizeof(SignalQuality));
            }
        } else {
            sTddIdx = (sTddIdx >= gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum) ? 1 : sTddIdx + 1;
        }
    } else if ((WAN_DOWNLINK_SLOT_INDEX == (status->slotIdx % 4)) && (RX_DONE == status->slotIrq)) {
        MacWanHeader macHeader;
        uint16_t     dataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &dataQuality);
        SetSignalQuality(NULL, NULL, &dataQuality);
        MacWanPrintRx(status->slotIdx, gMacWorkInfo.rcvSubBuf, dataLen, &dataQuality);
        if ((dataLen >= WAN_PKT_LEN) && (dataLen <= sizeof(gMacWorkInfo.rcvSubBuf)) &&
            (MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS)) {
            if ((CONFIRM_DATA == macHeader.part1.frameType) || (UNCONFIRM_DATA == macHeader.part1.frameType) ||
                (LOOPBACK_REQUEST == macHeader.part1.frameType)) {
                MacWanPkt macPkt = {0};
                if (MacWanDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
                    MacWanSyncMonitorInit(0);
                    if (gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 24) == macPkt.frameHeader.addr) {
                        if ((macPkt.payloadLen > 0) || (macPkt.frameHeader.subPkt.idx > 1)) {
                            if ((gMacWorkInfo.rcvFrameCnt != macPkt.frameHeader.frameCnt) || (gMacWorkInfo.rcvSubPkt.num != macPkt.frameHeader.subPkt.num)) {
                                gMacWorkInfo.rcvDataInfo.len = 0;
                                sRcvPayloadLen               = 0;
                                gMacWorkInfo.rcvFrameCnt     = macPkt.frameHeader.frameCnt;
                                gMacWorkInfo.rcvSubPkt       = macPkt.frameHeader.subPkt;
                                gMacWorkInfo.rcvSubFlag      = 0xFFFF;
                                for (int i = 0; i < macPkt.frameHeader.subPkt.num; i++) {
                                    gMacWorkInfo.rcvSubFlag -= (1 << i);
                                }
                            }
                            if (1 == macPkt.frameHeader.subPkt.idx) {
                                sRcvPayloadLen = macPkt.payloadLen;
                                sRcvPort       = macPkt.port;
                                memcpy(gMacWorkInfo.rcvBuf, macPkt.payload, macPkt.subPktLen);
                                gMacWorkInfo.rcvSubFlag |= 1;
                            } else {
                                uint16_t begin = macPkt.subPktLen - 3 + (macPkt.frameHeader.subPkt.idx - 2) * macPkt.subPktLen;
                                if (begin + macPkt.subPktLen <= sizeof(gMacWorkInfo.rcvBuf)) {
                                    memcpy(&gMacWorkInfo.rcvBuf[begin], macPkt.payload, macPkt.subPktLen);
                                } else if (begin < sizeof(gMacWorkInfo.rcvBuf)) {
                                    memcpy(&gMacWorkInfo.rcvBuf[begin], macPkt.payload, sizeof(gMacWorkInfo.rcvBuf) - begin);
                                }
                                gMacWorkInfo.rcvSubFlag |= (1 << (macPkt.frameHeader.subPkt.idx - 1));
                            }

                            if (0xFFFF == gMacWorkInfo.rcvSubFlag) {
                                uint8_t flag = 1;
                                if ((MAC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                    teaDecrypt(gMacWorkInfo.rcvBuf, sRcvPayloadLen, gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey);
                                } else if ((MAC_AES == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                    aesDecrypt(gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvBuf, sRcvPayloadLen, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                }
                                if (macPkt.macHeader.part3.securityMode % 2) {
                                    uint8_t mic[2] = {0};
                                    createMic(mic, gMacWorkInfo.rcvBuf, sRcvPayloadLen, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                    if (memcmp(mic, &gMacWorkInfo.rcvBuf[sRcvPayloadLen], sizeof(mic)) != 0) {
                                        flag = 0;
                                    }
                                }
                                if (flag) {
                                    gMacWorkInfo.rcvDataInfo.srcAddr = 0;
                                    gMacWorkInfo.rcvDataInfo.dstAddr = macPkt.frameHeader.addr;
                                    gMacWorkInfo.rcvDataInfo.rssi    = dataQuality.rssi;
                                    gMacWorkInfo.rcvDataInfo.snr     = dataQuality.snr;
                                    gMacWorkInfo.rcvDataInfo.port    = sRcvPort;
                                    info->slotIrqInfo.slotIdx        = 3;
                                    gMacWorkInfo.rcvFinish           = 1;
                                    ret                              = 1;

                                    if (MacWanAckProcess(&macPkt, &info->txStatus, event, &ret)) {
                                        *event = RX_DATA_ACK_EVENT;
                                    } else {
                                        *event = RX_EVENT;
                                        if (LOOPBACK_REQUEST == macHeader.part1.frameType) {
                                            MacSendDataInfo info = {0, 0, 0, gMacWorkInfo.rcvDataInfo.port, sRcvPayloadLen, gMacWorkInfo.rcvBuf};
                                            MacSendDataWanSync(&info);
                                        } else if (CONFIRM_DATA == macHeader.part1.frameType) {
                                            sSendType = SEND_ACK;
                                        }
                                    }
                                }
                                gMacWorkInfo.rcvSubPkt.num = 0;
                            } else {
                                MacWanAckProcess(&macPkt, &info->txStatus, event, &ret);
                            }
                        } else {
                            MacWanAckProcess(&macPkt, &info->txStatus, event, &ret);
                        }
                    }
                }
            } else if (DISASSOCIATION == macHeader.part1.frameType) {
                uint16_t headerLen = sizeof(MacHeader);
                if ((dataLen >= headerLen + sizeof(DisassociationPayload)) && (gMacWorkInfo.rcvSubBuf[headerLen] == gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) &&
                    (gMacWorkInfo.rcvSubBuf[headerLen + 1] == (gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr & 0xFF)) &&
                    (gMacWorkInfo.rcvSubBuf[headerLen + 2] == ((gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr >> 8) & 0xFF)) &&
                    (gMacWorkInfo.rcvSubBuf[headerLen + 3] == ((gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr >> 16) & 0xFF))) {
                    Tk86xxCloseRadio();
                    MacParamClear();

                    gMacWorkInfo.nwkStatusInfo.status = NWK_PASSIVE_LEAVE;
                    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                    *event = NWK_EVENT;
                    ret    = 1;
                }
            }
        }
    } else if (TX_DONE == status->slotIrq) {
        if ((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) {
            if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                if (!gMacWorkInfo.sendAckReq) {
                    gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                    gMacWorkInfo.txStatus      = TX_FINISH;
                    info->txStatus             = gMacWorkInfo.txStatus;
                    *event                     = TX_EVENT;
                    ret                        = 1;
                }
            } else {
                gMacWorkInfo.sendSubPkt.idx++;
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                sSendType                  = SEND_DATA;
            }
        } else if (!gMacWorkInfo.sendAckReq && ((TX_IDLE == gMacWorkInfo.txStatus) || (TX_FINISH == gMacWorkInfo.txStatus))) {
            info->txStatus = TX_FINISH;
            *event         = TX_EVENT;
            ret            = 1;
        }
    }

    return ret;
}

static void MacWanSyncMonitorInit(uint8_t firstFlag)
{
    uint32_t monitorTimeout = gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout : (gMacWorkInfo.slotPeriodLen * MONITOR_PERIOD_NUM / 1000 + 10);
    sMonitorTimeoutFlag     = 0;
    if (firstFlag) {
        monitorTimeout *= 2;
    }
    if (monitorTimeout > gTimeoutMax) {
        monitorTimeout = gTimeoutMax;
    }
    timer_init_t timer_config = {.prescaler = 0, .load = 32 * 1000 * monitorTimeout, .timer_mode = TIMER_CNTMODE_ONESHOT};
    timer_init(TIMER1, &timer_config);
    timer_callback_register(TIMER1, MacWanSyncMonitorTimeoutCb);
    timer_enable(TIMER1);
}

static void MacWanSyncMonitorTimeoutCb(void)
{
    sMonitorTimeoutFlag = 1;
}

static uint8_t MacWanSyncMonitorTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    Tk86xxCloseRadio();
    if (!sTestCtrl.mode) {
        sRecoveryFreq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq;
        sJoinFlag = 0;
        sSendType = SEND_IDLE;
        gMacWorkInfo.txStatus = TX_IDLE;
        gMacWorkInfo.sendAckReq = 0;
        gMacWorkInfo.rcvSubPkt.num = 0;
        gMacWorkInfo.rcvSubFlag = 0;
        gMacWorkInfo.rcvFinish = 0;
        gMacWorkInfo.rcvDataInfo.len = 0;
        sRcvPayloadLen = 0;
        timer_disable(TIMER2);
        sRcvTimeoutFlag = 0;
    }
    MacCtrlWanSyncScan();
    gMacWorkInfo.sendDataLen = 0;
    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
    *event                     = NWK_EVENT;
    info->nwkStatusInfo.status = sSuccessFlag ? NWK_SEARCH_BRD : NWK_HEARTBEAT_TIMEOUT;

    return 1;
}

static uint8_t MacWanSyncDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if (TX_DONE == status->slotIrq) {
        MacWanSyncDisassociationClear();

        gMacWorkInfo.txStatus             = TX_IDLE;
        gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;
        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
        gMacWorkInfo.nwkStatusInfo.status = NWK_INIT;
        *event                            = NWK_EVENT;
        ret                               = 1;
    }

    return ret;
}

static uint8_t MacWanSyncDisassociationTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    MacWanSyncDisassociationClear();

    gMacWorkInfo.txStatus = TX_TIMEOUT;
    info->txStatus        = gMacWorkInfo.txStatus;
    *event                = TX_EVENT;

    return 1;
}

static void MacWanSyncDisassociationClear(void)
{
    InitNwkStatusInfo();
    MacParamClear();
}

static MacRet MacWanSyncSendSubPkt(void)
{
    uint8_t             sendRequestData[gMacWorkInfo.nwkStatusInfoExt.txLenMax + 15];
    uint16_t            sendRequestDataLen = 0;
    MacDataRequestParam param              = {
        .frameType    = gMacWorkInfo.sendAckReq ? CONFIRM_DATA : UNCONFIRM_DATA,
        .addrMode     = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode,
        .securityMode = gMacInitCfg.advancedCfg.securityCfg.mode,
        .srcAddr      = gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 24),
        .dstAddr      = 0,
        .ack          = 0,
        .frameCnt     = gMacWorkInfo.frameCnt,
        .subPkt       = {gMacWorkInfo.sendSubPkt.num,  gMacWorkInfo.sendSubPkt.idx },
        .retrans      = {gMacWorkInfo.sendRetrans.num, gMacWorkInfo.sendRetrans.idx},
        .port         = gMacWorkInfo.sendPort,
        .payload      = gMacWorkInfo.sendBuf,
        .payloadLen   = gMacWorkInfo.sendDataLen,
    };
    int      txPower  = MacWanPowerCtrl();
    SendCtrl sendCtrl = {.ack = 0, .txPowerIdx = (txPower - MAC_N40_DBM) / 4};

    MacWanEncodeData(&param, sendRequestData, &sendRequestDataLen, sendCtrl, sSendFirstLen, sSendMiddleLen);
    if ((gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) && (gMacInitCfg.advancedCfg.securityCfg.mode % 2)) {
        memcpy(&sendRequestData[sendRequestDataLen], gMacWorkInfo.sendMic, sizeof(gMacWorkInfo.sendMic));
        sendRequestDataLen += sizeof(gMacWorkInfo.sendMic);
    }
    if (!sTestCtrl.mode) {
        MacWanFreqCfoCtrl(0);
    }
    uint64_t previousHopDeadline = sNoAckHopDeadline;
    if (1 == gMacWorkInfo.sendSubPkt.idx) {
        bool holdHop = (MAC_WAN_SYNC_A == gMacInitCfg.basicCfg.deviceMode) && !sTestCtrl.mode && !gMacWorkInfo.sendAckReq;
        WanRxFreqMode rxMode = holdHop ? WAN_RX_HELD_UPLINK_FREQ : WAN_RX_UPLINK_FREQ;
        if (MacWanSyncSetSlot(rxMode, gMacWorkInfo.realUpIdx, txPower) != API_SUCCESS && holdHop) {
            return MAC_FAILED;
        }
    }
    if ((0 == gMacInitCfg.basicCfg.freqSlot.freqs[2]) && (MAC_WAN_SYNC_C == gMacInitCfg.basicCfg.deviceMode)) {
        MacWanSyncRcvTimeoutInit();
    }
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, sendRequestData, sendRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        if (sNoAckHopDeadline != previousHopDeadline) {
            sNoAckHopDeadline = 0;
        }
        gMacWorkInfo.sendStartTick = 0;

        return MAC_FAILED;
    }
}

static MacRet MacWanSyncSendAck(void)
{
    uint8_t             sendRequestData[32];
    uint16_t            sendRequestDataLen = 0;
    MacDataRequestParam param;
    int                 txPower  = MacWanPowerCtrl();
    SendCtrl            sendCtrl = {.ack = 0x0F, .txPowerIdx = (txPower - MAC_N40_DBM) / 4};
    memset(&param, 0, sizeof(MacDataRequestParam));
    param.frameType = UNCONFIRM_DATA;
    param.addrMode  = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode;
    param.srcAddr   = gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 24);
    param.ack       = 1;
    param.frameCnt  = gMacWorkInfo.rcvFrameCnt;

    MacWanEncodeData(&param, sendRequestData, &sendRequestDataLen, sendCtrl, 0, 0);
    if (gMacInitCfg.basicCfg.deviceMode == MAC_WAN_SYNC_C) {
        MacWanSyncSetSlot(WAN_RX_BROADCAST_FREQ, gMacWorkInfo.realUpIdx, txPower);
    }
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, sendRequestData, sendRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacWanSyncSendDisassociation(void)
{
    uint8_t                disassociationRequestData[32] = {0};
    uint16_t               disassociationRequestDataLen  = 0;
    int                    txPower                       = MacWanPowerCtrl();
    MacDisassociationParam param                         = {gMacInitCfg.advancedCfg.securityCfg.mode, ACTIVE_LEAVE, {0}};

    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    MacWanEncodeDisassociation(&param, disassociationRequestData, &disassociationRequestDataLen);
    MacWanSyncSetSlot(WAN_RX_BROADCAST_FREQ, gMacWorkInfo.realUpIdx, txPower);
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, disassociationRequestData, disassociationRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint8_t MacWanSyncSendTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;

    if (!gMacWorkInfo.sendAckReq ||
        (gMacWorkInfo.sendAckReq && (gMacWorkInfo.sendRetrans.idx >= gMacWorkInfo.sendRetrans.num)) ||
        (TWO_WAY_MODE == sTestCtrl.mode) || (JOIN_MODE == sTestCtrl.mode) || (STABILITY_MODE == sTestCtrl.mode)) {
        MacWanFreqCfoCtrl(1);
        memset(&sTestRcvQuality, 0, sizeof(SignalQuality));
        gMacWorkInfo.txStatus = TX_TIMEOUT;
        sTestJoinFinish       = 0;
    } else {
        MacWanSetResend(0x00);
    }

    info->txStatus = gMacWorkInfo.txStatus;
    *event         = TX_EVENT;
    ret            = 1;

    return ret;
}

static void MacWanSyncRcvTimeoutInit(void)
{
    timer_init_t timer_config = {.prescaler = 0, .load = 32 * gMacWorkInfo.slotPeriodLen * RCV_PERIOD_NUM, .timer_mode = TIMER_CNTMODE_ONESHOT};
    timer_init(TIMER2, &timer_config);
    timer_callback_register(TIMER2, MacWanSyncRcvTimeoutCb);
    timer_enable(TIMER2);
}

static void MacWanSyncRcvTimeoutCb(void)
{
    sRcvTimeoutFlag = 1;
}

static MacRet MacWanSetSlotBuf(uint8_t dataRateIndex, uint8_t parseSlotFlag)
{
    uint8_t realUpIdx = 0;

    realUpIdx = (dataRateIndex == sBrdHeader.rateCtrl.part1.rateMode1) ? 2 : 0;
    if (parseSlotFlag) {
        sDataRateMax = sBrdHeader.rateCtrl.part1.rateMode1;
        MacWanParseBrdHeaderSlot(sBrdHeader.rateCtrl.part1.rateMode1, &sBrdHeader.packetNum1, 0);
        gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = 4;
    }
    if (sBrdHeader.accessCtrl.rateNum >= 1) {
        if (parseSlotFlag) {
            sDataRateMax = (sBrdHeader.rateCtrl.part1.rateMode2 > sDataRateMax) ? sBrdHeader.rateCtrl.part1.rateMode2 : sDataRateMax;
            MacWanParseBrdHeaderSlot(sBrdHeader.rateCtrl.part1.rateMode2, &sBrdHeader.packetNum2, 8);
            gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = 8;
        }
        if ((0 == realUpIdx) && (dataRateIndex == sBrdHeader.rateCtrl.part1.rateMode2)) {
            realUpIdx = 6;
        }
    }
    if (sBrdHeader.accessCtrl.rateNum >= 2) {
        if (parseSlotFlag) {
            sDataRateMax = (sBrdHeader.rateCtrl.part2.rateMode1 > sDataRateMax) ? sBrdHeader.rateCtrl.part2.rateMode1 : sDataRateMax;
            MacWanParseBrdHeaderSlot(sBrdHeader.rateCtrl.part2.rateMode1, &sBrdHeader.packetNum3, 16);
            gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = 12;
        }
        if ((0 == realUpIdx) && (dataRateIndex == sBrdHeader.rateCtrl.part2.rateMode1)) {
            realUpIdx = 10;
        }
    }
    if (sBrdHeader.accessCtrl.rateNum >= 3) {
        if (parseSlotFlag) {
            sDataRateMax = (sBrdHeader.rateCtrl.part2.rateMode2 > sDataRateMax) ? sBrdHeader.rateCtrl.part2.rateMode2 : sDataRateMax;
            MacWanParseBrdHeaderSlot(sBrdHeader.rateCtrl.part2.rateMode2, &sBrdHeader.packetNum4, 24);
            gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = 16;
        }
        if ((0 == realUpIdx) && (dataRateIndex == sBrdHeader.rateCtrl.part2.rateMode2)) {
            realUpIdx = 14;
        }
    }

    if (realUpIdx > 0) {
        gMacWorkInfo.realUpIdx = realUpIdx;

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static void MacWanParseBrdHeaderSlot(uint8_t rateIdx, PacketNum *packetNum, uint16_t offset)
{
    uint16_t dataPktLen = (7 == rateIdx) ? WAN_PKT18_LEN : WAN_PKT_LEN;

    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset])->type     = OPTS_RX_BCN;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset])->rate     = rateIdx;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset])->len      = 1;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 2])->type = OPTS_RX_DATA;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 2])->rate = rateIdx;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 2])->len  = WAN_BRD_LEN;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 4])->type = OPTS_TX_DATA;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 4])->rate = rateIdx;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 4])->len  = (packetNum->uplinkNum + 1) * dataPktLen;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 6])->type = OPTS_RX_DATA;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 6])->rate = rateIdx;
    ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[offset + 6])->len  = (packetNum->downlinkNum + 1) * dataPktLen;
}

static uint32_t MacWanCalcGapTime(uint8_t tddNum)
{
    uint32_t minGap = 0;

    for (uint32_t secondNum = 1; secondNum <= IDLE_TIME_SECOND_NUM_MAX; secondNum++) {
        uint32_t totalTime = secondNum * 1000000;
        for (uint32_t frameNum = tddNum; frameNum <= IDLE_TIME_FRAME_NUM_MAX; frameNum += tddNum) {
            if (totalTime % frameNum == 0) {
                uint32_t period = totalTime / frameNum;
                if (period == gMacWorkInfo.slotPeriodLen) {
                    return 0;
                } else if (period > gMacWorkInfo.slotPeriodLen) {
                    uint32_t gap = period - gMacWorkInfo.slotPeriodLen;
                    if ((0 == minGap) || (gap < minGap)) {
                        minGap = gap;
                    }
                }
            }
        }
    }

    return minGap;
}

static uint8_t MacWanAckProcess(MacWanPkt *macPkt, TxStatus *txStatus, MacStatusEvent *event, uint8_t *ret)
{
    uint8_t flag = 0;

    if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) && gMacWorkInfo.sendAckReq &&
        (macPkt->frameHeader.frameCnt == gMacWorkInfo.frameCnt) && macPkt->frameHeader.frameCtrl.ack) {
        if (macPkt->frameHeader.sendCtrl.ack == 0x0F) {
            MacWanFreqCfoCtrl(1);
            gMacWorkInfo.txStatus = TX_FINISH;
            if (TWO_WAY_MODE == sTestCtrl.mode) {
                sTestDataRcvNum++;
                sTestRcvQuality.rssi = gMacWorkInfo.nwkStatusInfo.joinInfo.rssi;
                sTestRcvQuality.snr  = gMacWorkInfo.nwkStatusInfo.joinInfo.snr;
            } else if ((JOIN_MODE == sTestCtrl.mode) && (sTestJoinNum >= TEST_JOIN_NUM) && (2 != sTestJoinFinish)) {
                sTestJoinFinish = 2;
            } else if (STABILITY_MODE == sTestCtrl.mode) {
                sTestStabRcvNum++;
            }
        } else {
            MacWanSetResend(macPkt->frameHeader.sendCtrl.ack);
        }

        *txStatus = gMacWorkInfo.txStatus;
        *event    = TX_EVENT;
        *ret      = 1;
        flag      = 1;
    }

    return flag;
}

static void MacWanSetResend(uint8_t ackValue)
{
    gMacWorkInfo.sendSubPkt.idx = 1;
    if ((ackValue & 0x01) == 0) {
        gMacWorkInfo.sendSubPkt.idx = 1;
    } else if ((ackValue & 0x02) == 0) {
        if (gMacWorkInfo.sendSubPkt.num <= 4) {
            gMacWorkInfo.sendSubPkt.idx = 2;
        } else if (gMacWorkInfo.sendSubPkt.num <= 8) {
            gMacWorkInfo.sendSubPkt.idx = 3;
        } else if (gMacWorkInfo.sendSubPkt.num <= 12) {
            gMacWorkInfo.sendSubPkt.idx = 4;
        } else {
            gMacWorkInfo.sendSubPkt.idx = 5;
        }
    } else if ((ackValue & 0x04) == 0) {
        if (gMacWorkInfo.sendSubPkt.num <= 4) {
            gMacWorkInfo.sendSubPkt.idx = 3;
        } else if (gMacWorkInfo.sendSubPkt.num <= 8) {
            gMacWorkInfo.sendSubPkt.idx = 5;
        } else if (gMacWorkInfo.sendSubPkt.num <= 12) {
            gMacWorkInfo.sendSubPkt.idx = 7;
        } else {
            gMacWorkInfo.sendSubPkt.idx = 9;
        }
    } else if ((ackValue & 0x08) == 0) {
        if (gMacWorkInfo.sendSubPkt.num <= 4) {
            gMacWorkInfo.sendSubPkt.idx = 4;
        } else if (gMacWorkInfo.sendSubPkt.num <= 8) {
            gMacWorkInfo.sendSubPkt.idx = 7;
        } else if (gMacWorkInfo.sendSubPkt.num <= 12) {
            gMacWorkInfo.sendSubPkt.idx = 10;
        } else {
            gMacWorkInfo.sendSubPkt.idx = 13;
        }
    }
    if (gMacWorkInfo.sendSubPkt.idx > gMacWorkInfo.sendSubPkt.num) {
        gMacWorkInfo.sendSubPkt.idx = 1;
    }

    if (gMacWorkInfo.sendRetrans.idx >= gMacWorkInfo.sendRetrans.num) {
        gMacWorkInfo.txStatus = TX_TIMEOUT;
    } else {
        gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
        gMacWorkInfo.sendRetrans.idx++;
        gMacWorkInfo.txStatus++;
        sSendType = SEND_DATA;
    }
}

static int MacWanPowerCtrl(void)
{
    if (POWER_CTRL_OFF == gMacInitCfg.advancedCfg.powerCtrl.mode) {
        return gMacInitCfg.basicCfg.txPower;
    } else {
        int txPower;
        int brdRssiSum = 0;
        int brdRssiAvg = 0;

        for (int i = 0; i < DATA_QUALITY_NUM; i++) {
            brdRssiSum += sBrdQuality[i].rssi;
        }
        brdRssiAvg = brdRssiSum / DATA_QUALITY_NUM;
        if (brdRssiAvg > -6) {
            brdRssiAvg = -50;
        } else if (brdRssiAvg > -15) {
            brdRssiAvg = -60;
        } else if (brdRssiAvg > -60) {
            brdRssiAvg = -64;
        } else if (brdRssiAvg > -70) {
            brdRssiAvg -= 4;
            if (brdRssiAvg < -70) {
                brdRssiAvg = -70;
            }
        }
        txPower = gMacInitCfg.advancedCfg.powerCtrl.gwPower - brdRssiAvg + gMacInitCfg.advancedCfg.powerCtrl.gwRssi;
        if (txPower > MAC_P20_DBM) {
            txPower = MAC_P20_DBM;
        } else if (txPower < MAC_N40_DBM) {
            txPower = MAC_N40_DBM;
        }
        txPower = txPower / 4 * 4;

        return txPower;
    }
}

static void MacWanRateCtrl(void)
{
    // Keep the receive rate and its slot aligned with the held frequency.
    if (sNoAckHopDeadline && ((SysTimer_GetLoadValue() >> 5) < sNoAckHopDeadline ||
                              (TX_SEND == gMacWorkInfo.txStatus && gMacWorkInfo.sendSubPkt.idx > 1))) {
        return;
    }
    int     brdSnrSum     = 0;
    int     brdSnrAvg     = 0;
    uint8_t dataRateIndex = (MAC_RATE_MODE_18 == gMacInitCfg.basicCfg.rateMode[0]) ? 7 : gMacInitCfg.basicCfg.rateMode[0] - MAC_RATE_MODE_5;

    for (int i = 0; i < DATA_QUALITY_NUM; i++) {
        brdSnrSum += sBrdQuality[i].snr;
    }
    brdSnrAvg = brdSnrSum / DATA_QUALITY_NUM;
    if (brdSnrAvg > gMacInitCfg.advancedCfg.rateCtrl.snrBegin) {
        dataRateIndex += (brdSnrAvg - gMacInitCfg.advancedCfg.rateCtrl.snrBegin + gMacInitCfg.advancedCfg.rateCtrl.snrOffset - 1) / gMacInitCfg.advancedCfg.rateCtrl.snrOffset;
    }
    if (dataRateIndex > sDataRateMax) {
        dataRateIndex = sDataRateMax;
    }
    if (dataRateIndex != sDataRateIndex) {
        if (MacWanSetSlotBuf(dataRateIndex, false) == MAC_SUCCESS) {
            sDataRateIndex = dataRateIndex;
            if (gMacInitCfg.advancedCfg.securityCfg.mode % 2) {
                gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 15;
            } else {
                gMacWorkInfo.nwkStatusInfoExt.txLenMax = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len - 13;
            }
            if (gPrintMask) {
                tk_printf("HOP_RATE_SNR:%d,%d\r\n", (7 == dataRateIndex) ? MAC_RATE_MODE_18 : (dataRateIndex + MAC_RATE_MODE_5), brdSnrAvg);
            }
        }
    }
}

static void MacWanPrintRx(uint8_t slotIdx, uint8_t *rcvBuf, uint16_t len, SignalQuality *signalQuality)
{
    if (1 == gPrintMask) {
        if (FIXED_BRD_SLOT_INDEX == slotIdx) {
            tk_printf("RX_TDD:%d,%d,%d,%d,%d\r\n", rcvBuf[4], signalQuality->rssi, signalQuality->snr, signalQuality->cfo, sBcnBits);
        } else {
            uint8_t      frameType = rcvBuf[0] >> 4;
            WanFrameCtrl frameCtrl = *(WanFrameCtrl *)&rcvBuf[7];
            SubPkt       subPkt    = *(SubPkt *)&rcvBuf[9];

            if (((CONFIRM_DATA == frameType) || (UNCONFIRM_DATA == frameType) || (LOOPBACK_REQUEST == frameType)) &&
                frameCtrl.subPktFlag) {
                tk_printf("RX_DATA:%d,%d:%d,%d,%d,%d\r\n", rcvBuf[0] >> 4, subPkt.idx, subPkt.num, signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
            } else {
                tk_printf("RX_DATA:%d,%d,%d,%d\r\n", frameType, signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
            }
        }
    } else if (gPrintMask >= 2) {
        if (FIXED_BRD_SLOT_INDEX == slotIdx) {
            tk_printf("RX_BRD:%d,%d,%d,", signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
        } else {
            tk_printf("RX_DATA:%d,%d,%d,", signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
        }
        for (int i = 0; i < len; i++) {
            tk_printf("%02X", rcvBuf[i]);
        }
        tk_printf("\r\n");
    }
}

static void MacWanInitTest(TestCtrl testCtrl)
{
    sNoAckHopDeadline = 0;
    sTestCtrl            = testCtrl;
    sTestDataSendNum     = 1;
    sTestDataRcvNum      = 0;
    sTestBcnRcvNum       = 0;
    sTestBcnLossNum      = 0;
    sTestBcnLossMax      = 0;
    sTestBrdNum          = 0;
    sTestJoinNum         = 0;
    sTestJoinSuccessNum  = 0;
    sTestJoinTimeSum     = 0;
    sTestJoinTimeMax     = 0;
    sTestJoinFinish      = 0;
    sTestBrdRssiSum      = 0;
    sTestBrdSnrSum       = 0;
    sTestStabIndex       = (uint32_t)rand() % TEST_STABILITY_RANGE + TEST_STABILITY_BASIC;
    sTestStabSendNum     = 1;
    sTestStabRcvNum      = 0;
    sTestOfflineNum      = 0;
    sTestRecoveryTimeMax = 0;
    sTestFrameNum        = 0;
    sTestBcnCfoSum       = 0;
    sTestBcnCfoMax       = 0;
    sTestBcnCfoMin       = 0;

    gMacWorkInfo.txStatus = TX_IDLE;
    sSendType             = SEND_IDLE;
    memset(&sTestBrdQuality, 0, sizeof(SignalQuality));
    memset(&sTestRcvQuality, 0, sizeof(SignalQuality));

    if (sTestCtrl.mode) {
        sTestTurn++;
    }
    if (JOIN_MODE == sTestCtrl.mode) {
        MacCtrlWanSyncScan();
    }
}

static void MacWanSendTest(void)
{
    if (gMacWorkInfo.nwkStatusInfoExt.txLenMax >= 38) {
        uint8_t offset                        = 0;
        gMacWorkInfo.sendDataLen              = gMacWorkInfo.nwkStatusInfoExt.txLenMax;
        gMacWorkInfo.sendAckReq               = (ONE_WAY_MODE != sTestCtrl.mode);
        gMacWorkInfo.sendPort                 = 0;
        gMacWorkInfo.sendSubPkt.num           = 1;
        gMacWorkInfo.sendSubPkt.idx           = 1;
        gMacWorkInfo.sendRetrans.num          = 0;
        gMacWorkInfo.sendRetrans.idx          = 0;
        *(uint16_t *)gMacWorkInfo.sendBuf     = TEST_HEADER;
        *(TestCtrl *)&gMacWorkInfo.sendBuf[2] = sTestCtrl;
        gMacWorkInfo.sendBuf[3]               = sTestTurn;
        if ((ONE_WAY_MODE == sTestCtrl.mode) || (TWO_WAY_MODE == sTestCtrl.mode)) {
            gMacWorkInfo.sendBuf[4]  = (sTestDataSendNum >> 24) & 0xFF;
            gMacWorkInfo.sendBuf[5]  = (sTestDataSendNum >> 16) & 0xFF;
            gMacWorkInfo.sendBuf[6]  = (sTestDataSendNum >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[7]  = sTestDataSendNum & 0xFF;
            gMacWorkInfo.sendBuf[8]  = (sTestBcnRcvNum >> 24) & 0xFF;
            gMacWorkInfo.sendBuf[9]  = (sTestBcnRcvNum >> 16) & 0xFF;
            gMacWorkInfo.sendBuf[10] = (sTestBcnRcvNum >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[11] = sTestBcnRcvNum & 0xFF;
            gMacWorkInfo.sendBuf[12] = (sTestBrdNum >> 24) & 0xFF;
            gMacWorkInfo.sendBuf[13] = (sTestBrdNum >> 16) & 0xFF;
            gMacWorkInfo.sendBuf[14] = (sTestBrdNum >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[15] = sTestBrdNum & 0xFF;
            gMacWorkInfo.sendBuf[16] = sTestBcnLossMax;
            gMacWorkInfo.sendBuf[17] = sTestJoinNum;
            gMacWorkInfo.sendBuf[18] = sTestBrdQuality.rssi;
            gMacWorkInfo.sendBuf[19] = sTestBrdQuality.snr;
            gMacWorkInfo.sendBuf[20] = (sTestBrdQuality.cfo >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[21] = sTestBrdQuality.cfo & 0xFF;
            gMacWorkInfo.sendBuf[22] = (7 == sDataRateIndex) ? MAC_RATE_MODE_18 : (sDataRateIndex + MAC_RATE_MODE_5);
            offset                   = 23;
            if (TWO_WAY_MODE == sTestCtrl.mode) {
                gMacWorkInfo.sendBuf[offset]     = (sTestDataRcvNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[offset + 1] = (sTestDataRcvNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[offset + 2] = (sTestDataRcvNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[offset + 3] = sTestDataRcvNum & 0xFF;
                gMacWorkInfo.sendBuf[offset + 4] = sTestRcvQuality.rssi;
                gMacWorkInfo.sendBuf[offset + 5] = sTestRcvQuality.snr;
                offset += 6;
                if (sTestDataSendNum > 1) {
                    uint32_t lossNum, lossRate;
                    uint32_t sendNum = sTestDataSendNum - 1;
                    if (sTestDataRcvNum > sendNum) {
                        sTestDataRcvNum = sendNum;
                    }
                    lossNum  = sendNum - sTestDataRcvNum;
                    lossRate = lossNum * 1000 / sendNum;
                    tk_printf("+LOSS_RATE:%u.%u%%, RECV:%u, LOSS:%u, SEND:%u\r\n", lossRate / 10, lossRate % 10, sTestDataRcvNum, lossNum, sendNum);
                }
            }
            sTestDataSendNum++;
        } else if ((JOIN_MODE == sTestCtrl.mode) && (sTestJoinNum >= TEST_JOIN_NUM) && !sSuccessFlag && !sTestJoinFinish) {
            sTestJoinFinish          = 1;
            gMacWorkInfo.sendBuf[4]  = sTestJoinNum;
            gMacWorkInfo.sendBuf[5]  = sTestJoinSuccessNum;
            gMacWorkInfo.sendBuf[6]  = ((sTestJoinTimeSum / sTestJoinSuccessNum) >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[7]  = (sTestJoinTimeSum / sTestJoinSuccessNum) & 0xFF;
            gMacWorkInfo.sendBuf[8]  = (sTestJoinTimeMax >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[9]  = sTestJoinTimeMax & 0xFF;
            gMacWorkInfo.sendBuf[10] = (sTestBcnRcvNum >> 24) & 0xFF;
            gMacWorkInfo.sendBuf[11] = (sTestBcnRcvNum >> 16) & 0xFF;
            gMacWorkInfo.sendBuf[12] = (sTestBcnRcvNum >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[13] = sTestBcnRcvNum & 0xFF;
            gMacWorkInfo.sendBuf[14] = (sTestBrdNum >> 24) & 0xFF;
            gMacWorkInfo.sendBuf[15] = (sTestBrdNum >> 16) & 0xFF;
            gMacWorkInfo.sendBuf[16] = (sTestBrdNum >> 8) & 0xFF;
            gMacWorkInfo.sendBuf[17] = sTestBrdNum & 0xFF;
            gMacWorkInfo.sendBuf[18] = sTestBrdRssiSum / sTestBrdNum;
            gMacWorkInfo.sendBuf[19] = sTestBrdSnrSum / sTestBrdNum;
            offset                   = 20;
            tk_printf("+TEST_JOIN_RESULT:%d,%d,%d,%d,%d,%d,%d\r\n", sTestJoinNum, sTestJoinSuccessNum, sTestJoinTimeMax,
                      sTestBcnRcvNum, sTestBrdNum, sTestBrdRssiSum, sTestBrdSnrSum);
        } else if (STABILITY_MODE == sTestCtrl.mode) {
            if (sTestFrameNum % sTestStabIndex == 0) {
                gMacWorkInfo.sendBuf[4]  = (sTestStabSendNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[5]  = (sTestStabSendNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[6]  = (sTestStabSendNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[7]  = sTestStabSendNum & 0xFF;
                gMacWorkInfo.sendBuf[8]  = (sTestStabRcvNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[9]  = (sTestStabRcvNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[10] = (sTestStabRcvNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[11] = sTestStabRcvNum & 0xFF;
                gMacWorkInfo.sendBuf[12] = sTestOfflineNum;
                gMacWorkInfo.sendBuf[13] = sTestJoinNum;
                gMacWorkInfo.sendBuf[14] = (sTestRecoveryTimeMax >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[15] = sTestRecoveryTimeMax & 0xFF;
                gMacWorkInfo.sendBuf[16] = (sTestFrameNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[17] = (sTestFrameNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[18] = (sTestFrameNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[19] = sTestFrameNum & 0xFF;
                gMacWorkInfo.sendBuf[20] = (sTestBcnRcvNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[21] = (sTestBcnRcvNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[22] = (sTestBcnRcvNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[23] = sTestBcnRcvNum & 0xFF;
                gMacWorkInfo.sendBuf[24] = (sTestBrdNum >> 24) & 0xFF;
                gMacWorkInfo.sendBuf[25] = (sTestBrdNum >> 16) & 0xFF;
                gMacWorkInfo.sendBuf[26] = (sTestBrdNum >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[27] = sTestBrdNum & 0xFF;
                gMacWorkInfo.sendBuf[28] = sTestBrdRssiSum / sTestBrdNum;
                gMacWorkInfo.sendBuf[29] = sTestBrdSnrSum / sTestBrdNum;
                gMacWorkInfo.sendBuf[30] = (sTestBcnCfoMax >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[31] = sTestBcnCfoMax & 0xFF;
                gMacWorkInfo.sendBuf[32] = ((sTestBcnCfoSum / sTestBcnRcvNum) >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[33] = (sTestBcnCfoSum / sTestBcnRcvNum) & 0xFF;
                gMacWorkInfo.sendBuf[34] = (sTestBcnCfoMin >> 8) & 0xFF;
                gMacWorkInfo.sendBuf[35] = sTestBcnCfoMin & 0xFF;
                gMacWorkInfo.sendBuf[36] = 0;
                gMacWorkInfo.sendBuf[37] = (7 == sDataRateIndex) ? MAC_RATE_MODE_18 : (sDataRateIndex + MAC_RATE_MODE_5);
                offset                   = 38;
                tk_printf("+TEST_STABILITY_SEND:%u,%u\r\n", sTestStabSendNum, sTestStabRcvNum);
                sTestStabSendNum++;
            } else {
                if (sTestFrameNum % 10 == 1) {
                    uint32_t testBcnCfoSum1 = sTestBcnCfoSum >> 32;
                    uint32_t testBcnCfoSum2 = sTestBcnCfoSum & 0xFFFFFFFF;
                    tk_printf("+TEST_STABILITY_MONITOR:%u,%d,%d,%d,%d,%u,%u,%d,%d,%d\r\n", sTestFrameNum, sTestBcnRcvNum, sTestBrdNum,
                              sTestBrdRssiSum, sTestBrdSnrSum, testBcnCfoSum1, testBcnCfoSum2, sTestBcnCfoMin, sTestBcnCfoMax, sTestStabIndex);
                }
                return;
            }
        } else {
            return;
        }

        for (int i = 0; i < (gMacWorkInfo.sendDataLen - offset) / 4; i++) {
            *((uint32_t *)(&gMacWorkInfo.sendBuf[offset + i * 4])) = rand();
        }
        for (int i = 0; i < (gMacWorkInfo.sendDataLen - offset) % 4; i++) {
            gMacWorkInfo.sendBuf[offset + (gMacWorkInfo.sendDataLen - offset) / 4 * 4 + i] = rand() & 0xFF;
        }
        gMacWorkInfo.frameCnt++;
        MacWanSyncSendSubPkt();
        if (gMacWorkInfo.sendAckReq) {
            gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
            gMacWorkInfo.txStatus      = TX_SEND;
        }
    }
}

static void MacWanFreqCfoCtrl(uint32_t ctrl)
{
    if (sFreqCfoCtrl != ctrl) {
        TestCfg testCfg = {
            .singleToneCfg = {ctrl, 0}
        };
        Tk86xxTestMode(0x11, &testCfg);
        sFreqCfoCtrl = ctrl;
        if (gPrintMask) {
            if (ctrl) {
                tk_printf("FREQ_OFFSET_OPEN\r\n");
            } else {
                tk_printf("FREQ_OFFSET_CLOSE\r\n");
            }
        }
    }
}
