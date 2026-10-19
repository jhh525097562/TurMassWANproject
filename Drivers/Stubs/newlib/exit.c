/* See LICENSE of license details. */
#include <stddef.h>

#include "tk8620_soc.h"

__WEAK void* __dso_handle = NULL;

__WEAK void _exit(int fd)
{
    while (1) {
        __WFI();
    }
}
