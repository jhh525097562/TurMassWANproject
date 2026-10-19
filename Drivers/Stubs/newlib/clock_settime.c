/* See LICENSE of license details. */
#include <errno.h>
#include <time.h>

#include "tk8620_soc.h"

/* Set CLOCK to value TP. */
__WEAK int clock_settime(clockid_t clock_id, const struct timespec* tp)
{
    return -1;
}
