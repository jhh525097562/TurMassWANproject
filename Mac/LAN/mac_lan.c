#include "mac_api.h"

#if MAC_ENABLE_LAN
#include "mac_lan.h"
#include "mac_lan_sync.h"
#include "mac_lan_asyn.h"

extern MacInitCfg gMacInitCfg;

MacRet MacInitLan(void)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacInitLanSync();
    } else {
        return MacInitLanAsyn();
    }
}

MacRet MacCtrlLan(MacCtrlType type, void *param)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacCtrlLanSync(type, param);
    } else {
        return MacCtrlLanAsyn(type, param);
    }
}

uint8_t MacCheckStatusLan(MacStatusEvent *event, MacStatusInfo *info)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacCheckStatusLanSync(event, info);
    } else {
        return MacCheckStatusLanAsyn(event, info);
    }
}

MacRet MacSendDataLan(MacSendDataInfo *info)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacSendDataLanSync(info);
    } else {
        return MacSendDataLanAsyn(info);
    }
}

MacRet MacRcvDataLan(MacRcvDataInfo *info)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacRcvDataLanSync(info);
    } else {
        return MacRcvDataLanAsyn(info);
    }
}

void MacRestartLan(void)
{
    if (MAC_LAN_SYNC == gMacInitCfg.basicCfg.deviceMode) {
        return MacRestartLanSync();
    } else {
        return MacRestartLanAsyn();
    }
}

#endif
