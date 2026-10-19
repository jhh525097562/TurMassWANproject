#ifndef __MAC_LAN_ASYN_H__
#define __MAC_LAN_ASYN_H__

#include "tk86xx_api.h"
#include "mac_api.h"

MacRet  MacInitLanAsyn(void);
MacRet  MacCtrlLanAsyn(MacCtrlType type, void *param);
uint8_t MacCheckStatusLanAsyn(MacStatusEvent *event, MacStatusInfo *info);
MacRet  MacSendDataLanAsyn(MacSendDataInfo *info);
MacRet  MacRcvDataLanAsyn(MacRcvDataInfo *info);
void    MacRestartLanAsyn(void);

#endif
