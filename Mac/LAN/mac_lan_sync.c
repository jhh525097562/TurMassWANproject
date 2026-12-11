#include "mac_api.h"

#if MAC_ENABLE_LAN
#include <stdlib.h>
#include <string.h>
#include "tk8620_soc.h"
#include "mac_mem.h"
#include "mac_tea.h"
#include "mac_aes.h"
#include "mac_common.h"
#include "mac_parser.h"
#include "tk_printf.h"
#include "mac_lan_sync.h"

extern uint8_t     gInitFlag;
extern uint8_t     gFreeSlot;
extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;
extern uint32_t    gPrintMask;
static uint8_t     sJoinFlag                         = 0;
static uint8_t     sSuccessFlag                      = 0;
static SendType    sSendType                         = SEND_IDLE;
static uint8_t     sRcvFixedBrdBuf[FIXED_BRD_LENGTH] = {0};
static uint8_t     sMonitorTimeoutFlag               = 0;
static uint8_t     sTestFlag                         = 0;
static uint8_t     sTestCnt                          = 0;
static uint32_t    sTestSendNum                      = 1;
static uint32_t    sTestRcvNum                       = 0;
static uint8_t     sDownFrameCnt                     = 0;         // 下行帧序号
static uint8_t     sCurrentTddIdx                    = 0;         // 当前TDD序号
static uint8_t     sLastAddrMode                     = ADDR_LONG; // 最后一次入网地址模式
static uint32_t    sLastJoinAddr                     = 0;         // 最后一次入网地址
static uint8_t     sSlotIdx                          = 0;
static uint8_t     sSlotNum                          = 0;
static uint8_t     sFreeSlotIdxMap[20]               = {0};
static uint8_t     sFreeSlotNum                      = 0;
static uint32_t    sOptimalJoinFlag                  = 0;
static uint8_t     sAckIdx                           = 0;

static void MacCtrlLanSyncScan(void);

static void    MacLanSyncBcnSearch(uint32_t bcnFreq, uint32_t masterChanFreq);
static uint8_t MacLanSyncBcnProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacLanSyncBcnTimeout(MacStatusEvent *event, MacStatusInfo *info);

static MacRet  MacLanSyncBrdSet(uint32_t freq);
static uint8_t MacLanSyncBrdProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacLanSyncBrdTimeout(MacStatusEvent *event, MacStatusInfo *info);

static void   MacLanSyncInitSlotCfg(int index, OptsSetSlotValue *optsSetSlotValue, SlotCfg *slotCfg, uint32_t bcnFreq, uint32_t brdFreq, uint32_t dataFreq);
static MacRet MacLanSyncInitSlot(uint8_t *changedBrdData, Opts *optsSetSlot, uint32_t bcnFreq, uint32_t masterChanFreq, uint32_t dataFreq);
static MacRet MacLanSyncSetSlot(uint32_t bcnFreq, uint32_t brdFreq, uint32_t dataFreq);

static uint8_t MacLanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static MacRet  MacLanSyncJoinRequest(uint8_t tddIdx);
static MacRet  MacLanSyncFixedJoinRequest(void);
static uint8_t MacLanSyncJoinTimeout(MacStatusEvent *event, MacStatusInfo *info);

static uint8_t MacLanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static void    MacLanSyncMonitorInit(uint8_t firstFlag);
static void    MacLanSyncMonitorTimeoutCb(void);
static uint8_t MacLanSyncMonitorTimeout(MacStatusEvent *event, MacStatusInfo *info);

static uint8_t MacLanSyncDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacLanSyncDisassociationTimeout(MacStatusEvent *event, MacStatusInfo *info);

static MacRet  MacLanSyncSendSubPkt(uint8_t slotIdx);
static MacRet  MacLanSyncSendAck(void);
static MacRet  MacLanSyncSendDisassociation(void);
static MacRet  MacLanSyncSendWithFree(uint8_t slotIdx, uint8_t port, uint8_t *data, uint16_t len);
static uint8_t MacLanSyncSendTimeout(MacStatusEvent *event, MacStatusInfo *info);

static void MacLanInitNwkStatusInfoExtChan(void);
static void MacLanSetNextSend(void);

MacRet MacInitLanSync(void)
{
    if (gInitFlag) {
        gInitFlag = 0;
        if ((MacParamGet() == MAC_SUCCESS) && (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum > 4) &&
            (FIXED_BRD_LENGTH == ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[2])->len)) {
            MacLanSyncInitSlot(NULL, NULL, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, 0, gMacWorkInfo.nwkStatusInfo.brdInfo.freq);
            MacLanSyncMonitorInit(1);
        }
    }

    return MAC_SUCCESS;
}

MacRet MacCtrlLanSync(MacCtrlType type, void *param)
{
    switch (type) {
        case START_DISASSOCIATION: {
            if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
                sSendType                  = SEND_DISASSOCIATION;
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_SEND;
            }
            gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;

            return MAC_SUCCESS;
        }
        case START_JOIN: {
            if (((gMacInitCfg.basicCfg.freqCfg.num > 0) || (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0)) &&
                ((*(MacJoinType *)param >= NORMAL_JOIN) && (*(MacJoinType *)param <= MOBILE_JOIN))) {
                timer_disable(TIMER1);
                InitNwkStatusInfo();
                gMacWorkInfo.sendDataLen                     = 0;
                gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = ADDR_LONG;
                gMacWorkInfo.nwkStatusInfo.joinInfo.joinType = *(MacJoinType *)param;
                delay_ms(((uint32_t)SysTimer_GetLoadValue() % SEARCH_DELAY_MAX) * SEARCH_DELAY_UNIT);
                MacCtrlLanSyncScan();
                tk_printf("+NWKINFO:%d\r\n%u\r\n%u\r\n", NWK_SEARCH_BCN, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq,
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

uint8_t MacCheckStatusLanSync(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;
    Status  status;

    if (Tk86xxCheckStatus(&status)) {
        if (SCAN_CHAN_DONE == status.slotIrq) {
            GetScanChanResult();
            gInitFlag = 1;
            MacInitLanSync();
        } else if (NWK_SEARCH_BCN == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanSyncBcnProcess(event, info, &status);
        } else if (NWK_SEARCH_BRD == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanSyncBrdProcess(event, info, &status);
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanSyncJoinProcess(event, info, &status);
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanSyncMonitorProcess(event, info, &status);
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanSyncDisassociationProcess(event, info, &status);
        }
    }

    if (!ret) {
        if (NWK_SEARCH_BCN == gMacWorkInfo.nwkStatusInfo.status) {
            uint32_t searchTimeout;
            if (gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout > 0) {
                searchTimeout = gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout;
            } else if (MOBILE_JOIN == gMacWorkInfo.nwkStatusInfo.joinInfo.joinType) {
                searchTimeout = SYNC_SEARCH_TIMEOUT_MOBILE;
            } else {
                searchTimeout = SYNC_SEARCH_TIMEOUT;
            }
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > searchTimeout * 1000) {
                ret = MacLanSyncBcnTimeout(event, info);
            }
        } else if (NWK_SEARCH_BRD == gMacWorkInfo.nwkStatusInfo.status) {
            uint32_t searchTimeout;
            if (gMacWorkInfo.slotPeriodLen > 0) {
                searchTimeout = gMacWorkInfo.slotPeriodLen * 2 / 1000 + 10;
            } else if (gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout > 0) {
                searchTimeout = gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout;
            } else if (MOBILE_JOIN == gMacWorkInfo.nwkStatusInfo.joinInfo.joinType) {
                searchTimeout = SYNC_SEARCH_TIMEOUT_MOBILE;
            } else {
                searchTimeout = SYNC_SEARCH_TIMEOUT;
            }
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > searchTimeout * 1000) {
                ret = MacLanSyncBrdTimeout(event, info);
            }
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            // tddNum * slotPeriodLen + (主网关时:2 * slotPeriodLen) + 2秒 或 tddNum /2 * slotPeriodLen(取大者)
            uint32_t joinTimeout;
            if ((gMacWorkInfo.nwkStatusInfo.bcnInfo.freq == gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex]) &&
                (gMacWorkInfo.nwkStatusInfo.bcnInfo.freq == gMacWorkInfo.nwkStatusInfoExt.slaveChanlist[gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex])) {
                joinTimeout = (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum + 4) * gMacWorkInfo.slotPeriodLen;
            } else {
                joinTimeout = gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum * gMacWorkInfo.slotPeriodLen;
            }
            uint32_t acceptTimeout = (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum % 2) ? (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum + 1) : (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum);
            acceptTimeout          = (acceptTimeout * gMacWorkInfo.slotPeriodLen > 2000000) ? (acceptTimeout * gMacWorkInfo.slotPeriodLen) : 2000000;
            joinTimeout += acceptTimeout;
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > joinTimeout) {
                ret = MacLanSyncJoinTimeout(event, info);
            }
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            if (sMonitorTimeoutFlag) {
                ret = MacLanSyncMonitorTimeout(event, info);
            } else if ((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) {
                uint32_t sendTimeout;
                if (gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout > 0) {
                    sendTimeout = gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout;
                } else if (gMacWorkInfo.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum * 3 / 1000 > SYNC_SEND_TIMEOUT) {
                    sendTimeout = gMacWorkInfo.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum * 3 / 1000;
                } else {
                    sendTimeout = SYNC_SEND_TIMEOUT;
                }
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > sendTimeout * 1000) {
                    ret = MacLanSyncSendTimeout(event, info);
                }
            }
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            if (TX_SEND == gMacWorkInfo.txStatus) {
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > (gMacWorkInfo.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum)) {
                    ret = MacLanSyncDisassociationTimeout(event, info);
                }
            }
        }
    }

    return ret;
}

MacRet MacSendDataLanSync(MacSendDataInfo *info)
{
    if ((NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) && (info->dstAddr > 0) && (sFreeSlotNum > 0)) {
        uint16_t slotIdx   = (sSlotIdx + 3) % sSlotNum;
        uint16_t offsetMin = (sFreeSlotIdxMap[0] < slotIdx) ? ((uint16_t)sFreeSlotIdxMap[0] + (uint16_t)sSlotNum - slotIdx) : (sFreeSlotIdxMap[0] - slotIdx);
        for (int i = 1; i < sFreeSlotNum; i++) {
            uint16_t offset = (sFreeSlotIdxMap[i] < slotIdx) ? ((uint16_t)sFreeSlotIdxMap[i] + (uint16_t)sSlotNum - slotIdx) : (sFreeSlotIdxMap[i] - slotIdx);
            if (offset < offsetMin) {
                offsetMin = offset;
            }
        }
        gMacWorkInfo.frameCnt++;

        return MacLanSyncSendWithFree((slotIdx + offsetMin) % sSlotNum, info->port, info->data, info->len);
    } else if ((NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) && ((TX_IDLE == gMacWorkInfo.txStatus) || (gMacWorkInfo.txStatus >= TX_FINISH)) &&
               (gMacWorkInfo.nwkStatusInfoExt.txLenMax > 0) && (info->len > 0) && !sTestFlag) {
        uint16_t subPktNum = (info->len % gMacWorkInfo.nwkStatusInfoExt.txLenMax) ? (info->len / gMacWorkInfo.nwkStatusInfoExt.txLenMax + 1) : info->len / gMacWorkInfo.nwkStatusInfoExt.txLenMax;
        if (subPktNum <= 15) {
            memcpy(gMacWorkInfo.sendBuf, info->data, info->len);
            gMacWorkInfo.sendDataLen     = info->len;
            gMacWorkInfo.sendAckReq      = info->ackReq;
            gMacWorkInfo.sendPort        = info->port;
            gMacWorkInfo.sendSubPkt.num  = subPktNum;
            gMacWorkInfo.sendSubPkt.idx  = 1;
            gMacWorkInfo.sendRetrans.num = gMacInitCfg.advancedCfg.sendPolicyCfg.arqNum;
            gMacWorkInfo.sendRetrans.idx = 0;
            gMacWorkInfo.frameCnt++;
            createMic(gMacWorkInfo.sendMic, gMacWorkInfo.sendBuf, gMacWorkInfo.sendDataLen, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x00, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, gMacWorkInfo.frameCnt);
            if ((gMacWorkInfo.sendSubPkt.num > 1) || (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum > 1)) {
                sSendType                  = SEND_DATA;
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_SEND;

                return MAC_SUCCESS;
            } else if (MacLanSyncSendSubPkt(gMacWorkInfo.realUpIdx) == MAC_SUCCESS) {
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_SEND;

                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        } else {
            return MAC_FAILED;
        }
    } else if ((MOBILE_JOIN == gMacWorkInfo.nwkStatusInfo.joinInfo.joinType) &&
               (gMacWorkInfo.nwkStatusInfo.status < NWK_ACTIVE_LEAVE) &&
               ((gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId > 0) || (gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr > 0))) {
        memcpy(gMacWorkInfo.sendBuf, info->data, info->len);
        gMacWorkInfo.sendDataLen     = info->len;
        gMacWorkInfo.sendAckReq      = 0;
        gMacWorkInfo.sendPort        = info->port;
        gMacWorkInfo.sendSubPkt.num  = 1;
        gMacWorkInfo.sendSubPkt.idx  = 1;
        gMacWorkInfo.sendRetrans.num = 0;
        gMacWorkInfo.sendRetrans.idx = 0;
        gMacWorkInfo.frameCnt++;

        return MAC_FAILED;
    } else {
        return MAC_FAILED;
    }
}

MacRet MacRcvDataLanSync(MacRcvDataInfo *info)
{
    if (info != NULL) {
        if (gMacWorkInfo.rcvFinish) {
            info->srcAddr = gMacWorkInfo.rcvDataInfo.srcAddr;
            info->dstAddr = gMacWorkInfo.rcvDataInfo.dstAddr;
            info->rssi    = gMacWorkInfo.rcvDataInfo.rssi;
            info->snr     = gMacWorkInfo.rcvDataInfo.snr;
            info->port    = gMacWorkInfo.rcvDataInfo.port;
            info->len     = gMacWorkInfo.rcvDataInfo.len;
            memcpy(info->data, gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len);
            gMacWorkInfo.rcvDataInfo.len = 0;
            gMacWorkInfo.rcvFinish       = 0;
            if (gMacWorkInfo.rcvExtBrdFinish) {
                gMacWorkInfo.rcvExtBrdDataInfo.len = 0;
                gMacWorkInfo.rcvExtBrdFinish       = 0;
            }

            return MAC_SUCCESS;
        } else if (gMacWorkInfo.rcvExtBrdFinish) {
            info->srcAddr = gMacWorkInfo.rcvExtBrdDataInfo.srcAddr;
            info->dstAddr = gMacWorkInfo.rcvExtBrdDataInfo.dstAddr;
            info->rssi    = gMacWorkInfo.rcvExtBrdDataInfo.rssi;
            info->snr     = gMacWorkInfo.rcvExtBrdDataInfo.snr;
            info->port    = gMacWorkInfo.rcvExtBrdDataInfo.port;
            info->len     = gMacWorkInfo.rcvExtBrdDataInfo.len;
            memcpy(info->data, gMacWorkInfo.rcvExtBrdBuf, gMacWorkInfo.rcvExtBrdDataInfo.len);
            gMacWorkInfo.rcvExtBrdDataInfo.len = 0;
            gMacWorkInfo.rcvExtBrdFinish       = 0;
            if (gMacWorkInfo.rcvFinish) {
                gMacWorkInfo.rcvDataInfo.len = 0;
                gMacWorkInfo.rcvFinish       = 0;
            }

            return MAC_SUCCESS;
        } else {
            return MAC_FAILED;
        }
    } else {
        return MAC_FAILED;
    }
}

void MacRestartLanSync(void)
{
    if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
        MacLanSyncInitSlot(NULL, NULL, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, 0, gMacWorkInfo.nwkStatusInfo.brdInfo.freq);
    }
}

static void MacCtrlLanSyncScan(void)
{
    MacLanInitNwkStatusInfoExtChan();
    tk_printf("+RESET_JOIN\r\n");
    if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
        memset(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag));
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq         = gMacInitCfg.basicCfg.freqSlot.freqs[0];
        gMacWorkInfo.nwkStatusInfoExt.masterChanlist[0] = gMacInitCfg.basicCfg.freqSlot.freqs[1];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq         = gMacInitCfg.basicCfg.freqSlot.freqs[2];

        MacLanSyncBcnSearch(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacInitCfg.basicCfg.freqSlot.freqs[1]);
    } else {
        memset(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, 1, gMacInitCfg.basicCfg.freqCfg.num);
        if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) > gMacInitCfg.basicCfg.freqCfg.num) {
            memset(&gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacInitCfg.basicCfg.freqCfg.num], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) - gMacInitCfg.basicCfg.freqCfg.num);
        }
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex                                                        = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, gMacInitCfg.basicCfg.freqCfg.num, gMacInitCfg.basicCfg.deviceEUI[0]);
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq                                                                       = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq                                                                       = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex];
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex] = 0;

        MacLanSyncBcnSearch(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq);
    }
}

static void MacLanSyncBcnSearch(uint32_t bcnFreq, uint32_t masterChanFreq)
{
    InitCfg initCfg = {
        SYNC, 0, 4, IRQ_LAST_SLOT, {0, 0},
            1
    };
    SlotCfg slotCfg[4];
    for (int i = 0; i < 4; i++) {
        slotCfg[i].slotType  = (i == 0) ? SLOT_BCN : SLOT_DATA;
        slotCfg[i].slotState = (i != 2) ? SLOT_RX : SLOT_IDLE;
        slotCfg[i].freq      = (i == 0) ? bcnFreq : masterChanFreq;
        slotCfg[i].txPower   = gMacInitCfg.basicCfg.txPower;
        slotCfg[i].rateMode  = gMacInitCfg.basicCfg.rateMode[0];
        if (i == 0) {
            slotCfg[i].byteLen = 0;
            slotCfg[i].timeLen = 0;
        } else if (i == 1) {
            slotCfg[i].byteLen = FIXED_BRD_LENGTH;
            slotCfg[i].timeLen = 0;
        } else if (i == 2) {
            slotCfg[i].byteLen = 0;
            slotCfg[i].timeLen = FIXED_IDLE_LENGTH;
        } else {
            slotCfg[i].byteLen = 1;
            slotCfg[i].timeLen = 0;
        }
        slotCfg[i].bcnId = 0;
    }
    slotCfg[0].bcnId = slotCfg[0].bcnId ? slotCfg[0].bcnId : (slotCfg[0].freq / 1000000 % 17);
    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, 4, slotCfg) == API_SUCCESS)) {
        Tk86xxOpenRadio();
    }
}

static uint8_t MacLanSyncBcnProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq) &&
        (FIXED_BRD_LENGTH == Tk86xxRcvData(sRcvFixedBrdBuf, sizeof(sRcvFixedBrdBuf), NULL)) &&
        (*(uint16_t *)sRcvFixedBrdBuf > 0) && (*(uint16_t *)sRcvFixedBrdBuf <= MAX_DATA_LENGTH)) {
        SignalQuality bcnQuality, dataQuality;
        gMacWorkInfo.nwkStatusInfoExt.changedBrdLen = *(uint16_t *)sRcvFixedBrdBuf;
        Tk86xxGetSignalQuality(&bcnQuality, &dataQuality);
        if (sOptimalJoinFlag || ((dataQuality.rssi >= gMacInitCfg.advancedCfg.joinThr.rssiThr) && (dataQuality.snr >= gMacInitCfg.advancedCfg.joinThr.snrThr))) {
            if (!sOptimalJoinFlag) {
                tk_printf("+QUALITY_JOIN:%d,%d\r\n", dataQuality.rssi, dataQuality.snr);
            }
            if (MacLanSyncBrdSet(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq) == MAC_SUCCESS) {
                gMacWorkInfo.nwkStatusInfo.status              = NWK_SEARCH_BRD;
                gMacWorkInfo.slotPeriodLen                     = 0;
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;

                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                ret    = 1;
            }
        } else {
            tk_printf("+NWKINFO:%d\r\n%u,%d,%d\r\n%u,%d,%d\r\n\r\n", NWK_SEARCH_BRD, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq,
                      bcnQuality.snr, bcnQuality.rssi, gMacWorkInfo.nwkStatusInfo.brdInfo.freq, dataQuality.rssi, dataQuality.snr);
            gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex].rssi = dataQuality.rssi;
            gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex].snr  = dataQuality.snr;
            gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick                                                                       = 0;
        }
    }

    return ret;
}

static uint8_t MacLanSyncBcnTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    int randIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, gMacInitCfg.basicCfg.freqCfg.num, gMacInitCfg.basicCfg.deviceEUI[0]);

    if ((randIndex < 0) && !sOptimalJoinFlag) {
        SearchSignal optimalSignal = {RSSI_INIT, SNR_INIT};
        for (int i = 0; i < gMacInitCfg.basicCfg.freqCfg.num; i++) {
            if ((gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].snr > optimalSignal.snr) ||
                ((gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].snr == optimalSignal.snr) &&
                 (gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].rssi > optimalSignal.rssi))) {
                optimalSignal.snr  = gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].snr;
                optimalSignal.rssi = gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].rssi;
                randIndex          = i;
            }
        }
        if (randIndex >= 0) {
            tk_printf("+OPTIMAL_JOIN:%d,%d\r\n", optimalSignal.rssi, optimalSignal.snr);
        }
        sOptimalJoinFlag = 1;
    }
    if (randIndex >= 0) {
        MacLanInitNwkStatusInfoExtChan();
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex           = randIndex;
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq                          = gMacInitCfg.basicCfg.freqCfg.list[randIndex];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq                          = gMacInitCfg.basicCfg.freqCfg.list[randIndex];
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[randIndex] = 0;
        MacLanSyncBcnSearch(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq);
    } else {
        Tk86xxCloseRadio();
        gMacWorkInfo.nwkStatusInfo.status = NWK_FAILED;

        if ((NORMAL_JOIN == gMacWorkInfo.nwkStatusInfo.joinInfo.joinType) ||
            (MOBILE_JOIN == gMacWorkInfo.nwkStatusInfo.joinInfo.joinType)) {
            MacCtrlLanSyncScan();
        }
    }

    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
    *event = NWK_EVENT;

    return 1;
}

static MacRet MacLanSyncBrdSet(uint32_t freq)
{
    SlotCfg slotCfg = {SLOT_DATA, SLOT_RX, freq, gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateMode[0],
                       gMacWorkInfo.nwkStatusInfoExt.changedBrdLen, 0, 0};

    if (Tk86xxSetSlot(3, 1, &slotCfg) == API_SUCCESS) {

        return MAC_SUCCESS;
    } else {
        tk_printf("SET_SLOT_ERROR1\r\n");

        return MAC_FAILED;
    }
}

static uint8_t MacLanSyncBrdProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality bcnQuality, brdQuality;

    if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (FIXED_BRD_LENGTH == Tk86xxRcvData(sRcvFixedBrdBuf, sizeof(sRcvFixedBrdBuf), NULL)) {
            uint8_t tddNum = (sRcvFixedBrdBuf[14] >> 4) + (sRcvFixedBrdBuf[27] & 0xF0);
            uint8_t tddIdx = (sRcvFixedBrdBuf[40] >> 4) + (sRcvFixedBrdBuf[53] & 0xF0);
            if (0 == tddNum) {
                tddNum = 1;
            }
            if ((tddNum <= TDD_NUM_MAX) && (tddIdx < tddNum)) {
                gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = tddNum;
            } else {
                memset(sRcvFixedBrdBuf, 0, sizeof(sRcvFixedBrdBuf));
            }
        } else {
            memset(sRcvFixedBrdBuf, 0, sizeof(sRcvFixedBrdBuf));
        }
    } else if ((CHANGED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        uint16_t changedBrdDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL);
        if ((changedBrdDataLen > 0) && (changedBrdDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacPkt macPkt = {0};
            if (MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, changedBrdDataLen) == MAC_SUCCESS) {
                Opts optsSetSlot        = {0};
                Opts optsMasterChanfreq = {0};
                Opts optsSlaveChanfreq  = {0};
                sJoinFlag               = 0;

                for (int i = 0; i < macPkt.frameHeader.frameCtrl.fOptsNum; i++) {
                    if (OPTS_SET_SLOT == macPkt.frameHeader.opts[i].ctrl.type) {
                        memcpy(&optsSetSlot, &macPkt.frameHeader.opts[i], sizeof(Opts));
                    } else if (OPTS_MASTER_CHAN_FREQ == macPkt.frameHeader.opts[i].ctrl.type) {
                        memcpy(&optsMasterChanfreq, &macPkt.frameHeader.opts[i], sizeof(Opts));
                    } else if (OPTS_SLAVE_CHAN_FREQ == macPkt.frameHeader.opts[i].ctrl.type) {
                        memcpy(&optsSlaveChanfreq, &macPkt.frameHeader.opts[i], sizeof(Opts));
                    }
                }

                if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
                    MacLanSyncInitSlot(gMacWorkInfo.rcvSubBuf, &optsSetSlot, gMacInitCfg.basicCfg.freqSlot.freqs[0], gMacInitCfg.basicCfg.freqSlot.freqs[1], gMacInitCfg.basicCfg.freqSlot.freqs[2]);
                    memcpy(gMacWorkInfo.nwkStatusInfoExt.searchSetSlot, &gMacWorkInfo.rcvSubBuf[optsSetSlot.valueOffset], optsSetSlot.ctrl.len);
                    gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = optsSetSlot.ctrl.len / 2;
                    Tk86xxGetSignalQuality(&bcnQuality, &brdQuality);
                    SetSignalQuality(&bcnQuality, &brdQuality, NULL);
                    gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                    gMacWorkInfo.nwkStatusInfoExt.deviceNonce      = SysTimer_GetLoadValue();
                    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                    sJoinFlag                                      = 1;

                    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                    *event = NWK_EVENT;
                    ret    = 1;
                } else {
                    if (0 == gMacWorkInfo.nwkStatusInfoExt.masterChanNum) { // 主网关广播
                        if ((optsSetSlot.ctrl.len > 0) && (optsMasterChanfreq.ctrl.len > 0) && (optsSlaveChanfreq.ctrl.len > 0)) {
                            MacLanSyncInitSlot(gMacWorkInfo.rcvSubBuf, &optsSetSlot, *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsMasterChanfreq.valueOffset], *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsMasterChanfreq.valueOffset], *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsMasterChanfreq.valueOffset]);
                            memcpy(gMacWorkInfo.nwkStatusInfoExt.searchSetSlot, &gMacWorkInfo.rcvSubBuf[optsSetSlot.valueOffset], optsSetSlot.ctrl.len);
                            gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum      = optsSetSlot.ctrl.len / 2;
                            gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex = 0;
                            for (int i = 0; ((i < optsMasterChanfreq.ctrl.len) && (i < sizeof(gMacWorkInfo.nwkStatusInfoExt.masterChanlist))); i += 4) {
                                gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.masterChanNum] = *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsMasterChanfreq.valueOffset + i];
                                gMacWorkInfo.nwkStatusInfoExt.masterChanNum++;
                            }
                            gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag[0] = 0;
                            memset(&gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag[1], 1, gMacWorkInfo.nwkStatusInfoExt.masterChanNum);
                            if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag) > gMacWorkInfo.nwkStatusInfoExt.masterChanNum) {
                                memset(&gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag[gMacWorkInfo.nwkStatusInfoExt.masterChanNum], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag) - gMacWorkInfo.nwkStatusInfoExt.masterChanNum);
                            }

                            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex = 0;
                            for (int i = 0; ((i < optsSlaveChanfreq.ctrl.len) && (i < sizeof(gMacWorkInfo.nwkStatusInfoExt.slaveChanlist))); i += 4) {
                                gMacWorkInfo.nwkStatusInfoExt.slaveChanlist[gMacWorkInfo.nwkStatusInfoExt.slaveChanNum] = *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsSlaveChanfreq.valueOffset + i];
                                gMacWorkInfo.nwkStatusInfoExt.slaveChanNum++;
                            }
                            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[0] = 0;
                            memset(&gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[1], 1, gMacWorkInfo.nwkStatusInfoExt.slaveChanNum);
                            if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag) > gMacWorkInfo.nwkStatusInfoExt.slaveChanNum) {
                                memset(&gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[gMacWorkInfo.nwkStatusInfoExt.slaveChanNum], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag) - gMacWorkInfo.nwkStatusInfoExt.slaveChanNum);
                            }
                        }
                    } else if (0 == gMacWorkInfo.nwkStatusInfoExt.slaveChanNum) { // 主通道广播
                        if (optsSlaveChanfreq.ctrl.len > 0) {
                            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex = 0;
                            for (int i = 0; ((i < optsSlaveChanfreq.ctrl.len) && (i < sizeof(gMacWorkInfo.nwkStatusInfoExt.slaveChanlist))); i += 4) {
                                gMacWorkInfo.nwkStatusInfoExt.slaveChanlist[gMacWorkInfo.nwkStatusInfoExt.slaveChanNum] = *(uint32_t *)&gMacWorkInfo.rcvSubBuf[optsSlaveChanfreq.valueOffset + i];
                                gMacWorkInfo.nwkStatusInfoExt.slaveChanNum++;
                            }
                            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[0] = 0;
                            memset(&gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[1], 1, gMacWorkInfo.nwkStatusInfoExt.slaveChanNum);
                            if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag) > gMacWorkInfo.nwkStatusInfoExt.slaveChanNum) {
                                memset(&gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[gMacWorkInfo.nwkStatusInfoExt.slaveChanNum], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag) - gMacWorkInfo.nwkStatusInfoExt.slaveChanNum);
                            }
                        }
                    } else { // 从通道广播
                    }

                    for (int i = 0; i < 4; i++) {
                        uint8_t freeFlag = 0;
                        for (int j = 0; j < 13; j++) {
                            if (((j < 12) && (sRcvFixedBrdBuf[2 + 13 * i + j] != 0)) ||
                                ((12 == j) && ((sRcvFixedBrdBuf[2 + 13 * i + j] & 0x0F) != 0))) {
                                freeFlag = 1;
                                break;
                            }
                        }
                        if (freeFlag) {
                            if (i == gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex) {
                                Tk86xxGetSignalQuality(&bcnQuality, &brdQuality);
                                SetSignalQuality(&bcnQuality, &brdQuality, NULL);
                                gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                                gMacWorkInfo.nwkStatusInfoExt.deviceNonce      = SysTimer_GetLoadValue();
                                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                                sJoinFlag                                      = 1;

                                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                                *event = NWK_EVENT;
                                ret    = 1;
                            }
                        } else {
                            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[i] = 0;
                            if (i == gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex) {
                                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    return ret;
}

static uint8_t MacLanSyncBrdTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;

    if (0 == gMacWorkInfo.nwkStatusInfoExt.masterChanNum) { // 主网关广播
        ret = MacLanSyncBcnTimeout(event, info);
    } else if (0 == gMacWorkInfo.nwkStatusInfoExt.slaveChanNum) { // 主通道广播
        int randIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag, gMacWorkInfo.nwkStatusInfoExt.masterChanNum, gMacInitCfg.basicCfg.deviceEUI[0]);
        if (randIndex >= 0) {
            gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex           = randIndex;
            gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag[randIndex] = 0;
            if (MacLanSyncSetSlot(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex], gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex]) == MAC_SUCCESS) {
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.nwkStatusInfo.brdInfo.freq        = gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex];

                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                ret    = 1;
            } else {
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
            }
        } else {
            ret = MacLanSyncBcnTimeout(event, info);
        }
    } else { // 从通道广播
        int randIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag, gMacWorkInfo.nwkStatusInfoExt.slaveChanNum, gMacInitCfg.basicCfg.deviceEUI[0]);
        if ((randIndex >= 0) && !gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) { // 一个网关只搜索一个通道
            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex           = randIndex;
            gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanFlag[randIndex] = 0;
            if (MacLanSyncSetSlot(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex], gMacWorkInfo.nwkStatusInfoExt.slaveChanlist[gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex]) == MAC_SUCCESS) {
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.nwkStatusInfo.brdInfo.freq        = gMacWorkInfo.nwkStatusInfoExt.slaveChanlist[gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex];

                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                ret    = 1;
            } else {
                gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
            }
        } else {
            gMacWorkInfo.nwkStatusInfoExt.slaveChanNum = 0;
            randIndex                                  = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag, gMacWorkInfo.nwkStatusInfoExt.masterChanNum, gMacInitCfg.basicCfg.deviceEUI[0]);
            if (randIndex >= 0) {
                gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex           = randIndex;
                gMacWorkInfo.nwkStatusInfoExt.searchMasterChanFlag[randIndex] = 0;
                if (MacLanSyncSetSlot(gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex], gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex]) == MAC_SUCCESS) {
                    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
                    gMacWorkInfo.nwkStatusInfo.brdInfo.freq        = gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex];

                    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                    *event = NWK_EVENT;
                    ret    = 1;
                } else {
                    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
                }
            } else {
                ret = MacLanSyncBcnTimeout(event, info);
            }
        }
    }

    return ret;
}

static MacRet MacLanSyncInitSlot(uint8_t *changedBrdData, Opts *optsSetSlot, uint32_t bcnFreq, uint32_t masterChanFreq, uint32_t dataFreq)
{
    InitCfg initCfg = {
        .deviceMode    = SYNC,
        .slotPeriodNum = 0,
        .irqMask       = IRQ_LAST_SLOT,
        .irqCb         = {0, 0},
        .addtlFuncMask = 1,
    };
    if (optsSetSlot == NULL) {
        initCfg.slotNum = gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum;
    } else {
        initCfg.slotNum = optsSetSlot->ctrl.len / 2;
    }
    if (Tk86xxInit(&initCfg) != API_SUCCESS) {
        tk_printf("INIT_SLOT_ERROR\r\n");

        return MAC_FAILED;
    }

    sSlotNum                                    = initCfg.slotNum;
    gMacWorkInfo.nwkStatusInfo.joinInfo.upNum   = 0;
    gMacWorkInfo.nwkStatusInfo.joinInfo.downNum = 0;
    gMacWorkInfo.nwkStatusInfo.joinInfo.brdNum  = 0;
    sFreeSlotNum                                = 0;
    memset(gMacWorkInfo.upIdxMap, 0, sizeof(gMacWorkInfo.upIdxMap));
    memset(gMacWorkInfo.downIdxMap, 0, sizeof(gMacWorkInfo.downIdxMap));
    memset(sFreeSlotIdxMap, 0, sizeof(sFreeSlotIdxMap));
    if (optsSetSlot == NULL) {
        if ((initCfg.slotNum > 3) && (OPTS_BRD_DATA == ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[3 * 2])->type)) {
            gFreeSlot = 1;
        } else {
            gFreeSlot = 0;
        }
    } else {
        if ((initCfg.slotNum > 3) && (OPTS_BRD_DATA == ((OptsSetSlotValue *)&changedBrdData[optsSetSlot->valueOffset + 3 * 2])->type)) {
            gFreeSlot = 1;
        } else {
            gFreeSlot = 0;
        }
    }
    SlotCfg slotCfg[SET_SLOT_MAX];
    int     turn = (initCfg.slotNum % SET_SLOT_MAX == 0) ? (initCfg.slotNum / SET_SLOT_MAX) : (initCfg.slotNum / SET_SLOT_MAX + 1);
    for (int i = 0; i < turn; i++) {
        int slotNum = (initCfg.slotNum >= (i + 1) * SET_SLOT_MAX) ? SET_SLOT_MAX : (initCfg.slotNum - i * SET_SLOT_MAX);
        for (int j = 0; j < slotNum; j++) {
            int              index = i * SET_SLOT_MAX + j;
            OptsSetSlotValue optsSetSlotValue;

            if (optsSetSlot == NULL) {
                optsSetSlotValue = *(OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[index * 2];
                MacLanSyncInitSlotCfg(index, &optsSetSlotValue, &slotCfg[j], bcnFreq, gMacWorkInfo.nwkStatusInfoExt.masterChanlist[gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex], dataFreq);
            } else {
                optsSetSlotValue = *(OptsSetSlotValue *)&changedBrdData[optsSetSlot->valueOffset + index * 2];
                MacLanSyncInitSlotCfg(index, &optsSetSlotValue, &slotCfg[j], bcnFreq, masterChanFreq, dataFreq);
            }
            if (OPTS_TX_DATA == optsSetSlotValue.type) {
                if (gFreeSlot && (optsSetSlotValue.len / 512)) {
                    if (sFreeSlotNum < sizeof(sFreeSlotIdxMap)) {
                        sFreeSlotIdxMap[sFreeSlotNum] = index;
                        sFreeSlotNum++;
                    }
                } else {
                    if (gMacWorkInfo.nwkStatusInfo.joinInfo.upNum < sizeof(gMacWorkInfo.upIdxMap)) {
                        gMacWorkInfo.upIdxMap[gMacWorkInfo.nwkStatusInfo.joinInfo.upNum] = index;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.upNum++;
                    }
                }
            } else if ((OPTS_RX_DATA == optsSetSlotValue.type) && (index > CHANGED_BRD_SLOT_INDEX)) {
                if (gFreeSlot && (optsSetSlotValue.len / 512)) {
                    gMacWorkInfo.downIdxMap[index] = UP_NUM_MAX * 2;
                } else {
                    gMacWorkInfo.downIdxMap[index] = gMacWorkInfo.nwkStatusInfo.joinInfo.downNum;
                    gMacWorkInfo.nwkStatusInfo.joinInfo.downNum++;
                }
            } else if ((OPTS_BRD_DATA == optsSetSlotValue.type) && (index > CHANGED_BRD_SLOT_INDEX)) {
                gMacWorkInfo.downIdxMap[index] = gMacWorkInfo.nwkStatusInfo.joinInfo.brdNum + UP_NUM_MAX;
                gMacWorkInfo.nwkStatusInfo.joinInfo.brdNum++;
            }
        }
        if (0 == i) {
            slotCfg[0].bcnId = slotCfg[0].bcnId ? slotCfg[0].bcnId : (slotCfg[0].freq / 1000000 % 17);
        }
        if (Tk86xxSetSlot(i * SET_SLOT_MAX, slotNum, slotCfg) != API_SUCCESS) {
            tk_printf("SET_SLOT_ERROR2\r\n");

            return MAC_FAILED;
        }
    }
    Tk86xxOpenRadio();

    ChipInfo info;
    Tk86xxGetChipInfo(&info);
    gMacWorkInfo.slotPeriodLen = info.slotPeriodLen;

    return MAC_SUCCESS;
}

static MacRet MacLanSyncSetSlot(uint32_t bcnFreq, uint32_t brdFreq, uint32_t dataFreq)
{
    SlotCfg slotCfg[SET_SLOT_MAX];
    int     turn = (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum % SET_SLOT_MAX == 0) ? (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum / SET_SLOT_MAX) : (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum / SET_SLOT_MAX + 1);
    for (int i = 0; i < turn; i++) {
        int slotNum = (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum >= (i + 1) * SET_SLOT_MAX) ? SET_SLOT_MAX : (gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum - i * SET_SLOT_MAX);
        for (int j = 0; j < slotNum; j++) {
            int index = i * SET_SLOT_MAX + j;

            MacLanSyncInitSlotCfg(index, (OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[index * 2], &slotCfg[j], bcnFreq, brdFreq, dataFreq);
        }
        if (0 == i) {
            if (Tk86xxSetSlot(i * SET_SLOT_MAX + 1, slotNum - 1, &slotCfg[1]) != API_SUCCESS) {
                tk_printf("SET_SLOT_ERROR3\r\n");

                return MAC_FAILED;
            }
        } else {
            if (Tk86xxSetSlot(i * SET_SLOT_MAX, slotNum, slotCfg) != API_SUCCESS) {
                tk_printf("SET_SLOT_ERROR4\r\n");

                return MAC_FAILED;
            }
        }
    }

    return MAC_SUCCESS;
}

static void MacLanSyncInitSlotCfg(int index, OptsSetSlotValue *optsSetSlotValue, SlotCfg *slotCfg, uint32_t bcnFreq, uint32_t brdFreq, uint32_t dataFreq)
{
    slotCfg->slotType = (optsSetSlotValue->type <= OPTS_RX_BCN) ? SLOT_BCN : SLOT_DATA;
    if ((OPTS_TX_BCN == optsSetSlotValue->type) || (OPTS_TX_DATA == optsSetSlotValue->type) ||
        (OPTS_DATA_IDLE == optsSetSlotValue->type)) {
        slotCfg->slotState = SLOT_TX;
    } else if ((OPTS_RX_BCN == optsSetSlotValue->type) || (OPTS_RX_DATA == optsSetSlotValue->type) || (OPTS_BRD_DATA == optsSetSlotValue->type)) {
        slotCfg->slotState = SLOT_RX;
    } else {
        slotCfg->slotState = SLOT_IDLE;
    }
    if (SLOT_BCN == slotCfg->slotType) {
        slotCfg->freq = bcnFreq;
    } else if ((index <= CHANGED_BRD_SLOT_INDEX) || (OPTS_BRD_DATA == optsSetSlotValue->type)) {
        slotCfg->freq = brdFreq;
    } else {
        slotCfg->freq = dataFreq;
    }
    slotCfg->txPower = gMacInitCfg.basicCfg.txPower;
    if (optsSetSlotValue->rate <= OPTS_RATE_MODE_11) {
        slotCfg->rateMode = RATE_MODE_6 + optsSetSlotValue->rate;
    } else if (OPTS_RATE_MODE_18 == optsSetSlotValue->rate) {
        slotCfg->rateMode = RATE_MODE_18;
    } else {
        slotCfg->rateMode = RATE_MODE_24;
    }
    if (optsSetSlotValue->type <= OPTS_RX_BCN) {
        slotCfg->byteLen = 0;
        slotCfg->timeLen = 0;
    } else if (optsSetSlotValue->type <= OPTS_RX_DATA) {
        slotCfg->byteLen = (gFreeSlot && (index > CHANGED_BRD_SLOT_INDEX)) ? (optsSetSlotValue->len % 512) : optsSetSlotValue->len;
        slotCfg->timeLen = 0;
    } else if (optsSetSlotValue->type >= OPTS_DATA_IDLE) {
        slotCfg->byteLen = optsSetSlotValue->len;
        slotCfg->timeLen = 0;
    } else {
        slotCfg->byteLen = 0;
        if (OPTS_BCN_IDLE == optsSetSlotValue->type) {
            if (OPTS_RATE_MODE_6 == optsSetSlotValue->rate) {
                slotCfg->timeLen = BCN_LENGTH_6;
            } else if (OPTS_RATE_MODE_7 == optsSetSlotValue->rate) {
                slotCfg->timeLen = BCN_LENGTH_7;
            } else if (OPTS_RATE_MODE_8 == optsSetSlotValue->rate) {
                slotCfg->timeLen = BCN_LENGTH_8;
            } else if (OPTS_RATE_MODE_9 == optsSetSlotValue->rate) {
                slotCfg->timeLen = BCN_LENGTH_9;
            } else {
                slotCfg->timeLen = BCN_LENGTH_10;
            }
        } else {
            slotCfg->timeLen = (uint32_t)optsSetSlotValue->len * 1000;
        }
    }
    slotCfg->bcnId = 0;
}

static uint8_t MacLanSyncJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality bcnQuality, dataQuality;

    if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (FIXED_BRD_LENGTH == Tk86xxRcvData(sRcvFixedBrdBuf, sizeof(sRcvFixedBrdBuf), &dataQuality)) {
            uint8_t tddNum = (sRcvFixedBrdBuf[14] >> 4) + (sRcvFixedBrdBuf[27] & 0xF0);
            uint8_t tddIdx = (sRcvFixedBrdBuf[40] >> 4) + (sRcvFixedBrdBuf[53] & 0xF0);
            if (0 == tddNum) {
                tddNum = 1;
            }
            if ((tddNum <= TDD_NUM_MAX) && (tddIdx < tddNum)) {
                gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum = tddNum;
                sCurrentTddIdx                             = tddIdx;
                if (gPrintMask) {
                    tk_printf("RX_TDD:%d,%d,%d,%d\r\n", sCurrentTddIdx + 1, dataQuality.rssi, dataQuality.snr, dataQuality.cfo);
                }
                if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
                    if ((gMacInitCfg.basicCfg.freqSlot.slotIdx >= tddIdx * gMacWorkInfo.nwkStatusInfo.joinInfo.upNum) &&
                        (gMacInitCfg.basicCfg.freqSlot.slotIdx < (tddIdx + 1) * gMacWorkInfo.nwkStatusInfo.joinInfo.upNum)) {
                        MacLanSyncFixedJoinRequest();
                    }
                } else {
                    if (sJoinFlag) {
                        if (MacLanSyncJoinRequest(tddIdx) == MAC_SUCCESS) {
                            sJoinFlag = 0;
                        }
                    } else if (tddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx) {
                        MacLanSyncFixedJoinRequest();
                    }
                }
            } else {
                memset(sRcvFixedBrdBuf, 0, sizeof(sRcvFixedBrdBuf));
            }
        } else {
            memset(sRcvFixedBrdBuf, 0, sizeof(sRcvFixedBrdBuf));
        }
    } else if ((status->slotIdx > CHANGED_BRD_SLOT_INDEX) && (RX_DONE == status->slotIrq)) {
        uint16_t joinAcceptDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL);
        if ((joinAcceptDataLen > 0) && (joinAcceptDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacHeader macHeader;
            if ((MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, joinAcceptDataLen) == MAC_SUCCESS) && (JOIN_ACCEPT == macHeader.part1.frameType)) {
                JoinAcceptPayload payload = {0};
                if ((MacDecodeJoinPayload(&payload, &gMacWorkInfo.rcvSubBuf[sizeof(MacHeader)], joinAcceptDataLen - sizeof(MacHeader)) == MAC_SUCCESS) &&
                    (memcmp(payload.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0)) {
                    if (!payload.result.status && (payload.result.resNum >= 1)) {
                        uint8_t  wORCfgFlag = 0;
                        uint16_t macUseLen  = 3 + 8 + 1; // MHDR + FHDR + FPort
                        uint16_t upSlotLen  = ((OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[gMacWorkInfo.realUpIdx * 2])->len;

                        Tk86xxGetSignalQuality(&bcnQuality, &dataQuality);
                        SetSignalQuality(&bcnQuality, NULL, &dataQuality);
                        gMacWorkInfo.nwkStatusInfo.status            = NWK_SUCCESS;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = payload.result.addrMode;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId    = payload.nwkId;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr  = payload.nwkAddr;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx  = payload.downIdx[0];
                        gMacWorkInfo.realDownIdx                     = status->slotIdx;
                        gMacWorkInfo.txStatus                        = TX_IDLE;
                        gMacWorkInfo.rcvDataInfo.len                 = 0;
                        gMacWorkInfo.rcvSubPkt.num                   = 0;
                        gMacWorkInfo.rcvSubPkt.idx                   = 0;
                        gMacWorkInfo.rcvFinish                       = 0;
                        gMacWorkInfo.rcvExtBrdDataInfo.len           = 0;
                        gMacWorkInfo.rcvExtBrdSubPkt.num             = 0;
                        gMacWorkInfo.rcvExtBrdSubPkt.idx             = 0;
                        gMacWorkInfo.rcvExtBrdFinish                 = 0;
                        sSendType                                    = SEND_IDLE;
                        sLastAddrMode                                = payload.result.addrMode;
                        sLastJoinAddr                                = (uint32_t)payload.nwkAddr + (((uint32_t)payload.nwkId) << 16);
                        memcpy(gMacWorkInfo.nwkStatusInfo.joinInfo.gatewayId, payload.gatewayId, sizeof(payload.gatewayId));
                        if ((payload.wORCfg.period > 0) && (payload.wORCfg.mode <= 3) &&
                            (payload.wORCfg.freq >= FREQ_MIN) && (payload.wORCfg.freq <= FREQ_MAX)) {
                            wORCfgFlag = 1;
                            memcpy(&gMacInitCfg.advancedCfg.sleepCfg.wORCfg, &payload.wORCfg, sizeof(payload.wORCfg));
                            gMacInitCfg.advancedCfg.sleepCfg.wORCfg.mode++;
                            memcpy(&gMacWorkInfo.nwkStatusInfo.wORCfg, &gMacInitCfg.advancedCfg.sleepCfg.wORCfg, sizeof(gMacInitCfg.advancedCfg.sleepCfg.wORCfg));
                            if (MAC_WAKEUP_GPIO == gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc) {
                                gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_GPIO_WIRELESS;
                            } else if ((MAC_WAKEUP_TIMER == gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc) &&
                                       (gMacInitCfg.advancedCfg.sleepCfg.timerSrcCfg.timer > 100)) {
                                gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_TIMER_WIRELESS;
                            } else if (MAC_WAKEUP_GPIO_TIMER == gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc) {
                                gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_GPIO_TIMER_WIRELESS;
                            } else {
                                gMacInitCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_WIRELESS;
                            }
                        } else {
                            if (payload.wORCfg.period > 0) {
                                tk_printf("+WORCFG_INVALID:mode=%u,freq=%u\r\n", payload.wORCfg.mode, payload.wORCfg.freq);
                            }
                            gMacWorkInfo.nwkStatusInfo.wORCfg.period = 0;
                        }
                        if ((MAC_MIC == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) ||
                            (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                            macUseLen += 2;
                        }
                        gMacWorkInfo.nwkStatusInfoExt.txLenMax = (upSlotLen > macUseLen) ? (upSlotLen - macUseLen) : 0;
                        createTeaNwkSkey(gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&payload.nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        createAesNwkSkey(gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, gMacInitCfg.advancedCfg.securityCfg.rootKey,
                                         payload.joinNonce, (uint8_t *)&payload.nwkId, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce);
                        Tk86xxCloseRadio();
                        if (wORCfgFlag) {
                            MacParamSet(1);
                        } else {
                            MacParamSet(0);
                        }
                        MacLanSyncInitSlot(NULL, NULL, gMacWorkInfo.nwkStatusInfo.bcnInfo.freq, 0, gMacWorkInfo.nwkStatusInfo.brdInfo.freq);
                        sSuccessFlag = 1;
                        MacLanSyncMonitorInit(1);
                    } else {
                        gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
                    }
                }
            }
        }
    } else if ((status->slotIdx > CHANGED_BRD_SLOT_INDEX) && (TX_DONE == status->slotIrq)) {
        info->txStatus = TX_JOIN;
        *event         = TX_EVENT;
        ret            = 1;
    }

    return ret;
}

static MacRet MacLanSyncJoinRequest(uint8_t tddIdx)
{
    uint64_t rand;
    int      remainNum                         = 0;
    int      remainIndex                       = 0;
    int      bitIndexMin                       = gMacWorkInfo.nwkStatusInfo.joinInfo.upNum * tddIdx;
    int      bitIndexMax                       = (gMacWorkInfo.nwkStatusInfo.joinInfo.upNum * (tddIdx + 1)) - 1;
    gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx = 0;
    gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx  = 0;

    if (gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex < 4) {
        for (int i = 0; i < 13; i++) {
            int bitNum = 8;
            if (12 == i) {
                bitNum = 4;
            }
            for (int j = 0; j < bitNum; j++) {
                int bitIndex = i * 8 + j;
                if ((bitIndex >= bitIndexMin) && (bitIndex <= bitIndexMax)) {
                    if (sRcvFixedBrdBuf[2 + 13 * gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex + i] & (1 << j)) {
                        remainNum++;
                    }
                }
            }
        }
    }

    if (remainNum > 0) {
        rand = (SysTimer_GetLoadValue() + gMacInitCfg.basicCfg.deviceEUI[0]) % remainNum + 1;
        for (int i = 0; i < 13; i++) {
            int bitNum = 8;
            if (12 == i) {
                bitNum = 4;
            }
            for (int j = 0; j < bitNum; j++) {
                int bitIndex = i * 8 + j;
                if ((bitIndex >= bitIndexMin) && (bitIndex <= bitIndexMax)) {
                    if (sRcvFixedBrdBuf[2 + 13 * gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex + i] & (1 << j)) {
                        remainIndex++;
                        if (remainIndex == rand) {
                            uint8_t             joinRequestData[32]    = {0};
                            uint16_t            joinRequestDataLen     = 0;
                            MacJoinRequestParam param                  = {gMacInitCfg.advancedCfg.securityCfg.mode, 1, gMacWorkInfo.nwkStatusInfo.joinInfo.joinType, {0}, {0}};
                            gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx = tddIdx;
                            gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx  = bitIndex;
                            gMacWorkInfo.realUpIdx                     = gMacWorkInfo.upIdxMap[bitIndex - bitIndexMin];
                            memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
                            memcpy(param.deviceNonce, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce, sizeof(param.deviceNonce));
                            MacEncodeJoin(&param, joinRequestData, &joinRequestDataLen);
                            if (Tk86xxSendData(gMacWorkInfo.realUpIdx, joinRequestData, joinRequestDataLen) == API_SUCCESS) {
                                return MAC_SUCCESS;
                            } else {
                                return MAC_FAILED;
                            }
                        }
                    }
                }
            }
        }
    }

    return MAC_FAILED;
}

static MacRet MacLanSyncFixedJoinRequest(void)
{
    uint8_t             joinRequestData[32] = {0};
    uint16_t            joinRequestDataLen  = 0;
    MacJoinRequestParam param               = {gMacInitCfg.advancedCfg.securityCfg.mode, 1, gMacWorkInfo.nwkStatusInfo.joinInfo.joinType, {0}, {0}};
    if (sJoinFlag) {
        gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx = sCurrentTddIdx;
        gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx  = gMacInitCfg.basicCfg.freqSlot.slotIdx;
        gMacWorkInfo.realUpIdx                     = gMacWorkInfo.upIdxMap[gMacInitCfg.basicCfg.freqSlot.slotIdx - (sCurrentTddIdx * gMacWorkInfo.nwkStatusInfo.joinInfo.upNum)];
    }
    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    memcpy(param.deviceNonce, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce, sizeof(param.deviceNonce));
    MacEncodeJoin(&param, joinRequestData, &joinRequestDataLen);
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, joinRequestData, joinRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint8_t MacLanSyncJoinTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    gMacWorkInfo.nwkStatusInfo.status = NWK_SEARCH_BRD;

    return MacLanSyncBrdTimeout(event, info);
}

static uint8_t MacLanSyncMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality signalQuality;
    sSlotIdx = status->slotIdx;

    if (FIXED_BRD_SLOT_INDEX == status->slotIdx) {
        uint8_t  tddNum;
        uint8_t  tddIdx;
        uint16_t changedBrdLen;
        if ((RX_DONE == status->slotIrq) && (FIXED_BRD_LENGTH == Tk86xxRcvData(sRcvFixedBrdBuf, sizeof(sRcvFixedBrdBuf), NULL))) {
            changedBrdLen = *(uint16_t *)sRcvFixedBrdBuf;
            tddNum        = (sRcvFixedBrdBuf[14] >> 4) + (sRcvFixedBrdBuf[27] & 0xF0);
            tddIdx        = (sRcvFixedBrdBuf[40] >> 4) + (sRcvFixedBrdBuf[53] & 0xF0);
            if (0 == tddNum) {
                tddNum = 1;
            }
        } else {
            changedBrdLen = (*(OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[6]).len;
            tddNum        = gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum;
            tddIdx        = (sCurrentTddIdx + 1) % tddNum;
        }
        if ((tddNum <= TDD_NUM_MAX) && (tddIdx < tddNum)) {
            sCurrentTddIdx                    = tddIdx;
            OptsSetSlotValue optsSetSlotValue = *(OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[6];
            if ((changedBrdLen == optsSetSlotValue.len) && (tddNum == gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum)) {
                MacLanSyncMonitorInit(0);
                if (sSuccessFlag) {
                    sSuccessFlag = 0;
                    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                    *event = NWK_EVENT;
                    ret    = 1;
                } else if ((sSendType != SEND_IDLE) && (tddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx)) {
                    if (((SEND_DATA == sSendType) && (MacLanSyncSendSubPkt(gMacWorkInfo.realUpIdx) != MAC_SUCCESS)) ||
                        ((SEND_ACK == sSendType) && (MacLanSyncSendAck() != MAC_SUCCESS)) ||
                        ((SEND_LOOPBACK == sSendType) && (Tk86xxSendData(gMacWorkInfo.realUpIdx, gMacWorkInfo.sendBuf, gMacWorkInfo.sendDataLen) != API_SUCCESS))) {
                        gMacWorkInfo.txStatus = TX_FAILED;
                        info->txStatus        = gMacWorkInfo.txStatus;
                        *event                = TX_EVENT;
                        ret                   = 1;
                    }
                    if (SEND_LOOPBACK == sSendType) {
                        gMacWorkInfo.sendDataLen = 0;
                    }
                    sSendType = SEND_IDLE;
                }
            } else {
                timer_disable(TIMER1);
                sMonitorTimeoutFlag = 1;
            }
        }
    } else if ((CHANGED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (sSuccessFlag) {
            sSuccessFlag = 0;
            memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
            *event = NWK_EVENT;
            ret    = 1;
        } else {
            uint16_t changedBrdDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &signalQuality);
            if ((changedBrdDataLen > 0) && (changedBrdDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
                MacPkt macPkt = {0};
                SetSignalQuality(NULL, &signalQuality, NULL);
                if (gPrintMask) {
                    tk_printf("RX_TDD:%d,%d,%d,%d\r\n", sCurrentTddIdx + 1, signalQuality.rssi, signalQuality.snr, signalQuality.cfo);
                }
                if (MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, changedBrdDataLen) == MAC_SUCCESS) {
                    Opts optsSetSlot  = {0};
                    Opts optsTestMode = {0};

                    for (int i = 0; i < macPkt.frameHeader.frameCtrl.fOptsNum; i++) {
                        if (OPTS_SET_SLOT == macPkt.frameHeader.opts[i].ctrl.type) {
                            memcpy(&optsSetSlot, &macPkt.frameHeader.opts[i], sizeof(Opts));
                        } else if (OPTS_TEST_MODE == macPkt.frameHeader.opts[i].ctrl.type) {
                            memcpy(&optsTestMode, &macPkt.frameHeader.opts[i], sizeof(Opts));
                        }
                    }

                    if (memcmp(gMacWorkInfo.nwkStatusInfoExt.searchSetSlot, &gMacWorkInfo.rcvSubBuf[optsSetSlot.valueOffset], optsSetSlot.ctrl.len) == 0) {
                        MacLanSyncMonitorInit(0);
                        if (sCurrentTddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx) {
                            if (optsTestMode.ctrl.len == sizeof(OptsTestModeValue)) {
                                OptsTestModeValue optsTestModeValue = *(OptsTestModeValue *)&gMacWorkInfo.rcvSubBuf[optsTestMode.valueOffset];
                                if (optsTestModeValue.mode && (gMacWorkInfo.nwkStatusInfoExt.txLenMax >= 9)) {
                                    if (sTestCnt != optsTestModeValue.cnt) {
                                        sTestCnt     = optsTestModeValue.cnt;
                                        sTestSendNum = 1;
                                    }
                                    sTestFlag = (sTestCnt % 2) ? 1 : 2;
                                    if ((1 == sTestFlag) || ((2 == sTestFlag) && ((TX_IDLE == gMacWorkInfo.txStatus) || (gMacWorkInfo.txStatus >= TX_FINISH)))) {
                                        uint8_t  sendRequestData[gMacWorkInfo.nwkStatusInfoExt.txLenMax + 18]; // MHDR + FHDR + FPort + ADDR_LONG + MIC
                                        uint16_t sendRequestDataLen = 0;
                                        gMacWorkInfo.frameCnt++;
                                        gMacWorkInfo.sendAckReq = (2 == sTestFlag);
                                        MacEncodeTestData((2 == sTestFlag), gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode,
                                                          ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
                                                          gMacWorkInfo.frameCnt, sTestSendNum, sTestRcvNum, sTestCnt, gMacWorkInfo.nwkStatusInfoExt.txLenMax,
                                                          sendRequestData, &sendRequestDataLen);
                                        Tk86xxSendData(gMacWorkInfo.realUpIdx, sendRequestData, sendRequestDataLen);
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
                                } else {
                                    sTestFlag = 0;
                                }
                            } else {
                                sTestFlag = 0;
                            }
                        }

                        if (macPkt.payloadLen > 0) {
                            RcvDataInfo(&macPkt, &signalQuality);

                            info->slotIrqInfo.slotIdx = gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx;
                            *event                    = RX_EVENT;
                            ret                       = 1;
                        }
                    } else {
                        timer_disable(TIMER1);
                        sMonitorTimeoutFlag = 1;
                    }
                }
            }
        }
    } else if ((RX_DONE == status->slotIrq) && ((gMacWorkInfo.realDownIdx == status->slotIdx) ||
                                                (gMacWorkInfo.downIdxMap[status->slotIdx] >= UP_NUM_MAX))) {
        MacHeader macHeader;
        uint16_t  dataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &signalQuality);
        if ((dataLen > 0) && (dataLen <= sizeof(gMacWorkInfo.rcvSubBuf)) &&
            (MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS)) {
            SetSignalQuality(NULL, NULL, &signalQuality);
            if ((CONFIRM_DATA == macHeader.part1.frameType) || (UNCONFIRM_DATA == macHeader.part1.frameType) ||
                (LOOPBACK_REQUEST == macHeader.part1.frameType) || (LOOPBACK_RESPONSE == macHeader.part1.frameType)) {
                MacPkt macPkt = {0};
                if (MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
                    if (((gMacWorkInfo.realDownIdx == status->slotIdx) &&
                         ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 16) == macPkt.frameHeader.dstAddr)) ||
                        ((gMacWorkInfo.downIdxMap[status->slotIdx] >= UP_NUM_MAX) && (gMacWorkInfo.downIdxMap[status->slotIdx] < UP_NUM_MAX * 2))) {
                        MacLanSyncMonitorInit(0);
                        if (macPkt.payloadLen > 0) {
                            MacRcvDataInfo *rcvDataInfo;
                            SubPkt         *rcvSubPkt;
                            uint8_t        *rcvBuf;
                            uint8_t        *rcvFinish;
                            if (gMacWorkInfo.realDownIdx == status->slotIdx) {
                                rcvDataInfo = &(gMacWorkInfo.rcvDataInfo);
                                rcvSubPkt   = &(gMacWorkInfo.rcvSubPkt);
                                rcvBuf      = gMacWorkInfo.rcvBuf;
                                rcvFinish   = &gMacWorkInfo.rcvFinish;
                            } else {
                                rcvDataInfo = &(gMacWorkInfo.rcvExtBrdDataInfo);
                                rcvSubPkt   = &(gMacWorkInfo.rcvExtBrdSubPkt);
                                rcvBuf      = gMacWorkInfo.rcvExtBrdBuf;
                                rcvFinish   = &gMacWorkInfo.rcvExtBrdFinish;
                            }
                            if ((1 == macPkt.frameHeader.subPkt.idx) ||
                                ((rcvSubPkt->idx + 1 == macPkt.frameHeader.subPkt.idx) && (rcvSubPkt->num == macPkt.frameHeader.subPkt.num))) {
                                if (1 == macPkt.frameHeader.subPkt.idx) {
                                    rcvDataInfo->len = 0;
                                }
                                *rcvSubPkt = macPkt.frameHeader.subPkt;
                                if (rcvDataInfo->len + macPkt.payloadLen <= sizeof(gMacWorkInfo.rcvBuf)) {
                                    memcpy(&rcvBuf[rcvDataInfo->len], macPkt.payload, macPkt.payloadLen);
                                    rcvDataInfo->len += macPkt.payloadLen;
                                    if (macPkt.frameHeader.subPkt.idx == macPkt.frameHeader.subPkt.num) {
                                        uint8_t flag = 1;
                                        if (gMacWorkInfo.realDownIdx == status->slotIdx) {
                                            if ((MAC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                                teaDecrypt(rcvBuf, rcvDataInfo->len, gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey);
                                            } else if ((MAC_AES == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                                aesDecrypt(rcvBuf, rcvBuf, rcvDataInfo->len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                            }
                                            if (macPkt.macHeader.part3.securityMode % 2) {
                                                uint8_t mic[2] = {0};
                                                createMic(mic, rcvBuf, rcvDataInfo->len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                                if (*(uint16_t *)mic != macPkt.mic) {
                                                    flag = 0;
                                                }
                                            }
                                        }
                                        if (flag) {
                                            rcvDataInfo->srcAddr      = macPkt.frameHeader.srcAddr;
                                            rcvDataInfo->dstAddr      = macPkt.frameHeader.dstAddr;
                                            rcvDataInfo->rssi         = signalQuality.rssi;
                                            rcvDataInfo->snr          = signalQuality.snr;
                                            rcvDataInfo->port         = macPkt.port;
                                            info->slotIrqInfo.slotIdx = gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx;
                                            *rcvFinish                = 1;
                                            ret                       = 1;

                                            if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) &&
                                                gMacWorkInfo.sendAckReq && macPkt.frameHeader.frameCtrl.ack) {
                                                if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                                                    gMacWorkInfo.txStatus = TX_FINISH;
                                                    info->txStatus        = gMacWorkInfo.txStatus;
                                                    *event                = RX_DATA_ACK_EVENT;
                                                } else {
                                                    MacLanSetNextSend();
                                                }
                                            } else {
                                                *event = RX_EVENT;
                                            }
                                        }
                                        rcvSubPkt->num = 0;
                                        rcvSubPkt->idx = 0;
                                    } else if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) &&
                                               gMacWorkInfo.sendAckReq && macPkt.frameHeader.frameCtrl.ack) {
                                        if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                                            gMacWorkInfo.txStatus = TX_FINISH;
                                            info->txStatus        = gMacWorkInfo.txStatus;
                                            *event                = TX_EVENT;
                                            ret                   = 1;
                                        } else {
                                            MacLanSetNextSend();
                                        }
                                    }
                                } else {
                                    rcvDataInfo->len = 0;
                                    rcvSubPkt->num   = 0;
                                    rcvSubPkt->idx   = 0;
                                }
                            } else if ((rcvSubPkt->idx == macPkt.frameHeader.subPkt.idx) && (rcvSubPkt->num == macPkt.frameHeader.subPkt.num)) {
                                // do nothing
                            } else {
                                rcvDataInfo->len = 0;
                                rcvSubPkt->num   = 0;
                                rcvSubPkt->idx   = 0;
                            }
                            if (CONFIRM_DATA == macHeader.part1.frameType) {
                                sDownFrameCnt              = macPkt.frameHeader.frameCnt;
                                sSendType                  = SEND_ACK;
                                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                                gMacWorkInfo.txStatus      = TX_SEND;
                            } else if (LOOPBACK_REQUEST == macHeader.part1.frameType) {
                                MacDataRequestParam param = {
                                    .frameType    = LOOPBACK_RESPONSE,
                                    .addrMode     = macPkt.macHeader.part3.addrMode,
                                    .securityMode = macPkt.macHeader.part3.securityMode,
                                    .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
                                    .dstAddr      = 0,
                                    .ack          = 0,
                                    .frameCnt     = macPkt.frameHeader.frameCnt,
                                    .subPkt       = {1, 1},
                                    .retrans      = {0, 0},
                                    .port         = macPkt.port,
                                    .payload      = macPkt.payload,
                                    .payloadLen   = macPkt.payloadLen
                                };
                                MacEncodeData(&param, gMacWorkInfo.sendBuf, &gMacWorkInfo.sendDataLen);
                                if (macPkt.macHeader.part3.securityMode % 2) {
                                    *(uint16_t *)&gMacWorkInfo.sendBuf[gMacWorkInfo.sendDataLen] = macPkt.mic;
                                    gMacWorkInfo.sendDataLen += 2;
                                }
                                sSendType = SEND_LOOPBACK;
                            }
                        } else if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) && gMacWorkInfo.sendAckReq &&
                                   (macPkt.frameHeader.frameCnt == gMacWorkInfo.frameCnt) && macPkt.frameHeader.frameCtrl.ack) {
                            if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                                if (2 == sTestFlag) {
                                    sTestRcvNum++;
                                }

                                gMacWorkInfo.txStatus = TX_FINISH;
                                info->txStatus        = gMacWorkInfo.txStatus;
                                *event                = TX_EVENT;
                                ret                   = 1;
                            } else {
                                MacLanSetNextSend();
                            }
                        } else if ((macPkt.frameHeader.frameCtrl.ack) && (0 == gMacWorkInfo.sendRetrans.num) && (1 == gMacWorkInfo.sendSubPkt.num)) {
                            tk_printf("+TXSTATUS:%d,%u,%d,%d\r\n", TX_FINISH, macPkt.frameHeader.frameCnt, signalQuality.rssi, signalQuality.snr);
                        }
                    } else if ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + (((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) << 16) == macPkt.frameHeader.dstAddr) {
                        if (macPkt.payloadLen > 0) {
                            RcvDataInfo(&macPkt, &signalQuality);

                            info->slotIrqInfo.slotIdx = gMacWorkInfo.downIdxMap[status->slotIdx];
                            *event                    = RX_EVENT;
                            ret                       = 1;

                            if ((LOOPBACK_REQUEST == macHeader.part1.frameType) &&
                                (UP_NUM_MAX * 2 == gMacWorkInfo.downIdxMap[status->slotIdx])) {
                                MacDataRequestParam param = {
                                    .frameType    = LOOPBACK_RESPONSE,
                                    .addrMode     = macPkt.macHeader.part3.addrMode,
                                    .securityMode = macPkt.macHeader.part3.securityMode,
                                    .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
                                    .dstAddr      = 0,
                                    .ack          = 0,
                                    .frameCnt     = macPkt.frameHeader.frameCnt,
                                    .subPkt       = {1, 1},
                                    .retrans      = {0, 0},
                                    .port         = macPkt.port,
                                    .payload      = macPkt.payload,
                                    .payloadLen   = macPkt.payloadLen
                                };
                                MacEncodeData(&param, gMacWorkInfo.sendBuf, &gMacWorkInfo.sendDataLen);
                                if (macPkt.macHeader.part3.securityMode % 2) {
                                    *(uint16_t *)&gMacWorkInfo.sendBuf[gMacWorkInfo.sendDataLen] = macPkt.mic;
                                    gMacWorkInfo.sendDataLen += 2;
                                }
                                if (sFreeSlotNum > 0) {
                                    uint16_t slotIdx   = (sSlotIdx + 3) % sSlotNum;
                                    uint16_t offsetMin = (sFreeSlotIdxMap[0] < slotIdx) ? ((uint16_t)sFreeSlotIdxMap[0] + (uint16_t)sSlotNum - slotIdx) : (sFreeSlotIdxMap[0] - slotIdx);
                                    for (int i = 1; i < sFreeSlotNum; i++) {
                                        uint16_t offset = (sFreeSlotIdxMap[i] < slotIdx) ? ((uint16_t)sFreeSlotIdxMap[i] + (uint16_t)sSlotNum - slotIdx) : (sFreeSlotIdxMap[i] - slotIdx);
                                        if (offset < offsetMin) {
                                            offsetMin = offset;
                                        }
                                    }
                                    Tk86xxSendData((slotIdx + offsetMin) % sSlotNum, gMacWorkInfo.sendBuf, gMacWorkInfo.sendDataLen);
                                    gMacWorkInfo.sendDataLen = 0;
                                } else {
                                    sSendType = SEND_LOOPBACK;
                                }
                            }
                        }
                    }
                }
            } else if (BROADCAST == macHeader.part1.frameType) {
                MacPkt macPkt = {0};
                if (MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
                    if (macPkt.payloadLen > 0) {
                        RcvDataInfo(&macPkt, &signalQuality);

                        info->slotIrqInfo.slotIdx = gMacWorkInfo.downIdxMap[status->slotIdx];
                        *event                    = RX_EVENT;
                        ret                       = 1;
                    }
                }
            } else if (DISASSOCIATION == macHeader.part1.frameType) {
                DisassociationPayload payload;
                uint16_t              nwkId      = 0;
                uint16_t              nwkAddr    = 0;
                uint8_t               brdAddr[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
                if ((MacDecodeDisassociationPayload(&payload, &nwkId, &nwkAddr, &gMacWorkInfo.rcvSubBuf[sizeof(MacHeader)], dataLen - sizeof(MacHeader)) == MAC_SUCCESS) &&
                    ((memcmp(payload.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0) ||
                     ((memcmp(payload.deviceEUI, brdAddr, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0) &&
                      (nwkId == gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId) && (nwkAddr == gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr)))) {
                    Tk86xxCloseRadio();
                    MacParamClear();

                    gMacWorkInfo.nwkStatusInfo.status = NWK_PASSIVE_LEAVE;
                    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                    *event = NWK_EVENT;
                    ret    = 1;
                }
            }
        }
    } else if ((gMacWorkInfo.realUpIdx == status->slotIdx) && (TX_DONE == status->slotIrq)) {
        if ((TX_SEND == gMacWorkInfo.txStatus) && (!gMacWorkInfo.sendAckReq || ((0 == gMacWorkInfo.sendRetrans.num) && (1 == gMacWorkInfo.sendSubPkt.num)))) {
            if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                gMacWorkInfo.txStatus = TX_FINISH;
                info->txStatus        = gMacWorkInfo.txStatus;
                *event                = TX_EVENT;
                if (!gMacWorkInfo.sendAckReq) {
                    ret = 1;
                } else {
                    tk_printf("+TXSTATUS:%d,%u\r\n", TX_SEND, sAckIdx);
                }
            } else {
                gMacWorkInfo.sendSubPkt.idx++;
                if (gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum > 1) {
                    sSendType                  = SEND_DATA;
                    gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                } else if (MacLanSyncSendSubPkt(gMacWorkInfo.realUpIdx) == MAC_SUCCESS) {
                    gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                } else {
                    gMacWorkInfo.sendStartTick = 0;
                }
            }
        } else if ((TX_IDLE == gMacWorkInfo.txStatus) || (TX_FINISH == gMacWorkInfo.txStatus)) {
            info->txStatus = TX_FINISH;
            *event         = TX_EVENT;
            ret            = 1;
        }
    } else if ((status->slotIdx > CHANGED_BRD_SLOT_INDEX) && (TX_DONE == status->slotIrq)) {
        info->txStatus = TX_FINISH;
        *event         = TX_EVENT;
        ret            = 1;
    } else if ((SEND_DATA == sSendType) && (sCurrentTddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx) &&
               (gMacWorkInfo.realUpIdx == status->slotIdx + 2) && (MAC_SECURITY_NONE == gMacInitCfg.advancedCfg.securityCfg.mode)) {
        if (MacLanSyncSendSubPkt(0) != MAC_SUCCESS) {
            gMacWorkInfo.txStatus = TX_FAILED;
            info->txStatus        = gMacWorkInfo.txStatus;
            *event                = TX_EVENT;
            ret                   = 1;
        }
        sSendType = SEND_IDLE;
    }

    return ret;
}

static uint8_t MacLanSyncDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if ((FIXED_BRD_SLOT_INDEX == status->slotIdx) && (RX_DONE == status->slotIrq)) {
        if (FIXED_BRD_LENGTH == Tk86xxRcvData(sRcvFixedBrdBuf, sizeof(sRcvFixedBrdBuf), NULL)) {
            uint8_t tddNum = (sRcvFixedBrdBuf[14] >> 4) + (sRcvFixedBrdBuf[27] & 0xF0);
            uint8_t tddIdx = (sRcvFixedBrdBuf[40] >> 4) + (sRcvFixedBrdBuf[53] & 0xF0);
            if (0 == tddNum) {
                tddNum = 1;
            }
            if ((tddNum <= TDD_NUM_MAX) && (tddIdx < tddNum)) {
                uint16_t         changedBrdLen    = *(uint16_t *)sRcvFixedBrdBuf;
                OptsSetSlotValue optsSetSlotValue = *(OptsSetSlotValue *)&gMacWorkInfo.nwkStatusInfoExt.searchSetSlot[6];
                if ((changedBrdLen == optsSetSlotValue.len) && (tddNum == gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum)) {
                    if ((SEND_DISASSOCIATION == sSendType) && (tddIdx == gMacWorkInfo.nwkStatusInfo.joinInfo.tddIdx)) {
                        if (MacLanSyncSendDisassociation() != MAC_SUCCESS) {
                            InitNwkStatusInfo();

                            gMacWorkInfo.txStatus = TX_FAILED;
                            info->txStatus        = gMacWorkInfo.txStatus;
                            *event                = TX_EVENT;
                            ret                   = 1;
                        }
                        sSendType = SEND_IDLE;
                    }
                }
            }
        }
    } else if ((SEND_IDLE == sSendType) && (TX_DONE == status->slotIrq)) {
        InitNwkStatusInfo();
        MacParamClear();

        gMacWorkInfo.txStatus             = TX_IDLE;
        gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;
        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
        gMacWorkInfo.nwkStatusInfo.status = NWK_INIT;
        *event                            = NWK_EVENT;
        ret                               = 1;
    }

    return ret;
}

static uint8_t MacLanSyncDisassociationTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    InitNwkStatusInfo();
    MacParamClear();

    gMacWorkInfo.txStatus = TX_TIMEOUT;
    info->txStatus        = gMacWorkInfo.txStatus;
    *event                = TX_EVENT;

    return 1;
}

static void MacLanSyncMonitorInit(uint8_t firstFlag)
{
    uint32_t monitorTimeout;
    sMonitorTimeoutFlag = 0;
    if (firstFlag) {
        monitorTimeout = gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout : (gMacWorkInfo.slotPeriodLen * 5 / 1000 + 10);
    } else if (gMacWorkInfo.slotPeriodLen > 2000000) {
        monitorTimeout = gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout : (gMacWorkInfo.slotPeriodLen * 4 / 1000 + 10);
    } else {
        monitorTimeout = gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.monitorTimeout : (gMacWorkInfo.slotPeriodLen * 3 / 1000 + 10);
    }
    timer_init_t timer_config = {.prescaler = 0, .load = 32 * 1000 * monitorTimeout, .timer_mode = TIMER_CNTMODE_ONESHOT};
    timer_init(TIMER1, &timer_config);
    timer_callback_register(TIMER1, MacLanSyncMonitorTimeoutCb);
    timer_enable(TIMER1);
}

static void MacLanSyncMonitorTimeoutCb(void)
{
    sMonitorTimeoutFlag = 1;
}

static uint8_t MacLanSyncMonitorTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    Tk86xxCloseRadio();
    MacCtrlLanSyncScan();
    gMacWorkInfo.sendDataLen = 0;
    memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
    *event                     = NWK_EVENT;
    info->nwkStatusInfo.status = sSuccessFlag ? NWK_SEARCH_BRD : NWK_HEARTBEAT_TIMEOUT;

    return 1;
}

static MacRet MacLanSyncSendSubPkt(uint8_t slotIdx)
{
    uint8_t             sendRequestData[gMacWorkInfo.nwkStatusInfoExt.txLenMax + 18]; // MHDR + FHDR + FPort + ADDR_LONG + MIC
    uint16_t            sendRequestDataLen = 0;
    MacDataRequestParam param              = {
        .frameType    = gMacWorkInfo.sendAckReq ? CONFIRM_DATA : UNCONFIRM_DATA,
        .addrMode     = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode,
        .securityMode = gMacInitCfg.advancedCfg.securityCfg.mode,
        .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
        .dstAddr      = 0,
        .ack          = 0,
        .frameCnt     = gMacWorkInfo.frameCnt,
        .subPkt       = {gMacWorkInfo.sendSubPkt.num,  gMacWorkInfo.sendSubPkt.idx },
        .retrans      = {gMacWorkInfo.sendRetrans.num, gMacWorkInfo.sendRetrans.idx},
        .port         = gMacWorkInfo.sendPort,
    };
    sAckIdx = gMacWorkInfo.frameCnt;

    if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
        param.payloadLen = gMacWorkInfo.sendDataLen - gMacWorkInfo.nwkStatusInfoExt.txLenMax * (gMacWorkInfo.sendSubPkt.idx - 1);
    } else {
        param.payloadLen = gMacWorkInfo.nwkStatusInfoExt.txLenMax;
    }
    if ((MAC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode)) {
        teaEncrypt(&gMacWorkInfo.sendBuf[gMacWorkInfo.nwkStatusInfoExt.txLenMax * (gMacWorkInfo.sendSubPkt.idx - 1)], param.payloadLen, gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey);
        param.payload = &gMacWorkInfo.sendBuf[gMacWorkInfo.nwkStatusInfoExt.txLenMax * (gMacWorkInfo.sendSubPkt.idx - 1)];
    } else if ((MAC_AES == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
        uint8_t aesBuf[MAX_DATA_LENGTH] = {0};
        aesEncrypt(aesBuf, &gMacWorkInfo.sendBuf[gMacWorkInfo.nwkStatusInfoExt.txLenMax * (gMacWorkInfo.sendSubPkt.idx - 1)], param.payloadLen,
                   gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x00, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, gMacWorkInfo.frameCnt);
        param.payload = aesBuf;
    } else {
        param.payload = &gMacWorkInfo.sendBuf[gMacWorkInfo.nwkStatusInfoExt.txLenMax * (gMacWorkInfo.sendSubPkt.idx - 1)];
    }
    MacEncodeData(&param, sendRequestData, &sendRequestDataLen);
    if ((gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) && (gMacInitCfg.advancedCfg.securityCfg.mode % 2)) {
        memcpy(&sendRequestData[sendRequestDataLen], gMacWorkInfo.sendMic, sizeof(gMacWorkInfo.sendMic));
        sendRequestDataLen += sizeof(gMacWorkInfo.sendMic);
    }
    if (Tk86xxSendData(slotIdx, sendRequestData, sendRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacLanSyncSendAck(void)
{
    uint8_t             ackData[32] = {0};
    uint16_t            ackDataLen  = 0;
    MacDataRequestParam param       = {
        .frameType    = UNCONFIRM_DATA,
        .addrMode     = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode,
        .securityMode = MAC_SECURITY_NONE,
        .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
        .dstAddr      = 0,
        .ack          = 1,
        .frameCnt     = sDownFrameCnt,
        .subPkt       = {1, 1},
        .retrans      = {0, 0},
        .port         = 0,
        .payload      = NULL,
        .payloadLen   = 0
    };
    MacEncodeData(&param, ackData, &ackDataLen);
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, ackData, ackDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacLanSyncSendDisassociation(void)
{
    uint8_t                disassociationRequestData[32] = {0};
    uint16_t               disassociationRequestDataLen  = 0;
    MacDisassociationParam param                         = {gMacInitCfg.advancedCfg.securityCfg.mode, ACTIVE_LEAVE, {0}};
    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    MacEncodeDisassociation(&param, disassociationRequestData, &disassociationRequestDataLen);
    if (Tk86xxSendData(gMacWorkInfo.realUpIdx, disassociationRequestData, disassociationRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacLanSyncSendWithFree(uint8_t slotIdx, uint8_t port, uint8_t *data, uint16_t len)
{
    uint8_t             sendRequestData[len + 18]; // MHDR + FHDR + FPort + ADDR_LONG + MIC
    uint16_t            sendRequestDataLen = 0;
    MacDataRequestParam param              = {
        .frameType    = UNCONFIRM_DATA,
        .addrMode     = gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode,
        .securityMode = MAC_SECURITY_NONE,
        .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
        .dstAddr      = 0,
        .ack          = 0,
        .frameCnt     = gMacWorkInfo.frameCnt,
        .subPkt       = {1, 1},
        .retrans      = {0, 0},
        .port         = port,
        .payload      = data,
        .payloadLen   = len,
    };

    MacEncodeData(&param, sendRequestData, &sendRequestDataLen);
    if (Tk86xxSendData(slotIdx, sendRequestData, sendRequestDataLen) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static uint8_t MacLanSyncSendTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    if (!gMacWorkInfo.sendAckReq ||
        (gMacWorkInfo.sendAckReq && (gMacWorkInfo.sendRetrans.idx >= gMacWorkInfo.sendRetrans.num)) ||
        (2 == sTestFlag)) {
        gMacWorkInfo.txStatus = TX_TIMEOUT;
    } else {
        gMacWorkInfo.sendRetrans.idx++;
        sSendType                  = SEND_DATA;
        gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
        gMacWorkInfo.txStatus++;
    }

    info->txStatus = gMacWorkInfo.txStatus;
    *event         = TX_EVENT;

    return 1;
}

static void MacLanInitNwkStatusInfoExtChan(void)
{
    sOptimalJoinFlag                                       = 0;
    gMacWorkInfo.nwkStatusInfo.status                      = NWK_SEARCH_BCN;
    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick         = SysTimer_GetLoadValue() >> 5;
    gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayIndex = 0;
    gMacWorkInfo.nwkStatusInfoExt.searchMasterChanIndex    = 0;
    gMacWorkInfo.nwkStatusInfoExt.searchSlaveChanIndex     = 0;
    gMacWorkInfo.nwkStatusInfoExt.masterChanNum            = 0;
    gMacWorkInfo.nwkStatusInfoExt.slaveChanNum             = 0;
    gMacWorkInfo.nwkStatusInfoExt.changedBrdLen            = 0;
    memset(gMacWorkInfo.nwkStatusInfoExt.masterChanlist, 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.masterChanlist));
    memset(gMacWorkInfo.nwkStatusInfoExt.slaveChanlist, 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.slaveChanlist));
    for (int i = 0; i < 64; i++) {
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].rssi = RSSI_INIT;
        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewaySignal[i].snr  = SNR_INIT;
    }
}

static void MacLanSetNextSend(void)
{
    gMacWorkInfo.sendSubPkt.idx++;
    gMacWorkInfo.sendStartTick   = SysTimer_GetLoadValue() >> 5;
    gMacWorkInfo.sendRetrans.idx = 0;
    gMacWorkInfo.txStatus        = TX_SEND;
    sSendType                    = SEND_DATA;
}

#endif
