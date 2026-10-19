/* See LICENSE of license details. */
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>

#include "tk8620_soc.h"

__WEAK void* _sbrk(ptrdiff_t incr)
{
    extern char _end[];
    extern char _heap_end[];
    static char* curbrk = _end;

    if ((curbrk + incr < _end) || (curbrk + incr > _heap_end)) {
        return (void*)(-1);
    }

    curbrk += incr;
    return (void*)(curbrk - incr);
}
