#include <stdint.h>
#include <string.h>

static void tea_encrypt_block(uint32_t *v, const uint32_t *k);
static void tea_decrypt_block(uint32_t *v, const uint32_t *k);
static void remain_encrypt(uint8_t *data, uint16_t len, uint8_t *key);
static void remain_decrypt(uint8_t *data, uint16_t len, uint8_t *key);

void teaEncrypt(uint8_t *data, uint16_t len, uint8_t *key)
{
    uint32_t tea_key[4];
    uint16_t tea_num = len / 8;

    for (int i = 0; i < 4; i++) {
        tea_key[i] = *(uint32_t *)&(key[i * 4]);
    }

    for (uint16_t i = 0; i < tea_num; i++) {
        tea_encrypt_block((uint32_t *)&(data[i * 8]), tea_key);
    }

    if (len % 8) {
        remain_encrypt(data + tea_num * 8, len - tea_num * 8, key);
    }
}

void teaDecrypt(uint8_t *data, uint16_t len, uint8_t *key)
{
    uint32_t tea_key[4];
    uint16_t tea_num = len / 8;

    for (int i = 0; i < 4; i++) {
        tea_key[i] = *(uint32_t *)&(key[i * 4]);
    }

    for (uint16_t i = 0; i < tea_num; i++) {
        tea_decrypt_block((uint32_t *)&(data[i * 8]), tea_key);
    }

    if (len % 8) {
        remain_decrypt(data + tea_num * 8, len - tea_num * 8, key);
    }
}

void createTeaNwkSkey(uint8_t *nwkSkey, uint8_t *appKey, uint8_t *appNonce, uint8_t *netId, uint8_t *devNonce)
{
    memset(nwkSkey, 0, 16);
    memcpy(&nwkSkey[1], appNonce, 3);
    memcpy(&nwkSkey[5], netId, 2);
    memcpy(&nwkSkey[7], devNonce, 2);

    teaEncrypt(nwkSkey, 16, appKey);
}

// 加密函数
static void tea_encrypt_block(uint32_t *v, const uint32_t *k)
{
    uint32_t       v0 = v[0], v1 = v[1];
    uint32_t       sum   = 0;
    const uint32_t delta = 0x9E3779B9; // 黄金比例，(sqrt(5)-1)*2^31

    // k[0-3] 是16字节的密钥
    uint32_t k0 = k[0], k1 = k[1], k2 = k[2], k3 = k[3];

    // 加密32轮
    for (int i = 0; i < 32; i++) {
        sum += delta;
        v0 += ((v1 << 4) + k0) ^ (v1 + sum) ^ ((v1 >> 5) + k1);
        v1 += ((v0 << 4) + k2) ^ (v0 + sum) ^ ((v0 >> 5) + k3);
    }

    v[0] = v0;
    v[1] = v1;
}

// 解密函数
static void tea_decrypt_block(uint32_t *v, const uint32_t *k)
{
    uint32_t       v0 = v[0], v1 = v[1];
    uint32_t       sum   = 0xC6EF3720; // delta * 32
    const uint32_t delta = 0x9E3779B9;

    uint32_t k0 = k[0], k1 = k[1], k2 = k[2], k3 = k[3];

    // 解密32轮
    for (int i = 0; i < 32; i++) {
        v1 -= ((v0 << 4) + k2) ^ (v0 + sum) ^ ((v0 >> 5) + k3);
        v0 -= ((v1 << 4) + k0) ^ (v1 + sum) ^ ((v1 >> 5) + k1);
        sum -= delta;
    }

    v[0] = v0;
    v[1] = v1;
}

static void remain_encrypt(uint8_t *data, uint16_t len, uint8_t *key)
{
    uint8_t remain_key[16];

    for (uint8_t i = 0; i < 16; i++) {
        remain_key[i] = key[i] + (i + 1) * i;
    }

    for (uint16_t i = 0; i < len; i++) {
        data[i] = data[i] + remain_key[i * 2] + remain_key[i * 2 + 1] + i;
    }
}

static void remain_decrypt(uint8_t *data, uint16_t len, uint8_t *key)
{
    uint8_t remain_key[16];

    for (uint8_t i = 0; i < 16; i++) {
        remain_key[i] = key[i] + (i + 1) * i;
    }

    for (uint16_t i = 0; i < len; i++) {
        data[i] = data[i] - remain_key[i * 2] - remain_key[i * 2 + 1] - i;
    }
}
