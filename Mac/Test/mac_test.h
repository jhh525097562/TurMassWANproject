#ifndef __MAC_TEST_H__
#define __MAC_TEST_H__

#include "tk86xx_api.h"
#include "mac_api.h"

MacRet  MacInitTest(void);
uint8_t MacCheckStatusTest(MacStatusEvent *event, MacStatusInfo *info);
MacRet  MacRcvDataTest(MacRcvDataInfo *info);

#endif
