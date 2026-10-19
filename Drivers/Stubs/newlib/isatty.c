/* See LICENSE of license details. */
#include <unistd.h>

#include "tk8620_soc.h"

__WEAK int _isatty(int fd)
{
    return 1;
}
