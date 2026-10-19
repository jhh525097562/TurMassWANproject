#ifndef __MAC_LAN_SYNC_H__
#define __MAC_LAN_SYNC_H__

#include "tk86xx_api.h"
#include "mac_api.h"

MacRet  MacInitLanSync(void);
MacRet  MacCtrlLanSync(MacCtrlType type, void *param);
uint8_t MacCheckStatusLanSync(MacStatusEvent *event, MacStatusInfo *info);
MacRet  MacSendDataLanSync(MacSendDataInfo *info);
MacRet  MacRcvDataLanSync(MacRcvDataInfo *info);
void    MacRestartLanSync(void);

#endif
