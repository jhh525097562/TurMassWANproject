#ifndef __MAC_WAN_SYNC_H__
#define __MAC_WAN_SYNC_H__

#include "tk86xx_api.h"
#include "mac_api.h"

MacRet  MacInitWanSync(void);
void    MacWanSetRateMode(MacRateMode rateMode);
MacRet  MacCtrlWanSync(MacCtrlType type, void *param);
uint8_t MacCheckStatusWanSync(MacStatusEvent *event, MacStatusInfo *info);
MacRet  MacSendDataWanSync(MacSendDataInfo *info);
MacRet  MacRcvDataWanSync(MacRcvDataInfo *info);
void    MacRestartWanSync(void);

#endif
