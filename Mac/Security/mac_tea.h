#ifndef __MAC_TEA_H__
#define __MAC_TEA_H__

#include <stdint.h>

void createTeaNwkSkey(uint8_t *nwkSkey, uint8_t *appKey, uint8_t *appNonce, uint8_t *netId, uint8_t *devNonce);
void teaEncrypt(uint8_t *data, uint16_t len, uint8_t *key);
void teaDecrypt(uint8_t *data, uint16_t len, uint8_t *key);

#endif
