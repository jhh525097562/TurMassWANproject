#ifndef __MAC_MEM_H__
#define __MAC_MEM_H__

#include "mac_api.h"

MacRet MacParamGet(void);
void   MacParamSet(uint8_t wakeupFlag);
void   MacParamClear(void);

#endif
