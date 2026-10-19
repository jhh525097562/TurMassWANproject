/* See LICENSE of license details. */
#include <sys/stat.h>
#include <errno.h>

#include "tk8620_soc.h"

#undef errno
extern int errno;

__WEAK int _wait(int* status)
{
    errno = ECHILD;
    return -1;
}
