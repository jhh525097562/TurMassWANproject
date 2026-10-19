#ifndef __AO_RETENTION_H__
#define __AO_RETENTION_H__

#include <stdint.h>

int ao_retention_get(uint8_t *data, uint8_t bytes);
int ao_retention_set(uint8_t *data, uint8_t bytes);

#endif
