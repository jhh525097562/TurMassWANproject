/* See LICENSE of license details. */
#include <errno.h>

#include "tk8620_soc.h"

#undef errno
extern int errno;

__WEAK int _fork(void)
{
    errno = EAGAIN;
    return -1;
}
