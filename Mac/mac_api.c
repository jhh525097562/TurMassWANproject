/**
 * @file         mac.c
 * @brief
 * @version      v0.1
 * @author
 * @date         2025-04-01
 *
 * @copyright Copyright (c) 2025 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * Change Logs:
 * Date           Author          Notes
 * 2025-04-01                     first implementation
 */

#include <stdlib.h>
#include <string.h>
#include "tk8620_soc.h"
#include "tk86xx_api.h"
#include "mac_lan.h"
#include "mac_wan_sync.h"
#include "mac_test.h"
#include "mac_common.h"
#include "mac_parser.h"
#include "tk_printf.h"

extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;
extern uint32_t    gPrintMask;
extern uint32_t    gMacPrintMask;
extern int         gRssiOffset;

static MacRet MacSetDeviceMode(void *param);
static MacRet MacSetDeviceEUI(void *param);
static MacRet MacSetFreqCfg(void *param);
static MacRet MacSetFreqSlot(void *param);
static MacRet MacSetTxPower(void *param);
static MacRet MacSetRateMode(void *param);
static MacRet MacSetPolicyCfg(void *param);
static MacRet MacSetSecurityCfg(void *param);
static MacRet MacSetPowerCtrl(void *param);
static MacRet MacSetRateCtrl(void *param);
static MacRet MacSetSleepCfg(void *param);
static MacRet MacSetOffsetFreq(void *param);
static MacRet MacSetOffsetPower(void *param);
static MacRet MacSetAllPowerOffset(void *param);
static void   MacGetOffsetFreq(void *param);
static void   MacGetOffsetPower(void *param);
static void   MacGetAllPowerOffset(void *param);

static MacVerInfo sVerInfo = {3, 0, 10};

MacRet MacInit(MacInitCfg *macInitCfg)
{
    for (int i = 0; i < macInitCfg->basicCfg.freqCfg.num; i++) {
        if ((macInitCfg->basicCfg.freqCfg.list[i] < FREQ_MIN) || (macInitCfg->basicCfg.freqCfg.list[i] > FREQ_MAX)) {
            tk_printf("+FREQ_ERROR:%d,%u\r\n", i, macInitCfg->basicCfg.freqCfg.list[i]);

            return MAC_FAILED;
        }
    }
    memcpy(&gMacInitCfg, macInitCfg, sizeof(MacInitCfg));
    gRssiOffset                       = gMacInitCfg.advancedCfg.rssiOffset;
    gMacWorkInfo.nwkStatusInfo.status = NWK_INIT;
    srand(*(uint32_t *)gMacInitCfg.basicCfg.deviceEUI + SysTimer_GetLoadValue());

    if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
        return MacInitLan();
    } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        return MacInitWanSync();
    } else {
        return MacInitTest();
    }
}

MacRet MacSet(MacParamType type, void *param)
{
    switch (type) {
        case DEVICE_MODE: {
            return MacSetDeviceMode(param);
        }
        case DEVICE_EUI: {
            return MacSetDeviceEUI(param);
        }
        case FREQ_CFG: {
            return MacSetFreqCfg(param);
        }
        case FREQ_SLOT: {
            return MacSetFreqSlot(param);
        }
        case TX_POWER: {
            return MacSetTxPower(param);
        }
        case RATE_MODE: {
            return MacSetRateMode(param);
        }
        case SEND_POLICY_CFG: {
            return MacSetPolicyCfg(param);
        }
        case SECURITY_CFG: {
            return MacSetSecurityCfg(param);
        }
        case POWER_CTRL: {
            return MacSetPowerCtrl(param);
        }
        case RATE_CTRL: {
            return MacSetRateCtrl(param);
        }
        case SLEEP_CFG: {
            return MacSetSleepCfg(param);
        }
        case TIMEOUT_CFG: {
            memcpy(&gMacInitCfg.advancedCfg.timeoutCfg, (uint8_t *)param, sizeof(MacTimeoutCfg));

            return MAC_SUCCESS;
        }
        case JOIN_THR: {
            memcpy(&gMacInitCfg.advancedCfg.joinThr, (uint8_t *)param, sizeof(JoinThr));

            return MAC_SUCCESS;
        }
        case OFFSET_FREQ: {
            return MacSetOffsetFreq(param);
        }
        case OFFSET_POWER: {
            return MacSetOffsetPower(param);
        }
        case ALL_POWER_OFFSET: {
            return MacSetAllPowerOffset(param);
        }
        case OFFSET_RSSI: {
            gMacInitCfg.advancedCfg.rssiOffset = *(int *)param;
            gRssiOffset                        = gMacInitCfg.advancedCfg.rssiOffset;

            return MAC_SUCCESS;
        }
        case WRITE_REG: {
            Tk86xxSetReg(((uint32_t *)param)[0], ((uint32_t *)param)[1]);

            return MAC_SUCCESS;
        }
        default: {
            tk_printf("+SET_TYPE_ERROR:%d\r\n", type);

            return MAC_FAILED;
        }
    }
}

MacRet MacGet(MacParamType type, void *param)
{
    switch (type) {
        case DEVICE_MODE: {
            *(MacDeviceMode *)param = gMacInitCfg.basicCfg.deviceMode;
            break;
        }
        case DEVICE_EUI: {
            memcpy((uint8_t *)param, gMacInitCfg.basicCfg.deviceEUI, sizeof(gMacInitCfg.basicCfg.deviceEUI));
            break;
        }
        case FREQ_CFG: {
            memcpy((uint8_t *)param, &gMacInitCfg.basicCfg.freqCfg, sizeof(MacFreqCfg));
            break;
        }
        case FREQ_SLOT: {
            memcpy((uint8_t *)param, &gMacInitCfg.basicCfg.freqSlot, sizeof(MacFreqSlot));
            break;
        }
        case TX_POWER: {
            *(MacTxPower *)param = gMacInitCfg.basicCfg.txPower;
            break;
        }
        case RATE_MODE: {
            memcpy((uint8_t *)param, &gMacInitCfg.basicCfg.rateLen, sizeof(MacRateLen));
            break;
        }
        case SEND_POLICY_CFG: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.sendPolicyCfg, sizeof(SendPolicyCfg));
            break;
        }
        case SECURITY_CFG: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.securityCfg, sizeof(SecurityCfg));
            break;
        }
        case POWER_CTRL: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.powerCtrl, sizeof(PowerCtrl));
            break;
        }
        case RATE_CTRL: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.rateCtrl, sizeof(RateCtrl));
            break;
        }
        case SLEEP_CFG: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.sleepCfg, sizeof(MacSleepCfg));
            break;
        }
        case TIMEOUT_CFG: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.timeoutCfg, sizeof(MacTimeoutCfg));
            break;
        }
        case JOIN_THR: {
            memcpy((uint8_t *)param, &gMacInitCfg.advancedCfg.joinThr, sizeof(JoinThr));
            break;
        }
        case VERSION: {
            memcpy((uint8_t *)param, &sVerInfo, sizeof(MacVerInfo));
            break;
        }
        case BOOT_MODE: {
            uint8_t mode;
            Tk86xxGetBootMode(&mode);
            *(uint8_t *)param = mode;
            break;
        }
        case SLOT_PERIOD_LEN: {
            ChipInfo info;
            Tk86xxGetChipInfo(&info);
            *(uint32_t *)param = info.slotPeriodLen * gMacWorkInfo.nwkStatusInfo.joinInfo.tddNum;
            break;
        }
        case NWK_STATUS_INFO: {
            memcpy((uint8_t *)param, &gMacWorkInfo.nwkStatusInfo, sizeof(NwkStatusInfo));
            break;
        }
        case TX_STATUS: {
            *(TxStatus *)param = gMacWorkInfo.txStatus;
            break;
        }
        case OFFSET_FREQ: {
            MacGetOffsetFreq(param);
            break;
        }
        case OFFSET_POWER: {
            MacGetOffsetPower(param);
            break;
        }
        case ALL_POWER_OFFSET: {
            MacGetAllPowerOffset(param);
            break;
        }
        case OFFSET_RSSI: {
            *(int *)param = gMacInitCfg.advancedCfg.rssiOffset;
            break;
        }
        default: {
            tk_printf("+GET_TYPE_ERROR:%d\r\n", type);

            return MAC_FAILED;
        }
    }

    return MAC_SUCCESS;
}

MacRet MacCtrl(MacCtrlType type, void *param)
{
    switch (type) {
        case ENTER_SLEEP: {
            if (Tk86xxSleep((SleepCfg *)&gMacInitCfg.advancedCfg.sleepCfg) == API_SUCCESS) {
                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        }
        case LISTEN: {
            if (Tk86xxScanChan(((MacListenInfo *)param)->freq, ((MacListenInfo *)param)->scanMode, ((MacListenInfo *)param)->times,
                               ((MacListenInfo *)param)->chan, ((MacListenInfo *)param)->chanNum) == API_SUCCESS) {
                if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
                    gMacWorkInfo.nwkStatusInfo.status = NWK_INIT;
                }

                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        }
        case CASCADE_SYNC: {
            if ((param != NULL) && (((MacCascadeSyncInfo *)param)->pinIdx <= 7) &&
                (((MacCascadeSyncInfo *)param)->type >= MAC_CASCADE_IN_EN) && (((MacCascadeSyncInfo *)param)->type <= MAC_CASCADE_OUT_DIS)) {
                if (Tk86xxCascadeSync(((MacCascadeSyncInfo *)param)->pinIdx, ((MacCascadeSyncInfo *)param)->type) == API_SUCCESS) {
                    return MAC_SUCCESS;
                } else {
                    return MAC_FAILED;
                }
            } else {
                return MAC_FAILED;
            }
        }
        case OTA_FLASH: {
            Tk86xxOtaFlashWrite(((MacOtaFlashInfo *)param)->addr, ((MacOtaFlashInfo *)param)->data, ((MacOtaFlashInfo *)param)->len);

            return MAC_SUCCESS;
        }
        case OTA_START: {
            VerInfo verInfo;
            verInfo.verStatus           = VERSION_PENDING;
            verInfo.crc                 = ((MacOtaStartInfo *)param)->crc;
            verInfo.verLen              = ((MacOtaStartInfo *)param)->verLen;
            verInfo.updateVerNum.majVer = ((MacOtaStartInfo *)param)->majVer;
            verInfo.updateVerNum.minVer = ((MacOtaStartInfo *)param)->minVer;
            verInfo.updateVerNum.revVer = ((MacOtaStartInfo *)param)->revVer;

            if (Tk86xxOtaStatusCtrl(&verInfo) == API_SUCCESS) {
                return MAC_SUCCESS;
            } else {
                return MAC_FAILED;
            }
        }
        case PHY_LOG: {
            TestCfg test_cfg = {.singleToneCfg.freq = *(uint32_t *)param};
            Tk86xxTestMode(0x10, &test_cfg);

            return MAC_SUCCESS;
        }
        case MAC_LOG: {
            gPrintMask    = *(uint32_t *)param;
            gMacPrintMask = *(uint32_t *)param;

            return MAC_SUCCESS;
        }
        default: {
            if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
                return MacCtrlLan(type, param);
            } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
                return MacCtrlWanSync(type, param);
            } else {
                tk_printf("+DEVICE_MODE_ERROR:%d\r\n", gMacInitCfg.basicCfg.deviceMode);

                return MAC_FAILED;
            }
        }
    }
}

uint8_t MacCheckStatus(MacStatusEvent *event, MacStatusInfo *info)
{
    if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
        return MacCheckStatusLan(event, info);
    } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        return MacCheckStatusWanSync(event, info);
    } else {
        return MacCheckStatusTest(event, info);
    }
}

MacRet MacSendData(MacSendDataInfo *info)
{
    if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
        return MacSendDataLan(info);
    } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        return MacSendDataWanSync(info);
    } else {
        tk_printf("+DEVICE_MODE_ERROR:%d\r\n", gMacInitCfg.basicCfg.deviceMode);

        return MAC_FAILED;
    }
}

MacRet MacRcvData(MacRcvDataInfo *info)
{
    if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
        return MacRcvDataLan(info);
    } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        return MacRcvDataWanSync(info);
    } else {
        return MacRcvDataTest(info);
    }
}

void MacRestart(void)
{
    if ((gMacInitCfg.basicCfg.deviceMode >= MAC_LAN_SYNC) && (gMacInitCfg.basicCfg.deviceMode <= MAC_LAN_ASYN)) {
        MacRestartLan();
    } else if ((gMacInitCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) && (gMacInitCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        MacRestartWanSync();
    } else {
        MacInit(&gMacInitCfg);
    }
}

static MacRet MacSetDeviceMode(void *param)
{
    if (*(MacDeviceMode *)param <= MAC_WAN_SYNC_C) {
        if (gMacInitCfg.basicCfg.deviceMode != *(MacDeviceMode *)param) {
            gMacInitCfg.basicCfg.deviceMode = *(MacDeviceMode *)param;

            return MacInit(&gMacInitCfg);
        } else {
            MacRestart();

            return MAC_SUCCESS;
        }
    } else {
        gMacInitCfg.basicCfg.deviceMode = *(MacDeviceMode *)param;

        return MacInit(&gMacInitCfg);
    }
}

static MacRet MacSetDeviceEUI(void *param)
{
    if (memcmp(gMacInitCfg.basicCfg.deviceEUI, (uint8_t *)param, sizeof(gMacInitCfg.basicCfg.deviceEUI))) {
        memcpy(gMacInitCfg.basicCfg.deviceEUI, (uint8_t *)param, sizeof(gMacInitCfg.basicCfg.deviceEUI));

        return MacInit(&gMacInitCfg);
    } else {
        MacRestart();

        return MAC_SUCCESS;
    }
}

static MacRet MacSetFreqCfg(void *param)
{
    for (int i = 0; i < ((MacFreqCfg *)param)->num; i++) {
        if ((((MacFreqCfg *)param)->list[i] < FREQ_MIN) || (((MacFreqCfg *)param)->list[i] > FREQ_MAX)) {
            tk_printf("+FREQ_ERROR:%d,%u\r\n", i, ((MacFreqCfg *)param)->list[i]);

            return MAC_FAILED;
        }
    }
    if ((gMacInitCfg.basicCfg.freqCfg.num != ((MacFreqCfg *)param)->num) ||
        (memcmp(gMacInitCfg.basicCfg.freqCfg.list, ((MacFreqCfg *)param)->list, ((MacFreqCfg *)param)->num * 4))) {
        gMacInitCfg.basicCfg.freqCfg.num = ((MacFreqCfg *)param)->num;
        memcpy(gMacInitCfg.basicCfg.freqCfg.list, ((MacFreqCfg *)param)->list, ((MacFreqCfg *)param)->num * 4);
        for (int i = ((MacFreqCfg *)param)->num; i < sizeof(gMacInitCfg.basicCfg.freqCfg.list) / 4; i++) {
            gMacInitCfg.basicCfg.freqCfg.list[i] = 0;
        }
    }

    return MAC_SUCCESS;
}

static MacRet MacSetFreqSlot(void *param)
{
    if (memcmp(&gMacInitCfg.basicCfg.freqSlot, (MacFreqSlot *)param, sizeof(MacFreqSlot))) {
        memcpy(&gMacInitCfg.basicCfg.freqSlot, (MacFreqSlot *)param, sizeof(MacFreqSlot));
        if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
            return MacInit(&gMacInitCfg);
        } else {
            return MAC_SUCCESS;
        }
    } else {
        MacRestart();

        return MAC_SUCCESS;
    }
}

static MacRet MacSetTxPower(void *param)
{
    if (gMacInitCfg.basicCfg.txPower != *(MacTxPower *)param) {
        gMacInitCfg.basicCfg.txPower = *(MacTxPower *)param;
    }
    MacRestart();

    return MAC_SUCCESS;
}

static MacRet MacSetRateMode(void *param)
{
    if (memcmp(&gMacInitCfg.basicCfg.rateLen, (uint8_t *)param, sizeof(MacRateLen))) {
        memcpy(&gMacInitCfg.basicCfg.rateLen, (uint8_t *)param, sizeof(MacRateLen));

        return MacInit(&gMacInitCfg);
    } else {
        MacRestart();

        return MAC_SUCCESS;
    }
}

static MacRet MacSetPolicyCfg(void *param)
{
    if (memcmp(&gMacInitCfg.advancedCfg.sendPolicyCfg, (uint8_t *)param, sizeof(SendPolicyCfg))) {
        memcpy(&gMacInitCfg.advancedCfg.sendPolicyCfg, (uint8_t *)param, sizeof(SendPolicyCfg));
    }
    MacRestart();

    return MAC_SUCCESS;
}

static MacRet MacSetSecurityCfg(void *param)
{
    if (memcmp(&gMacInitCfg.advancedCfg.securityCfg, (uint8_t *)param, sizeof(SecurityCfg))) {
        memcpy(&gMacInitCfg.advancedCfg.securityCfg, (uint8_t *)param, sizeof(SecurityCfg));

        return MacInit(&gMacInitCfg);
    } else {
        MacRestart();

        return MAC_SUCCESS;
    }
}

static MacRet MacSetPowerCtrl(void *param)
{
    if (memcmp(&gMacInitCfg.advancedCfg.powerCtrl, (uint8_t *)param, sizeof(PowerCtrl))) {
        memcpy(&gMacInitCfg.advancedCfg.powerCtrl, (uint8_t *)param, sizeof(PowerCtrl));
    }
    MacRestart();

    return MAC_SUCCESS;
}

static MacRet MacSetRateCtrl(void *param)
{
    if (memcmp(&gMacInitCfg.advancedCfg.rateCtrl, (uint8_t *)param, sizeof(RateCtrl))) {
        memcpy(&gMacInitCfg.advancedCfg.rateCtrl, (uint8_t *)param, sizeof(RateCtrl));
    }
    MacRestart();

    return MAC_SUCCESS;
}

static MacRet MacSetSleepCfg(void *param)
{
    if (memcmp(&gMacInitCfg.advancedCfg.sleepCfg, (uint8_t *)param, sizeof(MacSleepCfg))) {
        memcpy(&gMacInitCfg.advancedCfg.sleepCfg, (uint8_t *)param, sizeof(MacSleepCfg));
    }
    MacRestart();

    return MAC_SUCCESS;
}

static MacRet MacSetOffsetFreq(void *param)
{
    ICTCtrlCfg ctrlCfg;

    ctrlCfg.freqOffsetCfg.offset = *(int *)param;
    ctrlCfg.freqOffsetCfg.freq   = gMacInitCfg.basicCfg.freqCfg.list[0];
    if (!Tk86xxICTCtrl(SET_FREQ_OFFSET, &ctrlCfg)) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacSetOffsetPower(void *param)
{
    ICTCtrlCfg ctrlCfg;

    ctrlCfg.powerOffsetCfg.offset = *(int *)param;
    if (!Tk86xxICTCtrl(SET_MAX_POWER_OFFSET, &ctrlCfg)) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static MacRet MacSetAllPowerOffset(void *param)
{
    ICTCtrlCfg ctrlCfg;

    for (int i = 0; i < 61; i++) {
        ctrlCfg.powerTable[i][0] = ((UINT16 *)param)[i * 3];
        ctrlCfg.powerTable[i][1] = ((UINT16 *)param)[i * 3 + 1];
        ctrlCfg.powerTable[i][2] = ((UINT16 *)param)[i * 3 + 2];
    }
    if (!Tk86xxICTCtrl(SET_ALL_POWER_OFFSET, &ctrlCfg)) {
        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

static void MacGetOffsetFreq(void *param)
{
    ICTCtrlCfg ctrlCfg;

    if (!Tk86xxICTCtrl(GET_FREQ_OFFSET, &ctrlCfg)) {
        *(int *)param = ctrlCfg.freqOffsetCfg.offset;
    } else {
        *(int *)param = 0;
    }
}

static void MacGetOffsetPower(void *param)
{
    ICTCtrlCfg ctrlCfg;

    if (!Tk86xxICTCtrl(GET_MAX_POWER_OFFSET, &ctrlCfg)) {
        *(int *)param = ctrlCfg.powerOffsetCfg.offset;
    } else {
        *(int *)param = 0;
    }
}

static void MacGetAllPowerOffset(void *param)
{
    ICTCtrlCfg ctrlCfg;

    Tk86xxICTCtrl(GET_ALL_POWER_OFFSET, &ctrlCfg);
    for (int i = 0; i < 61; i++) {
        ((UINT16 *)param)[i * 3]     = ctrlCfg.powerTable[i][0];
        ((UINT16 *)param)[i * 3 + 1] = ctrlCfg.powerTable[i][1];
        ((UINT16 *)param)[i * 3 + 2] = ctrlCfg.powerTable[i][2];
    }
}
