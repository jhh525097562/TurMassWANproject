#include <string.h>
#include "mac_test.h"
#include "mac_common.h"

extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;

static MacRet MacInitSendTest(uint32_t freq, MacTxPower txPower);
static MacRet MacInitRcvTest(uint32_t freq, MacTxPower txPower, MacRateMode rateMode);
static MacRet MacInitWanTest(uint32_t freq, MacTxPower txPower, MacRateMode rateMode);

MacRet MacInitTest(void)
{
    if (MAC_SEND_TEST == gMacInitCfg.basicCfg.deviceMode) {
        return MacInitSendTest(gMacInitCfg.basicCfg.freqCfg.list[0], gMacInitCfg.basicCfg.txPower);
    } else if (MAC_RCV_TEST == gMacInitCfg.basicCfg.deviceMode) {
        return MacInitRcvTest(gMacInitCfg.basicCfg.freqCfg.list[0], gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateLen.rateMode);
    } else {
        return MacInitWanTest(gMacInitCfg.basicCfg.freqCfg.list[0], gMacInitCfg.basicCfg.txPower, gMacInitCfg.basicCfg.rateLen.rateMode);
    }
}

uint8_t MacCheckStatusTest(MacStatusEvent *event, MacStatusInfo *info)
{
    Status        status;
    SignalQuality signalQuality;
    if (Tk86xxCheckStatus(&status)) {
        if (SCAN_CHAN_DONE == status.slotIrq) {
            GetScanChanResult();

            return 0;
        } else if (MAC_SEND_TEST == gMacInitCfg.basicCfg.deviceMode) {
            return 0;
        } else {
            if (RX_DONE == status.slotIrq) {
                gMacWorkInfo.rcvDataInfo.len = Tk86xxRcvData(gMacWorkInfo.rcvBuf, sizeof(gMacWorkInfo.rcvBuf), &signalQuality);
                if (gMacWorkInfo.rcvDataInfo.len > 0) {
                    gMacWorkInfo.rcvDataInfo.srcAddr = 0;
                    gMacWorkInfo.rcvDataInfo.dstAddr = 0;
                    gMacWorkInfo.rcvDataInfo.rssi    = signalQuality.rssi;
                    gMacWorkInfo.rcvDataInfo.snr     = signalQuality.snr;
                    gMacWorkInfo.rcvDataInfo.port    = status.slotIdx;
                }
            }
            Tk86xxGetSignalQuality(&signalQuality, NULL);
            info->nwkStatusInfo.bcnInfo.rssi = signalQuality.rssi;
            info->nwkStatusInfo.bcnInfo.snr  = signalQuality.snr;
            info->nwkStatusInfo.bcnInfo.freq = signalQuality.cfo;
            info->slotIrqInfo.slotPeriodCnt  = status.slotPeriodCnt;
            info->slotIrqInfo.slotIdx        = status.slotIdx;
            info->slotIrqInfo.slotIrq        = status.slotIrq;
            *event                           = SLOT_IRQ_EVENT;

            return 1;
        }
    } else {
        return 0;
    }
}

MacRet MacRcvDataTest(MacRcvDataInfo *info)
{
    if (MAC_SEND_TEST == gMacInitCfg.basicCfg.deviceMode) {
        return MAC_FAILED;
    } else {
        if ((info != NULL) && (gMacWorkInfo.rcvDataInfo.len > 0)) {
            info->rssi = gMacWorkInfo.rcvDataInfo.rssi;
            info->snr  = gMacWorkInfo.rcvDataInfo.snr;
            info->len  = gMacWorkInfo.rcvDataInfo.len;
            memcpy(info->data, gMacWorkInfo.rcvBuf, gMacWorkInfo.rcvDataInfo.len);
            gMacWorkInfo.rcvDataInfo.len = 0;

            return MAC_SUCCESS;
        } else {
            return MAC_FAILED;
        }
    }
}

static MacRet MacInitSendTest(uint32_t freq, MacTxPower txPower)
{
    TestCfg testCfg = {
        .singleToneCfg = {freq, txPower},
    };
    if (Tk86xxTestMode(SINGLE_TONE, &testCfg) == API_SUCCESS) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacInitRcvTest(uint32_t freq, MacTxPower txPower, MacRateMode rateMode)
{
    InitCfg initCfg = {
        SYNC, 0, 3, IRQ_LAST_SLOT, {0, 0},
            0
    };
    SlotCfg slotCfg[3];
    for (int i = 0; i < 3; i++) {
        slotCfg[i].slotType  = (i == 0) ? SLOT_BCN : SLOT_DATA;
        slotCfg[i].slotState = SLOT_RX;
        slotCfg[i].freq      = freq;
        slotCfg[i].txPower   = txPower;
        slotCfg[i].rateMode  = rateMode;
        slotCfg[i].byteLen   = (i == 0) ? 0 : 64;
        slotCfg[i].timeLen   = 0;
        slotCfg[i].bcnId     = 0;
    }
    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, 3, slotCfg) == API_SUCCESS)) {
        Tk86xxOpenRadio();

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacInitWanTest(uint32_t freq, MacTxPower txPower, MacRateMode rateMode)
{
    InitCfg initCfg = {
        SYNC_8710, 0, 2, IRQ_LAST_SLOT, {0, 0},
            0
    };
    SlotCfg slotCfg[2];

    memset((uint8_t *)slotCfg, 0, sizeof(SlotCfg) * 2);
    if (MAC_WAN_SEND_TEST == gMacInitCfg.basicCfg.deviceMode) {
        initCfg.addtlFuncMask = 0x8;
    }
    for (int i = 0; i < 2; i++) {
        slotCfg[i].slotType  = (i == 0) ? SLOT_BCN : SLOT_DATA;
        slotCfg[i].slotState = (MAC_WAN_SEND_TEST == gMacInitCfg.basicCfg.deviceMode) ? SLOT_TX : SLOT_RX;
        slotCfg[i].freq      = freq;
        slotCfg[i].txPower   = txPower;
        slotCfg[i].rateMode  = rateMode;
        slotCfg[i].byteLen   = (i == 0) ? 0 : 26;
        slotCfg[i].timeLen   = 0;
        slotCfg[i].bcnId     = 0;
        if (0 == i) {
            if (RATE_MODE_6 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 11776;
            } else if (RATE_MODE_7 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 28928;
            } else if (RATE_MODE_8 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 37376;
            }
        } else {
            if (RATE_MODE_6 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 267168 - 217360;
            } else if (RATE_MODE_7 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 136096 - 111328;
            } else if (RATE_MODE_8 == slotCfg[i].rateMode) {
                slotCfg[i].slotLenOffset = 70560 - 55776;
            }
        }
    }
    if ((Tk86xxInit(&initCfg) == API_SUCCESS) && (Tk86xxSetSlot(0, 2, slotCfg) == API_SUCCESS)) {
        Tk86xxOpenRadio();

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}
