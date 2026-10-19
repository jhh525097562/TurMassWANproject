#ifndef __MAC_LAN_H__
#define __MAC_LAN_H__

#include "tk86xx_api.h"
#include "mac_api.h"

MacRet  MacInitLan(void);
MacRet  MacCtrlLan(MacCtrlType type, void *param);
uint8_t MacCheckStatusLan(MacStatusEvent *event, MacStatusInfo *info);
MacRet  MacSendDataLan(MacSendDataInfo *info);
MacRet  MacRcvDataLan(MacRcvDataInfo *info);
void    MacRestartLan(void);

#endif
