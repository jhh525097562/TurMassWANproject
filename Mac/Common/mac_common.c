#include "tk8620_soc.h"
#include "mac_common.h"
#include "tk_printf.h"

uint8_t  gInitFlag   = 1;
uint8_t  gFreeSlot   = 0;
uint32_t gPrintMask  = 0;
uint32_t gTimeoutMax = 4294967295 / 1000 / 32;

MacInitCfg gMacInitCfg = {0};

MacWorkInfo gMacWorkInfo = {
    .nwkStatusInfo.status                     = NWK_INIT,
    .nwkStatusInfo.bcnInfo.freq               = 0,
    .nwkStatusInfo.bcnInfo.rssi               = 0,
    .nwkStatusInfo.bcnInfo.snr                = 0,
    .nwkStatusInfo.brdInfo.freq               = 0,
    .nwkStatusInfo.brdInfo.rssi               = 0,
    .nwkStatusInfo.brdInfo.snr                = 0,
    .nwkStatusInfo.joinInfo.joinType          = NORMAL_JOIN,
    .nwkStatusInfo.joinInfo.rssi              = 0,
    .nwkStatusInfo.joinInfo.snr               = 0,
    .nwkStatusInfo.joinInfo.addrMode          = ADDR_LONG,
    .nwkStatusInfo.joinInfo.nwkId             = 0,
    .nwkStatusInfo.joinInfo.nwkAddr           = 0,
    .nwkStatusInfoExt.timeoutStartTick        = 0,
    .nwkStatusInfoExt.searchMasterChanIndex   = 0,
    .nwkStatusInfoExt.searchSlaveChanIndex    = 0,
    .nwkStatusInfoExt.searchMasterGatewayFlag = {0},
    .nwkStatusInfoExt.searchMasterChanFlag    = {0},
    .nwkStatusInfoExt.searchSlaveChanFlag     = {0},
    .nwkStatusInfoExt.masterChanNum           = 0,
    .nwkStatusInfoExt.slaveChanNum            = 0,
    .nwkStatusInfoExt.masterChanlist          = {0},
    .nwkStatusInfoExt.slaveChanlist           = {0},
    .nwkStatusInfoExt.changedBrdLen           = 0,
    .nwkStatusInfoExt.searchSetSlot           = {0},
    .nwkStatusInfoExt.searchSetSlotNum        = 0,
    .nwkStatusInfoExt.txLenMax                = 0,
    .nwkStatusInfoExt.deviceNonce             = 0,
    .nwkStatusInfoExt.teaNwkSkey              = {0},
    .nwkStatusInfoExt.aesNwkSkey              = {0},
    .slotNum                                  = 0,
    .upIdxMap                                 = {0},
    .downIdxMap                               = {0},
    .realUpIdx                                = 0,
    .realDownIdx                              = 0,
    .txStatus                                 = TX_IDLE,
    .frameCnt                                 = 0,
    .sendStartTick                            = 0,
    .sendSubPkt                               = {0},
    .sendRetrans                              = {0},
    .sendMic                                  = {0},
    .sendAckReq                               = 0,
    .sendPort                                 = 0,
    .sendDataLen                              = 0,
    .sendBuf                                  = {0},
    .rcvSubBuf                                = {0},
    .rcvDataInfo.dstAddr                      = 0,
    .rcvDataInfo.srcAddr                      = 0,
    .rcvDataInfo.rssi                         = 0,
    .rcvDataInfo.snr                          = 0,
    .rcvDataInfo.port                         = 0,
    .rcvDataInfo.len                          = 0,
    .rcvDataInfo.data                         = 0,
    .rcvFrameCnt                              = 0,
    .rcvSubPkt                                = {0},
    .rcvSubFlag                               = 0,
    .rcvBuf                                   = {0},
    .rcvFinish                                = 0,
    .rcvExtBrdDataInfo.dstAddr                = 0,
    .rcvExtBrdDataInfo.srcAddr                = 0,
    .rcvExtBrdDataInfo.rssi                   = 0,
    .rcvExtBrdDataInfo.snr                    = 0,
    .rcvExtBrdDataInfo.port                   = 0,
    .rcvExtBrdDataInfo.len                    = 0,
    .rcvExtBrdDataInfo.data                   = 0,
    .rcvExtBrdSubPkt                          = {0},
    .rcvExtBrdBuf                             = {0},
    .rcvExtBrdFinish                          = 0,
};

void InitNwkStatusInfo(void)
{
    Tk86xxCloseRadio();
    gMacWorkInfo.nwkStatusInfo.status = NWK_INIT;
    memset(&gMacWorkInfo.nwkStatusInfo.bcnInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.bcnInfo));
    memset(&gMacWorkInfo.nwkStatusInfo.brdInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.brdInfo));
    memset(&gMacWorkInfo.nwkStatusInfo.joinInfo, 0, sizeof(gMacWorkInfo.nwkStatusInfo.joinInfo));
    gMacWorkInfo.nwkStatusInfo.bcnInfo.rssi  = RSSI_INIT;
    gMacWorkInfo.nwkStatusInfo.brdInfo.rssi  = RSSI_INIT;
    gMacWorkInfo.nwkStatusInfo.joinInfo.rssi = RSSI_INIT;
}

void SetSignalQuality(SignalQuality *bcnQuality, SignalQuality *brdQuality, SignalQuality *joinQuality)
{
    if (bcnQuality != NULL) {
        gMacWorkInfo.nwkStatusInfo.bcnInfo.rssi = bcnQuality->rssi;
        gMacWorkInfo.nwkStatusInfo.bcnInfo.snr  = bcnQuality->snr;
    }
    if (brdQuality != NULL) {
        gMacWorkInfo.nwkStatusInfo.brdInfo.rssi = brdQuality->rssi;
        gMacWorkInfo.nwkStatusInfo.brdInfo.snr  = brdQuality->snr;
    }
    if (joinQuality != NULL) {
        gMacWorkInfo.nwkStatusInfo.joinInfo.rssi = joinQuality->rssi;
        gMacWorkInfo.nwkStatusInfo.joinInfo.snr  = joinQuality->snr;
    }
}

void RcvDataInfo(MacPkt *macPkt, SignalQuality *signalQuality)
{
    memcpy(gMacWorkInfo.rcvBuf, macPkt->payload, macPkt->payloadLen);
    gMacWorkInfo.rcvDataInfo.srcAddr = macPkt->frameHeader.srcAddr;
    gMacWorkInfo.rcvDataInfo.dstAddr = macPkt->frameHeader.dstAddr;
    gMacWorkInfo.rcvDataInfo.rssi    = signalQuality->rssi;
    gMacWorkInfo.rcvDataInfo.snr     = signalQuality->snr;
    gMacWorkInfo.rcvDataInfo.port    = macPkt->port;
    gMacWorkInfo.rcvDataInfo.len     = macPkt->payloadLen;
    gMacWorkInfo.rcvFinish           = 1;
}

void GetScanChanResult(void)
{
    int      rssi[TK86XX_SCAN_CHAN_MAX];
    uint16_t rssi_num = Tk86xxGetScanChanResult(rssi, TK86XX_SCAN_CHAN_MAX);
    if (rssi_num > 0) {
        tk_printf("+LISTEN:%d", rssi[0]);
        for (uint16_t i = 1; i < rssi_num; i++) {
            tk_printf(",%d", rssi[i]);
        }
        tk_printf("\r\n");
    }
    Tk86xxCloseRadio();
}

int GetRandIndex(uint8_t *flagList, uint16_t flagLen, uint16_t seed)
{
    uint16_t trueFlagInde = 0;
    uint16_t trueFlagNum  = 0;
    uint16_t rand         = (uint16_t)SysTimer_GetLoadValue() + seed;

    for (int i = 0; i < flagLen; i++) {
        if (flagList[i]) {
            trueFlagNum++;
        }
    }

    if (!trueFlagNum) {
        return -1;
    } else {
        rand = rand % trueFlagNum;
        for (int i = 0; i < flagLen; i++) {
            if (flagList[i]) {
                if (trueFlagInde == rand) {
                    return i;
                } else {
                    trueFlagInde++;
                }
            }
        }
    }

    return -1;
}
