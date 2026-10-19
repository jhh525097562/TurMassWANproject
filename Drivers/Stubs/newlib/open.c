/* See LICENSE of license details. */
#include <errno.h>

#include "tk8620_soc.h"

#undef errno
extern int errno;

__WEAK int _open(const char* name, int flags, int mode)
{
    errno = ENOSYS;
    return -1;
}
