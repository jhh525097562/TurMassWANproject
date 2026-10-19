#ifndef __MAC_AES_H__
#define __MAC_AES_H__

#include <stdint.h>

void createAesNwkSkey(uint8_t *nwkSkey, uint8_t *appKey, uint8_t *appNonce, uint8_t *netId, uint8_t *devNonce);
void createMic(uint8_t *mic, uint8_t *data, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt);
void aesEncrypt(uint8_t *cipher, uint8_t *plain, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt);
void aesDecrypt(uint8_t *plain, uint8_t *cipher, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt);

#endif
