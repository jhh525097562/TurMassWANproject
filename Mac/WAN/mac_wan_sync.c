#include <stdlib.h>
#include <string.h>
#include "tk8620_soc.h"
#include "mac_mem.h"
#include "mac_tea.h"
#include "mac_aes.h"
#include "mac_common.h"
#include "mac_parser.h"
#include "tk_printf.h"

#define WAN_HEADER_LEN           15
#define WAN_PKT_LEN              26
#define WAN_PKT18_LEN            40
#define WAN_BRD_FREQ_OFFSET      (20000)
#define WAN_DOWNLINK_SLOT_INDEX  2
#define IDLE_TIME_SECOND_NUM_MAX 10
#define IDLE_TIME_FRAME_NUM_MAX  64
#define JOIN_PERIOD_NUM          12
#define SEND_PERIOD_NUM          12
#define RCV_PERIOD_NUM           20
#define BCN_BITS_FREE_OPEN       0xFF

extern uint8_t     gInitFlag;
extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;
extern uint32_t    gPrintMask;
static uint32_t    sIdleTime       = 0;
static MacRateLen  sRateLen        = {0};
static uint8_t     sJoinFlag       = 0;
static uint8_t     sSuccessFlag    = 0;
static SendType    sSendType       = SEND_IDLE;
static uint16_t    sSendFirstLen   = 0;
static uint16_t    sSendMiddleLen  = 0;
static uint16_t    sRcvPayloadLen  = 0;
static uint16_t    sRcvPort        = 0;
static uint8_t     sRcvTimeoutFlag = 0;
static uint32_t    sBcnBitsCtrl    = BCN_BITS_FREE_OPEN;
static uint8_t     sBcnBitsBuf     = 0;

static uint8_t  sTestFlag    = 0;
static uint32_t sTestSendNum = 1;
static uint32_t sTestRcvNum  = 0;

static MacRet MacWanSyncInitSlot(void);
static void   MacWanSyncSetSlot(uint8_t rcvHopFlag, int txPower);

static uint8_t MacWanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static MacRet  MacWanSyncJoinRequest(void);

static uint8_t MacWanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);

static uint8_t MacWanSyncDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacWanSyncDisassociationTimeout(MacStatusEvent *event, MacStatusInfo *info);
static void    MacWanSyncDisassociationClear(void);

static MacRet  MacWanSyncSendSubPkt(void);
static MacRet  MacWanSyncSendAck(void);
static MacRet  MacWanSyncSendDisassociation(void);
static uint8_t MacWanSyncSendTimeout(MacStatusEvent *event, MacStatusInfo *info);
static void    MacWanSyncRcvTimeoutInit(void);
static void    MacWanSyncRcvTimeoutCb(void);

static uint32_t MacWanCalcGapTime(void);
static uint8_t  MacWanAckProcess(MacWanPkt *macPkt, TxStatus *txStatus, MacStatusEvent *event, uint8_t *ret);
static void     MacWanSetResend(uint8_t ackValue);
static void     MacWanBcnBitsCtrl(uint32_t ctrl);
static void     MacWanPrintRx(uint8_t *rcvBuf, uint16_t len, SignalQuality *signalQuality);

MacRet MacInitWanSync(void)
{
    MacRet ret;

    if (gInitFlag) {
        gInitFlag = 0;
        MacParamGet();
    }

    memcpy(&sRateLen, &gMacInitCfg.basicCfg.rateLen, sizeof(MacRateLen));
    if (MAC_RATE_MODE_18 == sRateLen.rateMode) {
        sRateLen.uplinkLen   = (sRateLen.uplinkLen + WAN_HEADER_LEN + WAN_PKT18_LEN - 1) / WAN_PKT18_LEN * WAN_PKT18_LEN;
        sRateLen.downlinkLen = (sRateLen.downlinkLen + WAN_HEADER_LEN + WAN_PKT18_LEN - 1) / WAN_PKT18_LEN * WAN_PKT18_LEN;
    } else {
        sRateLen.uplinkLen   = (sRateLen.uplinkLen + WAN_HEADER_LEN + WAN_PKT_LEN - 1) / WAN_PKT_LEN * WAN_PKT_LEN;
        sRateLen.downlinkLen = (sRateLen.downlinkLen + WAN_HEADER_LEN + WAN_PKT_LEN - 1) / WAN_PKT_LEN * WAN_PKT_LEN;
    }

    sIdleTime = 0;
    ret       = MacWanSyncInitSlot();
    if (MAC_SUCCESS == ret) {
        sIdleTime = MacWanCalcGapTime();
        if (sIdleTime > 0) {
            ret = MacWanSyncInitSlot();
        }
    }
    if (MAC_SUCCESS == ret) {
        Tk86xxOpenRadio();
    }

    return ret;
}

MacRet MacCtrlWanSync(MacCtrlType type, void *param)
{
    switch (type) {
        case START_DISASSOCIATION: {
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
                gMacWorkInfo.sendDataLen = 0;
                memset(&gMacWorkInfo.nwkStatusInfo.brdInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.brdInfo));
                memset(&gMacWorkInfo.nwkStatusInfo.joinInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.joinInfo));
                gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = ADDR_LONG;
                gMacWorkInfo.nwkStatusInfo.joinInfo.joinType = *(MacJoinType *)param;
                MacWanSyncInitSlot();
                Tk86xxOpenRadio();
                delay_ms(((uint32_t)SysTimer_GetLoadValue() % SEARCH_DELAY_MAX) * SEARCH_DELAY_UNIT);
                tk_printf("+NWKINFO:%d\r\n%u\r\n", NWK_JOIN, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq);
                gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                sJoinFlag                                      = 1;

                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        }
        case TEST_SEND: {
            sTestFlag             = ((uint8_t *)param)[0] - '0';
            gMacWorkInfo.txStatus = TX_IDLE;
            sSendType             = SEND_IDLE;
            if (sTestFlag) {
                sTestSendNum = 1;
                sTestRcvNum  = 0;
            }

            return MAC_SUCCESS;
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
            MacWanSyncInitSlot();
            Tk86xxOpenRadio();
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncJoinProcess(event, info, &status);
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncMonitorProcess(event, info, &status);
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacWanSyncDisassociationProcess(event, info, &status);
        }
    }

    if (!ret) {
        if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > (gMacWorkInfo.slotPeriodLen * JOIN_PERIOD_NUM + 1000000)) {
                tk_printf("+NWKINFO:%d\r\n%u\r\n", NWK_JOIN, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq);
                gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                sJoinFlag                                      = 1;
            }
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            if ((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) {
                uint32_t sendTimeout = gMacWorkInfo.slotPeriodLen * SEND_PERIOD_NUM / 1000 + 1000;
                if (gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout > 0) {
                    sendTimeout = gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout;
                } else if (sendTimeout < SYNC_SEND_TIMEOUT) {
                    sendTimeout = SYNC_SEND_TIMEOUT;
                }
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > sendTimeout * 1000) {
                    ret = MacWanSyncSendTimeout(event, info);
                }
            } else if (sRcvTimeoutFlag) {
                sRcvTimeoutFlag = 0;
                MacWanSyncSetSlot(false, MAC_P20_DBM);
            }
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            if (TX_SEND == gMacWorkInfo.txStatus) {
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > gMacWorkInfo.slotPeriodLen) {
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
        (gMacWorkInfo.nwkStatusInfoExt.txLenMax > 0) && (info->len > 0) && !sTestFlag) {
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
    MacWanSyncInitSlot();
    Tk86xxOpenRadio();
}

static MacRet MacWanSyncInitSlot()
{
    ChipInfo info;
    InitCfg  initCfg = {
        SYNC_8710, 0, 3, IRQ_LAST_SLOT, {0, 0},
            0x10
    };
    SlotCfg slotCfg[3];

    memset((uint8_t *)slotCfg, 0, sizeof(SlotCfg) * 3);
    for (int i = 0; i < 3; i++) {
        slotCfg[i].slotType  = (0 == i) ? SLOT_BCN : SLOT_DATA;
        slotCfg[i].slotState = (1 == i) ? SLOT_TX : SLOT_RX;
        if (0 == i) {
            if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
                slotCfg[i].freq                         = gMacInitCfg.basicCfg.freqSlot.freqs[0];
                gMacWorkInfo.nwkStatusInfo.bcnInfo.freq = gMacInitCfg.basicCfg.freqSlot.freqs[0];
            } else {
                slotCfg[i].freq                         = gMacInitCfg.basicCfg.freqCfg.list[0];
                gMacWorkInfo.nwkStatusInfo.bcnInfo.freq = gMacInitCfg.basicCfg.freqCfg.list[0];
            }
        } else {
            if (gMacInitCfg.basicCfg.freqSlot.freqs[2] > 0) {
                slotCfg[i].freq = gMacInitCfg.basicCfg.freqSlot.freqs[2];
            } else {
                slotCfg[i].freq = gMacInitCfg.basicCfg.freqCfg.list[0] + WAN_BRD_FREQ_OFFSET;
            }
        }
        slotCfg[i].txPower  = gMacInitCfg.basicCfg.txPower;
        slotCfg[i].rateMode = sRateLen.rateMode;
        if (0 == i) {
            slotCfg[i].byteLen = 1;
        } else if (1 == i) {
            slotCfg[i].byteLen = sRateLen.uplinkLen;
        } else if (2 == i) {
            slotCfg[i].byteLen = sRateLen.downlinkLen;
        }
    }
    if (RATE_MODE_7 == slotCfg[0].rateMode) {
        slotCfg[0].slotLenOffset = 21000;
    } else if (RATE_MODE_8 == slotCfg[0].rateMode) {
        slotCfg[0].slotLenOffset = 32000;
    }
    slotCfg[2].slotLenOffset = sIdleTime;

    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, 3, slotCfg) == API_SUCCESS)) {
        Tk86xxGetChipInfo(&info);
        gMacWorkInfo.slotPeriodLen = info.slotPeriodLen;
        sBcnBitsCtrl               = BCN_BITS_FREE_OPEN;

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static void MacWanSyncSetSlot(uint8_t rcvHopFlag, int txPower)
{
    if (0 == gMacInitCfg.basicCfg.freqSlot.freqs[2]) {
        SlotCfg slotCfg[2] = {
            [0] = {.slotType = SLOT_DATA, .slotState = SLOT_TX, .txPower = txPower, .rateMode = sRateLen.rateMode, .byteLen = sRateLen.uplinkLen,   .timeLen = 0, .bcnId = 0, .slotLenOffset = 0        },
            [1] = {.slotType = SLOT_DATA, .slotState = SLOT_RX, .txPower = txPower, .rateMode = sRateLen.rateMode, .byteLen = sRateLen.downlinkLen, .timeLen = 0, .bcnId = 0, .slotLenOffset = sIdleTime},
        };
        int      offset  = 0;
        uint32_t hopFreq = 60000;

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
        offset          = (uint32_t)rand() % hopFreq - hopFreq / 2;
        slotCfg[0].freq = gMacWorkInfo.nwkStatusInfo.bcnInfo.freq + offset;
        if (rcvHopFlag) {
            slotCfg[1].freq = slotCfg[0].freq;
        } else {
            slotCfg[1].freq = gMacWorkInfo.nwkStatusInfo.brdInfo.freq;
        }
        Tk86xxSetSlot(1, 2, slotCfg);
        if (gPrintMask) {
            tk_printf("+HOP_FREQ_POWER:%u,%u,%d,%d\r\n", slotCfg[0].freq, slotCfg[1].freq, offset, txPower);
        }
    }
}

static uint8_t MacWanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality bcnQuality, dataQuality;

    if (0 == status->slotIdx) {
        if (RX_DONE == status->slotIrq) {
            Tk86xxRcvData(&sBcnBitsBuf, 1, NULL);
        }
        if (sJoinFlag) {
            if (MacWanSyncJoinRequest() == MAC_SUCCESS) {
                sJoinFlag = 0;
            }
        }
    } else if ((WAN_DOWNLINK_SLOT_INDEX == (status->slotIdx % 3)) && (RX_DONE == status->slotIrq)) {
        uint16_t joinAcceptDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL);
        Tk86xxGetSignalQuality(&bcnQuality, &dataQuality);
        if ((joinAcceptDataLen > 0) && (joinAcceptDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacWanHeader macHeader;
            MacWanPrintRx(gMacWorkInfo.rcvSubBuf, joinAcceptDataLen, &dataQuality);
            if ((MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, joinAcceptDataLen) == MAC_SUCCESS) && (JOIN_ACCEPT == macHeader.part1.frameType)) {
                WanJoinAcceptPayload payload = {0};
                if ((MacWanDecodeJoinPayload(&payload, &gMacWorkInfo.rcvSubBuf[sizeof(MacHeader)], joinAcceptDataLen - sizeof(MacHeader)) == MAC_SUCCESS) &&
                    (memcmp(payload.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0)) {
                    if (!payload.result.status) {
                        uint16_t nwkId = payload.nwkId;

                        SetSignalQuality(&bcnQuality, NULL, &dataQuality);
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
                        createTeaNwkSkey(gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        createAesNwkSkey(gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        MacWanBcnBitsCtrl(BCN_BITS_FREE_OPEN);
                        Tk86xxCloseRadio();
                        MacParamSet(0);
                        MacWanSyncInitSlot();
                        Tk86xxOpenRadio();
                        sSuccessFlag = 1;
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

    gMacWorkInfo.nwkStatusInfoExt.deviceNonce = SysTimer_GetLoadValue();
    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    memcpy(param.deviceNonce, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce, sizeof(param.deviceNonce));
    if (gMacInitCfg.advancedCfg.securityCfg.mode % 2) {
        gMacWorkInfo.nwkStatusInfoExt.txLenMax = sRateLen.uplinkLen - 15;
    } else {
        gMacWorkInfo.nwkStatusInfoExt.txLenMax = sRateLen.uplinkLen - 13;
    }
    MacWanEncodeJoin(&param, joinRequestData, &joinRequestDataLen);
    MacWanBcnBitsCtrl(sBcnBitsBuf);
    MacWanSyncSetSlot(true, gMacInitCfg.basicCfg.txPower);
    if (Tk86xxSendData(1, joinRequestData, joinRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint8_t MacWanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality dataQuality;

    if (0 == status->slotIdx) {
        if (RX_DONE == status->slotIrq) {
            Tk86xxRcvData(&sBcnBitsBuf, 1, NULL);
        }
        if (sSuccessFlag) {
            sSuccessFlag = 0;
            memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
            *event = NWK_EVENT;
            ret    = 1;
        } else if (SEND_DATA == sSendType) {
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
        } else if ((1 == sTestFlag) || ((2 == sTestFlag) && ((TX_IDLE == gMacWorkInfo.txStatus) || (gMacWorkInfo.txStatus >= TX_FINISH)))) {
            uint32_t rand                = SysTimer_GetLoadValue();
            gMacWorkInfo.sendDataLen     = gMacWorkInfo.nwkStatusInfoExt.txLenMax;
            gMacWorkInfo.sendAckReq      = (2 == sTestFlag);
            gMacWorkInfo.sendPort        = 0;
            gMacWorkInfo.sendSubPkt.num  = 1;
            gMacWorkInfo.sendSubPkt.idx  = 1;
            gMacWorkInfo.sendRetrans.num = 0;
            gMacWorkInfo.sendRetrans.idx = 0;
            gMacWorkInfo.frameCnt++;
            for (int i = 0; i < 4; i++) {
                gMacWorkInfo.sendBuf[i] = (sTestSendNum >> ((3 - i) * 8)) & 0xFF;
            }
            gMacWorkInfo.sendBuf[4] = 0xFF;
            for (int i = 0; i < (gMacWorkInfo.sendDataLen - 5) / 4; i++) {
                *((uint32_t *)(&gMacWorkInfo.sendBuf[5 + i * 4])) = rand;
            }
            for (int i = 0; i < (gMacWorkInfo.sendDataLen - 5) % 4; i++) {
                gMacWorkInfo.sendBuf[5 + (gMacWorkInfo.sendDataLen - 5) / 4 * 4 + i] = rand & 0xFF;
            }
            MacWanSyncSendSubPkt();
            if (2 == sTestFlag) {
                if (sTestSendNum > 1) {
                    uint32_t lossNum, lossRate;
                    uint32_t sendNum = sTestSendNum - 1;
                    if (sTestRcvNum > sendNum) {
                        sTestRcvNum = sendNum;
                    }
                    lossNum  = sendNum - sTestRcvNum;
                    lossRate = lossNum * 1000 / sendNum;
                    tk_printf("+LOSS_RATE:%u.%u%%, RECV:%u, LOSS:%u, SEND:%u\r\n", lossRate / 10, lossRate % 10, sTestRcvNum, lossNum, sendNum);
                }
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_SEND;
            }
            sTestSendNum++;
        }
        if (!gMacWorkInfo.sendAckReq && (TX_FINISH == gMacWorkInfo.txStatus) && (sBcnBitsCtrl != BCN_BITS_FREE_OPEN)) {
            uint64_t endTick = SysTimer_GetLoadValue() >> 5;
            if ((endTick < gMacWorkInfo.sendStartTick) || (((endTick - gMacWorkInfo.sendStartTick) > (gMacWorkInfo.slotPeriodLen * 4)) &&
                                                           ((endTick - gMacWorkInfo.sendStartTick) < (gMacWorkInfo.slotPeriodLen * 5)))) {
                MacWanBcnBitsCtrl(BCN_BITS_FREE_OPEN);
            }
        }
    } else if ((WAN_DOWNLINK_SLOT_INDEX == (status->slotIdx % 3)) && (RX_DONE == status->slotIrq)) {
        MacWanHeader macHeader;
        uint16_t     dataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &dataQuality);
        SetSignalQuality(NULL, NULL, &dataQuality);
        MacWanPrintRx(gMacWorkInfo.rcvSubBuf, dataLen, &dataQuality);
        if ((dataLen >= WAN_PKT_LEN) && (dataLen <= sizeof(gMacWorkInfo.rcvSubBuf)) &&
            (MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS)) {
            if ((CONFIRM_DATA == macHeader.part1.frameType) || (UNCONFIRM_DATA == macHeader.part1.frameType) ||
                (LOOPBACK_REQUEST == macHeader.part1.frameType)) {
                MacWanPkt macPkt = {0};
                if (MacWanDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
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
        } else if (1 == sTestFlag) {
            info->txStatus = TX_FINISH;
            *event         = TX_EVENT;
            ret            = 1;
        }
    }

    return ret;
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
    SendCtrl sendCtrl = {.ack = 0, .txPowerIdx = (gMacInitCfg.basicCfg.txPower - MAC_N40_DBM) / 4};

    MacWanEncodeData(&param, sendRequestData, &sendRequestDataLen, sendCtrl, sSendFirstLen, sSendMiddleLen);
    if ((gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) && (gMacInitCfg.advancedCfg.securityCfg.mode % 2)) {
        memcpy(&sendRequestData[sendRequestDataLen], gMacWorkInfo.sendMic, sizeof(gMacWorkInfo.sendMic));
        sendRequestDataLen += sizeof(gMacWorkInfo.sendMic);
    }
    if (!sTestFlag) {
        MacWanBcnBitsCtrl(sBcnBitsBuf);
    }
    if (1 == gMacWorkInfo.sendSubPkt.idx) {
        MacWanSyncSetSlot(true, gMacInitCfg.basicCfg.txPower);
    }
    if ((0 == gMacInitCfg.basicCfg.freqSlot.freqs[2]) && (MAC_WAN_SYNC_C == gMacInitCfg.basicCfg.deviceMode)) {
        MacWanSyncRcvTimeoutInit();
    }
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, sendRequestData, sendRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        gMacWorkInfo.sendStartTick = 0;

        return MAC_FAILED;
    }
}

static MacRet MacWanSyncSendAck(void)
{
    uint8_t             sendRequestData[32];
    uint16_t            sendRequestDataLen = 0;
    MacDataRequestParam param;
    SendCtrl            sendCtrl = {.ack = 0x0F, .txPowerIdx = (gMacInitCfg.basicCfg.txPower - MAC_N40_DBM) / 4};
    memset(&param, 0, sizeof(MacDataRequestParam));
    param.frameType = UNCONFIRM_DATA;
    param.addrMode  = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode;
    param.srcAddr   = gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 24);
    param.ack       = 1;
    param.frameCnt  = gMacWorkInfo.rcvFrameCnt;

    MacWanEncodeData(&param, sendRequestData, &sendRequestDataLen, sendCtrl, 0, 0);
    if (gMacInitCfg.basicCfg.deviceMode == MAC_WAN_SYNC_C) {
        MacWanSyncSetSlot(false, gMacInitCfg.basicCfg.txPower);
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
    MacDisassociationParam param                         = {gMacInitCfg.advancedCfg.securityCfg.mode, ACTIVE_LEAVE, {0}};

    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    MacWanEncodeDisassociation(&param, disassociationRequestData, &disassociationRequestDataLen);
    MacWanSyncSetSlot(false, gMacInitCfg.basicCfg.txPower);
    if (Tk86xxSendData(1, disassociationRequestData, disassociationRequestDataLen) == API_SUCCESS) {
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
        (2 == sTestFlag)) {
        MacWanBcnBitsCtrl(BCN_BITS_FREE_OPEN);
        gMacWorkInfo.txStatus = TX_TIMEOUT;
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

static uint32_t MacWanCalcGapTime(void)
{
    uint32_t minGap = 0;

    for (uint32_t secondNum = 1; secondNum <= IDLE_TIME_SECOND_NUM_MAX; secondNum++) {
        uint32_t totalTime = secondNum * 1000000;
        for (uint32_t frameNum = 1; frameNum <= IDLE_TIME_FRAME_NUM_MAX; frameNum++) {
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
            MacWanBcnBitsCtrl(BCN_BITS_FREE_OPEN);
            gMacWorkInfo.txStatus = TX_FINISH;
        } else {
            MacWanSetResend(macPkt->frameHeader.sendCtrl.ack);
        }
        if (2 == sTestFlag) {
            sTestRcvNum++;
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

static void MacWanPrintRx(uint8_t *rcvBuf, uint16_t len, SignalQuality *signalQuality)
{
    if (1 == gPrintMask) {
        uint8_t      frameType = rcvBuf[0] >> 4;
        WanFrameCtrl frameCtrl = *(WanFrameCtrl *)&rcvBuf[7];
        SubPkt       subPkt    = *(SubPkt *)&rcvBuf[9];

        if (((CONFIRM_DATA == frameType) || (UNCONFIRM_DATA == frameType) || (LOOPBACK_REQUEST == frameType)) &&
            frameCtrl.subPktFlag) {
            tk_printf("RX_DATA:%d,%d:%d,%d,%d,%d\r\n", rcvBuf[0] >> 4, subPkt.idx, subPkt.num, signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
        } else {
            tk_printf("RX_DATA:%d,%d,%d,%d\r\n", frameType, signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
        }
    } else if (gPrintMask >= 2) {
        tk_printf("RX_DATA:%d,%d,%d,", signalQuality->rssi, signalQuality->snr, signalQuality->cfo);
        for (int i = 0; i < len; i++) {
            tk_printf("%02X", rcvBuf[i]);
        }
        tk_printf("\r\n");
    }
}

static void MacWanBcnBitsCtrl(uint32_t ctrl)
{
    if (sBcnBitsCtrl != ctrl) {
        TestCfg testCfg = {
            .singleToneCfg = {ctrl, 0}
        };
        Tk86xxTestMode(0x11, &testCfg);
        sBcnBitsCtrl = ctrl;
        if (gPrintMask) {
            if (BCN_BITS_FREE_OPEN == ctrl) {
                tk_printf("BCN_BITS_FREE_OPEN\r\n");
            } else {
                tk_printf("BCN_BITS_FREE_CLOSE\r\n");
            }
        }
    }
}
