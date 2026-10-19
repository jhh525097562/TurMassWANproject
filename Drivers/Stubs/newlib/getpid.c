/* See LICENSE of license details. */
#include <errno.h>

#include "tk8620_soc.h"

__WEAK int _getpid(void)
{
    return 1;
}
