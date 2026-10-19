/* See LICENSE of license details. */
#include <errno.h>

#include "tk8620_soc.h"

#undef errno
extern int errno;

__attribute__((used))
__WEAK int _close(int fd)
{
    errno = EBADF;
    return -1;
}
