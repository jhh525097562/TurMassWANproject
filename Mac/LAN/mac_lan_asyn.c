#include <string.h>
#include "tk8620_soc.h"
#include "mac_mem.h"
#include "mac_tea.h"
#include "mac_aes.h"
#include "mac_common.h"
#include "mac_parser.h"
#include "tk_printf.h"
#include "mac_lan_asyn.h"

extern uint8_t     gInitFlag;
extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;

static uint16_t sFrameCnt = 0xFFFF;

void          MacRestartLanAsyn(void);
static MacRet MacLanAsynReset(void);
static MacRet MacLanAsynInitSend(uint8_t *data, uint16_t dataLen);
static MacRet MacLanAsynSetSend(uint8_t *data, uint16_t dataLen);
static MacRet MacLanAsynSetRcv(void);

static MacRet  MacLanAsynJoinRequest(void);
static uint8_t MacLanAsynJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);
static uint8_t MacLanAsynJoinTimeout(MacStatusEvent *event, MacStatusInfo *info);

static uint8_t MacLanAsynMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);

static uint8_t MacLanAsynDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status);

static MacRet  MacLanAsynSendSubPkt(uint8_t initFlag);
static uint8_t MacLanAsynSendTimeout(MacStatusEvent *event, MacStatusInfo *info);

static void MacLanAsynScan(void);

MacRet MacInitLanAsyn(void)
{
    if (gInitFlag) {
        gInitFlag = 0;
        if ((MacParamGet() == MAC_SUCCESS) && (0 == gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum)) {
            MacLanAsynReset();
        }

        return MAC_SUCCESS;
    } else {
        InitCfg initCfg = {
            .deviceMode    = ASYN,
            .slotPeriodNum = 0,
            .slotNum       = 1,
            .irqMask       = IRQ_LAST_SLOT,
            .irqCb         = {0, 0},
            .addtlFuncMask = 3,
        };
        if (Tk86xxInit(&initCfg) == API_SUCCESS) {
            return MAC_SUCCESS;
        } else {
            tk_printf("INIT_SLOT_ERROR\r\n");

            return MAC_FAILED;
        }
    }
}

MacRet MacCtrlLanAsyn(MacCtrlType type, void *param)
{
    switch (type) {
        case START_DISASSOCIATION: {
            if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
                uint8_t                disassociationRequestData[32] = {0};
                uint16_t               disassociationRequestDataLen  = 0;
                MacDisassociationParam param                         = {gMacInitCfg.advancedCfg.securityCfg.mode, ACTIVE_LEAVE, {0}};
                MacParamClear();
                memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
                MacEncodeDisassociation(&param, disassociationRequestData, &disassociationRequestDataLen);
                MacLanAsynSetSend(disassociationRequestData, disassociationRequestDataLen);
            }
            gMacWorkInfo.nwkStatusInfo.status = NWK_ACTIVE_LEAVE;

            return MAC_SUCCESS;
        }
        case START_JOIN: {
            if ((*(MacJoinType *)param >= NORMAL_JOIN) && (*(MacJoinType *)param <= SLEEP_JOIN) &&
                (gMacInitCfg.basicCfg.freqCfg.num > 0)) {
                int randIndex = -1;
                memset(&gMacWorkInfo.nwkStatusInfo.bcnInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.bcnInfo));
                memset(&gMacWorkInfo.nwkStatusInfo.brdInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.brdInfo));
                memset(&gMacWorkInfo.nwkStatusInfo.joinInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.joinInfo));
                gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = ADDR_LONG;
                gMacWorkInfo.nwkStatusInfo.joinInfo.joinType = *(MacJoinType *)param;
                memset(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, 1, gMacInitCfg.basicCfg.freqCfg.num);
                if (sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) > gMacInitCfg.basicCfg.freqCfg.num) {
                    memset(&gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacInitCfg.basicCfg.freqCfg.num], 0, sizeof(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag) - gMacInitCfg.basicCfg.freqCfg.num);
                }
                if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
                    for (int i = 0; i < gMacInitCfg.basicCfg.freqCfg.num; i++) {
                        if (gMacInitCfg.basicCfg.freqCfg.list[i] == gMacInitCfg.basicCfg.freqSlot.freqs[0]) {
                            randIndex = i;
                            break;
                        }
                    }
                }
                if (-1 == randIndex) {
                    randIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, gMacInitCfg.basicCfg.freqCfg.num, gMacInitCfg.basicCfg.deviceEUI[0]);
                }
                gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx   = randIndex;
                gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx = gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx;
                gMacWorkInfo.nwkStatusInfo.bcnInfo.freq     = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx];
                gMacWorkInfo.nwkStatusInfo.brdInfo.freq     = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx];

                gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx] = 0;
                delay_ms(((uint32_t)SysTimer_GetLoadValue() % SEARCH_DELAY_MAX) * SEARCH_DELAY_UNIT);
                tk_printf("+NWKINFO:%d\r\n%u\r\n%u\r\n", NWK_JOIN, gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx],
                          gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx]);
                MacRestartLanAsyn();
                if (MacLanAsynJoinRequest() == MAC_SUCCESS) {
                    gMacWorkInfo.nwkStatusInfo.status              = NWK_JOIN;
                    gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;

                    return MAC_SUCCESS;
                } else {
                    return MAC_FAILED;
                }
            } else {
                return MAC_FAILED;
            }
        }
        default:
            return MAC_FAILED;
    }
}

uint8_t MacCheckStatusLanAsyn(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;
    Status  status;

    if (Tk86xxCheckStatus(&status)) {
        if ((SCAN_CHAN_DONE == status.slotIrq) && (gMacWorkInfo.txStatus != TX_LISTEN)) {
            GetScanChanResult();
            MacRestartLanAsyn();
        } else if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanAsynJoinProcess(event, info, &status);
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanAsynMonitorProcess(event, info, &status);
        } else if (NWK_ACTIVE_LEAVE == gMacWorkInfo.nwkStatusInfo.status) {
            ret = MacLanAsynDisassociationProcess(event, info, &status);
        }
    }

    if (!ret) {
        if (NWK_JOIN == gMacWorkInfo.nwkStatusInfo.status) {
            uint32_t joinTimeout = gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.searchTimeout : ASYN_SEARCH_TIMEOUT;
            if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick) > joinTimeout * 1000) {
                ret = MacLanAsynJoinTimeout(event, info);
            }
        } else if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
            if ((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) {
                uint32_t sendTimeout = gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout ? gMacInitCfg.advancedCfg.timeoutCfg.sendTimeout : ASYN_SEND_TIMEOUT;
                if (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > sendTimeout * 1000) {
                    ret = MacLanAsynSendTimeout(event, info);
                }
            }
        }
    }

    return ret;
}

MacRet MacSendDataLanAsyn(MacSendDataInfo *info)
{
    if ((NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) && ((TX_IDLE == gMacWorkInfo.txStatus) || (gMacWorkInfo.txStatus >= TX_FINISH)) &&
        (gMacWorkInfo.nwkStatusInfoExt.txLenMax > 0) && (info->len > 0)) {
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

            if (LBT == gMacInitCfg.advancedCfg.sendPolicyCfg.policy) {
                Tk86xxCloseRadio();
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_LISTEN;
                MacLanAsynScan();

                return MAC_SUCCESS;
            } else {
                if (MacLanAsynSendSubPkt(0) == MAC_SUCCESS) {
                    gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                    gMacWorkInfo.txStatus      = TX_SEND;

                    return MAC_SUCCESS;
                } else {
                    MacLanAsynReset();

                    return MAC_FAILED;
                }
            }
        } else {
            return MAC_FAILED;
        }
    } else {
        return MAC_FAILED;
    }
}

MacRet MacRcvDataLanAsyn(MacRcvDataInfo *info)
{
    if ((info != NULL) && (gMacWorkInfo.rcvDataInfo.len > 0)) {
        info->srcAddr = gMacWorkInfo.rcvDataInfo.srcAddr;
        info->dstAddr = gMacWorkInfo.rcvDataInfo.dstAddr;
        info->rssi    = gMacWorkInfo.rcvDataInfo.rssi;
        info->snr     = gMacWorkInfo.rcvDataInfo.snr;
        info->port    = gMacWorkInfo.rcvDataInfo.port;
        info->len     = gMacWorkInfo.rcvDataInfo.len;
        memcpy(info->data, gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len);
        gMacWorkInfo.rcvDataInfo.len = 0;

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

void MacRestartLanAsyn(void)
{
    if (NWK_SUCCESS == gMacWorkInfo.nwkStatusInfo.status) {
        MacLanAsynReset();
    } else {
        InitCfg initCfg = {
            .deviceMode    = ASYN,
            .slotPeriodNum = 0,
            .slotNum       = 1,
            .irqMask       = IRQ_LAST_SLOT,
            .irqCb         = {0, 0},
            .addtlFuncMask = 3,
        };
        Tk86xxInit(&initCfg);
    }
}

static MacRet MacLanAsynReset(void)
{
    InitCfg initCfg = {
        .deviceMode    = ASYN,
        .slotPeriodNum = 0,
        .slotNum       = 1,
        .irqMask       = IRQ_LAST_SLOT,
        .irqCb         = {0, 0},
        .addtlFuncMask = 3,
    };

    if (Tk86xxInit(&initCfg) == API_SUCCESS) {
        return MacLanAsynSetRcv();
    } else {
        tk_printf("INIT_SLOT_ERROR\r\n");

        return MAC_FAILED;
    }
}

static MacRet MacLanAsynInitSend(uint8_t *data, uint16_t dataLen)
{
    InitCfg initCfg = {
        .deviceMode    = ASYN,
        .slotPeriodNum = 0,
        .slotNum       = 1,
        .irqMask       = IRQ_LAST_SLOT,
        .irqCb         = {0, 0},
        .addtlFuncMask = 3,
    };

    if (Tk86xxInit(&initCfg) == API_SUCCESS) {
        SlotCfg slotCfg[1] = {
            {SLOT_DATA, SLOT_TX, gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx], gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateLen.rateMode, 0, 0, 0}
        };
        slotCfg[0].freq += 15400000;
        if (MAC_RATE_MODE_24 == gMacInitCfg.basicCfg.rateLen.rateMode) {
            slotCfg[0].rateMode = RATE_MODE_18;
        } else if (MAC_RATE_MODE_18 == gMacInitCfg.basicCfg.rateLen.rateMode) {
            slotCfg[0].rateMode = RATE_MODE_11;
        } else {
            slotCfg[0].rateMode -= 1;
        }
        slotCfg[0].bcnId = slotCfg[0].bcnId ? slotCfg[0].bcnId : (slotCfg[0].freq / 1000000 % 17);
        if ((Tk86xxSetSlot(0, 1, slotCfg) == API_SUCCESS) && (Tk86xxSendData(0, data, dataLen) == API_SUCCESS)) {
            return MAC_SUCCESS;
        } else {
            tk_printf("SET_SLOT_ERROR\r\n");

            return MAC_FAILED;
        }
    } else {
        tk_printf("INIT_SLOT_ERROR\r\n");

        return MAC_FAILED;
    }
}

static MacRet MacLanAsynSetSend(uint8_t *data, uint16_t dataLen)
{
    SlotCfg slotCfg[1] = {
        {SLOT_DATA, SLOT_TX, gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx], gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateLen.rateMode, 0, 0, 0}
    };
    slotCfg[0].freq += 15400000;
    if (MAC_RATE_MODE_24 == gMacInitCfg.basicCfg.rateLen.rateMode) {
        slotCfg[0].rateMode = RATE_MODE_18;
    } else if (MAC_RATE_MODE_18 == gMacInitCfg.basicCfg.rateLen.rateMode) {
        slotCfg[0].rateMode = RATE_MODE_11;
    } else {
        slotCfg[0].rateMode -= 1;
    }
    slotCfg[0].bcnId = slotCfg[0].bcnId ? slotCfg[0].bcnId : (slotCfg[0].freq / 1000000 % 17);
    if ((Tk86xxSetSlot(0, 1, slotCfg) == API_SUCCESS) && (Tk86xxSendData(0, data, dataLen) == API_SUCCESS)) {
        return MAC_SUCCESS;
    } else {
        tk_printf("SET_SLOT_ERROR\r\n");

        return MAC_FAILED;
    }
}

static MacRet MacLanAsynSetRcv(void)
{
    SlotCfg slotCfg[1] = {
        {SLOT_DATA, SLOT_RX, gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx], gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateLen.rateMode, 0, 0, 0}
    };
    slotCfg[0].bcnId = slotCfg[0].bcnId ? slotCfg[0].bcnId : (slotCfg[0].freq / 1000000 % 17);
    if (Tk86xxSetSlot(0, 1, slotCfg) == API_SUCCESS) {
        Tk86xxOpenRadio();

        return MAC_SUCCESS;
    } else {
        tk_printf("SET_SLOT_ERROR\r\n");

        return MAC_FAILED;
    }
}

static MacRet MacLanAsynJoinRequest(void)
{
    uint8_t             joinRequestData[32]   = {0};
    uint16_t            joinRequestDataLen    = 0;
    MacJoinRequestParam param                 = {gMacInitCfg.advancedCfg.securityCfg.mode, 1, gMacWorkInfo.nwkStatusInfo.joinInfo.joinType, {0}, {0}};
    gMacWorkInfo.nwkStatusInfoExt.deviceNonce = SysTimer_GetLoadValue();

    memcpy(param.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(param.deviceEUI));
    memcpy(param.deviceNonce, (uint8_t *)&gMacWorkInfo.nwkStatusInfoExt.deviceNonce, sizeof(param.deviceNonce));
    MacEncodeJoin(&param, joinRequestData, &joinRequestDataLen);

    return MacLanAsynSetSend(joinRequestData, joinRequestDataLen);
}

static uint8_t MacLanAsynJoinProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if (TX_DONE == status->slotIrq) {
        MacLanAsynSetRcv();
    } else if (RX_DONE == status->slotIrq) {
        uint16_t joinAcceptDataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), NULL);
        if ((joinAcceptDataLen > 0) && (joinAcceptDataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacHeader macHeader;
            if ((MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, joinAcceptDataLen) == MAC_SUCCESS) && (JOIN_ACCEPT == macHeader.part1.frameType)) {
                JoinAcceptPayload payload = {0};
                if ((MacDecodeJoinPayload(&payload, &gMacWorkInfo.rcvSubBuf[sizeof(MacHeader)], joinAcceptDataLen - sizeof(MacHeader)) == MAC_SUCCESS) &&
                    (memcmp(payload.deviceEUI, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI)) == 0)) {
                    if (!payload.result.status && (payload.result.resNum >= 1)) {
                        uint8_t       wORCfgFlag = 0;
                        uint16_t      macUseLen  = 3 + 8 + 1; // MHDR + FHDR + FPort
                        SignalQuality bcnQuality, dataQuality;

                        Tk86xxGetSignalQuality(&bcnQuality, &dataQuality);
                        SetSignalQuality(&bcnQuality, &dataQuality, &dataQuality);
                        sFrameCnt                                    = 0xFFFF;
                        gMacWorkInfo.nwkStatusInfo.status            = NWK_SUCCESS;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.addrMode = payload.result.addrMode;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId    = payload.nwkId;
                        gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr  = payload.nwkAddr;
                        gMacWorkInfo.txStatus                        = TX_IDLE;
                        gMacWorkInfo.rcvDataInfo.len                 = 0;
                        gMacWorkInfo.rcvSubPkt.num                   = 0;
                        gMacWorkInfo.rcvSubPkt.idx                   = 0;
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
                        gMacWorkInfo.nwkStatusInfoExt.searchSetSlotNum = 0;
                        gMacWorkInfo.nwkStatusInfoExt.txLenMax         = MAX_DATA_LENGTH - macUseLen;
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
                        MacLanAsynReset();

                        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                        *event = NWK_EVENT;
                        ret    = 1;
                    } else {
                        gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
                    }
                }
            }
        }
    }

    return ret;
}

static uint8_t MacLanAsynJoinTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret       = 0;
    int     randIndex = -1;

    if (gMacInitCfg.basicCfg.freqSlot.freqs[0] > 0) {
        for (int i = 0; i < gMacInitCfg.basicCfg.freqCfg.num; i++) {
            if (gMacInitCfg.basicCfg.freqCfg.list[i] == gMacInitCfg.basicCfg.freqSlot.freqs[0]) {
                gMacWorkInfo.nwkStatusInfo.status = NWK_FAILED;
                memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                *event = NWK_EVENT;
                return 1;
            }
        }
    }
    randIndex = GetRandIndex(gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag, gMacInitCfg.basicCfg.freqCfg.num, gMacInitCfg.basicCfg.deviceEUI[0]);

    if (randIndex >= 0) {
        gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx   = randIndex;
        gMacWorkInfo.nwkStatusInfo.joinInfo.downIdx = gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx;
        gMacWorkInfo.nwkStatusInfo.bcnInfo.freq     = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx];
        gMacWorkInfo.nwkStatusInfo.brdInfo.freq     = gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx];

        gMacWorkInfo.nwkStatusInfoExt.searchMasterGatewayFlag[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx] = 0;
        if (MacLanAsynJoinRequest() == MAC_SUCCESS) {
            gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = SysTimer_GetLoadValue() >> 5;
            memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
            *event = NWK_EVENT;
            ret    = 1;
        } else {
            gMacWorkInfo.nwkStatusInfoExt.timeoutStartTick = 0;
        }
    } else {
        gMacWorkInfo.nwkStatusInfo.status = NWK_FAILED;
        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
        *event = NWK_EVENT;
        ret    = 1;
    }

    return ret;
}

static uint8_t MacLanAsynMonitorProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t       ret = 0;
    SignalQuality signalQuality;

    if (RX_DONE == status->slotIrq) {
        uint16_t dataLen = Tk86xxRcvData(gMacWorkInfo.rcvSubBuf, sizeof(gMacWorkInfo.rcvSubBuf), &signalQuality);
        if ((dataLen > 0) && (dataLen <= sizeof(gMacWorkInfo.rcvSubBuf))) {
            MacHeader macHeader;
            if (MacDecodeHeader(&macHeader, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
                SetSignalQuality(NULL, &signalQuality, &signalQuality);
                if ((CONFIRM_DATA == macHeader.part1.frameType) || (UNCONFIRM_DATA == macHeader.part1.frameType) ||
                    (LOOPBACK_REQUEST == macHeader.part1.frameType) || (LOOPBACK_RESPONSE == macHeader.part1.frameType)) {
                    MacPkt macPkt = {0};
                    if ((MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) &&
                        ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr + ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) == macPkt.frameHeader.dstAddr)) {
                        if (macPkt.payloadLen > 0) {
                            if ((1 == macPkt.frameHeader.subPkt.idx) ||
                                ((gMacWorkInfo.rcvSubPkt.idx + 1 == macPkt.frameHeader.subPkt.idx) && (gMacWorkInfo.rcvSubPkt.num == macPkt.frameHeader.subPkt.num))) {
                                if (1 == macPkt.frameHeader.subPkt.idx) {
                                    gMacWorkInfo.rcvDataInfo.len = 0;
                                }
                                gMacWorkInfo.rcvSubPkt = macPkt.frameHeader.subPkt;
                                if (gMacWorkInfo.rcvDataInfo.len + macPkt.payloadLen <= sizeof(gMacWorkInfo.rcvBuf)) {
                                    memcpy(&gMacWorkInfo.rcvBuf[gMacWorkInfo.rcvDataInfo.len], macPkt.payload, macPkt.payloadLen);
                                    gMacWorkInfo.rcvDataInfo.len += macPkt.payloadLen;
                                    if (macPkt.frameHeader.subPkt.idx == macPkt.frameHeader.subPkt.num) {
                                        uint8_t flag = 1;
                                        if ((MAC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_TEA == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                            teaDecrypt(gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len, gMacWorkInfo.nwkStatusInfoExt.teaNwkSkey);
                                        } else if ((MAC_AES == gMacInitCfg.advancedCfg.securityCfg.mode) || (MAC_MIC_AES == gMacInitCfg.advancedCfg.securityCfg.mode)) {
                                            aesDecrypt(gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                        }
                                        if (macPkt.macHeader.part3.securityMode % 2) {
                                            uint8_t mic[2] = {0};
                                            createMic(mic, gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len, gMacWorkInfo.nwkStatusInfoExt.aesNwkSkey, 0x01, (uint8_t *)&gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr, macPkt.frameHeader.frameCnt);
                                            if (*(uint16_t *)mic != macPkt.mic) {
                                                flag = 0;
                                            }
                                        }
                                        if (flag && ((macPkt.frameHeader.frameCnt != (uint8_t)sFrameCnt) || (0xFFFF == sFrameCnt) ||
                                                     macPkt.frameHeader.frameCtrl.ack)) {
                                            gMacWorkInfo.rcvDataInfo.srcAddr = macPkt.frameHeader.srcAddr;
                                            gMacWorkInfo.rcvDataInfo.dstAddr = macPkt.frameHeader.dstAddr;
                                            gMacWorkInfo.rcvDataInfo.rssi    = signalQuality.rssi;
                                            gMacWorkInfo.rcvDataInfo.snr     = signalQuality.snr;
                                            gMacWorkInfo.rcvDataInfo.port    = macPkt.port;
                                            info->slotIrqInfo.slotIdx        = 0;
                                            ret                              = 1;

                                            if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) &&
                                                gMacWorkInfo.sendAckReq && macPkt.frameHeader.frameCtrl.ack) {
                                                gMacWorkInfo.txStatus = TX_FINISH;
                                                info->txStatus        = gMacWorkInfo.txStatus;
                                                *event                = RX_DATA_ACK_EVENT;
                                            } else {
                                                sFrameCnt = macPkt.frameHeader.frameCnt;
                                                *event    = RX_EVENT;
                                            }
                                        }
                                        gMacWorkInfo.rcvSubPkt.num = 0;
                                        gMacWorkInfo.rcvSubPkt.idx = 0;
                                    } else if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) &&
                                               gMacWorkInfo.sendAckReq && macPkt.frameHeader.frameCtrl.ack) {
                                        gMacWorkInfo.txStatus = TX_FINISH;
                                        info->txStatus        = gMacWorkInfo.txStatus;
                                        *event                = TX_EVENT;
                                        ret                   = 1;
                                    }
                                } else {
                                    gMacWorkInfo.rcvDataInfo.len = 0;
                                    gMacWorkInfo.rcvSubPkt.num   = 0;
                                    gMacWorkInfo.rcvSubPkt.idx   = 0;
                                }
                            } else if ((gMacWorkInfo.rcvSubPkt.idx == macPkt.frameHeader.subPkt.idx) && (gMacWorkInfo.rcvSubPkt.num == macPkt.frameHeader.subPkt.num)) {
                                // do nothing
                            } else {
                                gMacWorkInfo.rcvDataInfo.len = 0;
                                gMacWorkInfo.rcvSubPkt.num   = 0;
                                gMacWorkInfo.rcvSubPkt.idx   = 0;
                            }
                            if (CONFIRM_DATA == macHeader.part1.frameType) {
                                uint8_t             ackData[32] = {0};
                                uint16_t            ackDataLen  = 0;
                                MacDataRequestParam param       = {.frameType    = UNCONFIRM_DATA,
                                                                   .addrMode     = macPkt.macHeader.part3.addrMode,
                                                                   .securityMode = gMacInitCfg.advancedCfg.securityCfg.mode,
                                                                   .srcAddr      = ((uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkId << 16) + (uint32_t)gMacWorkInfo.nwkStatusInfo.joinInfo.nwkAddr,
                                                                   .dstAddr      = 0,
                                                                   .ack          = 1,
                                                                   .frameCnt     = macPkt.frameHeader.frameCnt,
                                                                   .subPkt       = {0},
                                                                   .retrans      = {0},
                                                                   .port         = 0,
                                                                   .payload      = NULL,
                                                                   .payloadLen   = 0};
                                MacEncodeData(&param, ackData, &ackDataLen);
                                MacLanAsynSetSend(ackData, ackDataLen);
                            } else if (LOOPBACK_REQUEST == macHeader.part1.frameType) {
                                uint8_t             loopData[18 + macPkt.payloadLen];
                                uint16_t            loopDataLen = 0;
                                MacDataRequestParam param       = {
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
                                MacEncodeData(&param, loopData, &loopDataLen);
                                if (macPkt.macHeader.part3.securityMode % 2) {
                                    *(uint16_t *)&loopData[loopDataLen] = macPkt.mic;
                                    loopDataLen += 2;
                                }
                                MacLanAsynSetSend(loopData, loopDataLen);
                            }
                        } else if (((gMacWorkInfo.txStatus >= TX_SEND) && (gMacWorkInfo.txStatus <= TX_REPEAT_3)) && gMacWorkInfo.sendAckReq &&
                                   (macPkt.frameHeader.frameCnt == gMacWorkInfo.frameCnt) && macPkt.frameHeader.frameCtrl.ack) {
                            if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                                gMacWorkInfo.txStatus = TX_FINISH;
                                info->txStatus        = gMacWorkInfo.txStatus;
                                *event                = TX_EVENT;
                                ret                   = 1;
                            } else {
                                gMacWorkInfo.sendSubPkt.idx++;
                                if (MacLanAsynSendSubPkt(0) != MAC_SUCCESS) {
                                    MacLanAsynReset();

                                    gMacWorkInfo.txStatus = TX_FAILED;
                                    info->txStatus        = gMacWorkInfo.txStatus;
                                    *event                = TX_EVENT;
                                    ret                   = 1;
                                } else {
                                    gMacWorkInfo.sendStartTick   = SysTimer_GetLoadValue() >> 5;
                                    gMacWorkInfo.sendRetrans.idx = 0;
                                    gMacWorkInfo.txStatus        = TX_SEND;
                                }
                            }
                        }
                    }
                } else if (BROADCAST == macHeader.part1.frameType) {
                    MacPkt macPkt = {0};
                    if (MacDecode(&macPkt, gMacWorkInfo.rcvSubBuf, dataLen) == MAC_SUCCESS) {
                        if (macPkt.payloadLen > 0) {
                            RcvDataInfo(&macPkt, &signalQuality);

                            info->slotIrqInfo.slotIdx = 0;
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
                        MacParamClear();

                        gMacWorkInfo.nwkStatusInfo.status = NWK_PASSIVE_LEAVE;
                        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
                        *event = NWK_EVENT;
                        ret    = 1;
                    }
                }
            }
        }
    } else if (TX_DONE == status->slotIrq) {
        if ((TX_SEND == gMacWorkInfo.txStatus) && !gMacWorkInfo.sendAckReq) {
            if (gMacWorkInfo.sendSubPkt.idx == gMacWorkInfo.sendSubPkt.num) {
                MacLanAsynSetRcv();

                gMacWorkInfo.txStatus = TX_FINISH;
                info->txStatus        = gMacWorkInfo.txStatus;
                *event                = TX_EVENT;
                ret                   = 1;
            } else {
                if (gMacInitCfg.advancedCfg.securityCfg.mode >= MAC_AES) {
                    delay_ms(60);
                } else {
                    delay_ms(15);
                }
                gMacWorkInfo.sendSubPkt.idx++;
                if (MacLanAsynSendSubPkt(0) != MAC_SUCCESS) {
                    MacLanAsynReset();

                    gMacWorkInfo.txStatus = TX_FAILED;
                    info->txStatus        = gMacWorkInfo.txStatus;
                    *event                = TX_EVENT;
                    ret                   = 1;
                } else {
                    gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                }
            }
        } else {
            if ((TX_IDLE == gMacWorkInfo.txStatus) || (TX_FINISH == gMacWorkInfo.txStatus)) {
                info->txStatus = TX_FINISH;
                *event         = TX_EVENT;
                ret            = 1;
            }
            MacLanAsynSetRcv();
        }
    } else if (SCAN_CHAN_DONE == status->slotIrq) {
        int rssi[1];
        if (((Tk86xxGetScanChanResult(rssi, 1) > 0) && (rssi[0] <= RSSI_THRESHOLD)) ||
            (((SysTimer_GetLoadValue() >> 5) - gMacWorkInfo.sendStartTick) > SCAN_TIMEOUT)) {
            if (MacLanAsynSendSubPkt(1) != MAC_SUCCESS) {
                MacLanAsynReset();

                gMacWorkInfo.txStatus = TX_FAILED;
                info->txStatus        = gMacWorkInfo.txStatus;
                *event                = TX_EVENT;
                ret                   = 1;
            } else {
                gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
                gMacWorkInfo.txStatus      = TX_SEND;
                info->txStatus             = gMacWorkInfo.txStatus;
                *event                     = TX_EVENT;
                ret                        = 1;
            }
        } else {
            MacLanAsynScan();
        }
    }

    return ret;
}

static uint8_t MacLanAsynDisassociationProcess(MacStatusEvent *event, MacStatusInfo *info, Status *status)
{
    uint8_t ret = 0;

    if (TX_DONE == status->slotIrq) {
        InitNwkStatusInfo();

        gMacWorkInfo.txStatus = TX_IDLE;
        memcpy(&info->nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
        *event = NWK_EVENT;
        ret    = 1;
    }

    return ret;
}

static MacRet MacLanAsynSendSubPkt(uint8_t initFlag)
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
    if (initFlag) {
        return MacLanAsynInitSend(sendRequestData, sendRequestDataLen);
    } else {
        return MacLanAsynSetSend(sendRequestData, sendRequestDataLen);
    }
}

static uint8_t MacLanAsynSendTimeout(MacStatusEvent *event, MacStatusInfo *info)
{
    uint8_t ret = 0;

    if (!gMacWorkInfo.sendAckReq ||
        (gMacWorkInfo.sendAckReq && (gMacWorkInfo.sendRetrans.idx >= gMacWorkInfo.sendRetrans.num))) {
        MacLanAsynReset();
        gMacWorkInfo.txStatus = TX_TIMEOUT;
    } else {
        gMacWorkInfo.sendRetrans.idx++;
        if (MacLanAsynSendSubPkt(0) != MAC_SUCCESS) {
            MacLanAsynReset();
            gMacWorkInfo.txStatus = TX_FAILED;
        } else {
            gMacWorkInfo.sendStartTick = SysTimer_GetLoadValue() >> 5;
            gMacWorkInfo.txStatus++;
        }
    }

    info->txStatus = gMacWorkInfo.txStatus;
    *event         = TX_EVENT;
    ret            = 1;

    return ret;
}

static void MacLanAsynScan(void)
{
    uint16_t chan[1] = {0};

    delay_ms(((uint32_t)SysTimer_GetLoadValue() % SCAN_DELAY_MAX) * SCAN_DELAY_UNIT);
    Tk86xxScanChan(gMacInitCfg.basicCfg.freqCfg.list[gMacWorkInfo.nwkStatusInfo.joinInfo.upIdx], SCAN_MODE_5, SCAN_TIMES, chan, 1);
}
