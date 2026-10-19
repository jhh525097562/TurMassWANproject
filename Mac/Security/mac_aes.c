#include <stdint.h>
#include <string.h>

// AES block size
#define AES_BLOCK_SIZE    16

// CMAC specific constants
#define CONST_Rb_128      (0x87)

// Size of the B0 block for CMAC computation
#define MIC_BLOCK_B0_SIZE 16

// AES context structure
typedef struct {
    uint8_t RoundKey[176];
} aes_context_t;

typedef struct {
    aes_context_t AesContext;
    uint8_t       K1[AES_BLOCK_SIZE];
    uint8_t       K2[AES_BLOCK_SIZE];
    uint8_t       X[AES_BLOCK_SIZE];
    uint8_t       Buffer[AES_BLOCK_SIZE];
    uint8_t       BufferLen;
} cmac_context_t;

// S-box
static const uint8_t sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16};

static const uint8_t rcon[11] = {0x8d, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36};

// Key expansion (simplified for AES-128)
static void aes_key_expansion(const uint8_t *key, uint8_t *roundKey)
{
    uint8_t i, j, k;
    uint8_t tempa[4]; // Used for the key expansion core

    // The first round key is the key itself.
    for (i = 0; i < 4; ++i) {
        roundKey[(i * 4) + 0] = key[(i * 4) + 0];
        roundKey[(i * 4) + 1] = key[(i * 4) + 1];
        roundKey[(i * 4) + 2] = key[(i * 4) + 2];
        roundKey[(i * 4) + 3] = key[(i * 4) + 3];
    }

    // All other round keys are found from the previous round keys.
    for (i = 4; i < 44; ++i) // 44 = 4 * (10 + 1) words for AES-128
    {
        {
            k        = (i - 1) * 4;
            tempa[0] = roundKey[k + 0];
            tempa[1] = roundKey[k + 1];
            tempa[2] = roundKey[k + 2];
            tempa[3] = roundKey[k + 3];
        }

        if (i % 4 == 0) {
            // RotWord()
            k        = tempa[0];
            tempa[0] = tempa[1];
            tempa[1] = tempa[2];
            tempa[2] = tempa[3];
            tempa[3] = k;

            // SubWord()
            tempa[0] = sbox[tempa[0]];
            tempa[1] = sbox[tempa[1]];
            tempa[2] = sbox[tempa[2]];
            tempa[3] = sbox[tempa[3]];

            tempa[0] = tempa[0] ^ rcon[i / 4];
        }

        j               = i * 4;
        k               = (i - 4) * 4;
        roundKey[j + 0] = roundKey[k + 0] ^ tempa[0];
        roundKey[j + 1] = roundKey[k + 1] ^ tempa[1];
        roundKey[j + 2] = roundKey[k + 2] ^ tempa[2];
        roundKey[j + 3] = roundKey[k + 3] ^ tempa[3];
    }
}

// AddRoundKey
static void aes_add_round_key(uint8_t round, uint8_t state[][4], const uint8_t *roundKey)
{
    uint8_t i, j;

    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            state[j][i] ^= roundKey[(round * 16) + (i * 4) + j];
        }
    }
}

// SubBytes
static void aes_sub_bytes(uint8_t state[][4])
{
    uint8_t i, j;

    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            state[j][i] = sbox[state[j][i]];
        }
    }
}

// ShiftRows
static void aes_shift_rows(uint8_t state[][4])
{
    uint8_t temp;

    // Rotate first row 1 columns to left
    temp        = state[1][0];
    state[1][0] = state[1][1];
    state[1][1] = state[1][2];
    state[1][2] = state[1][3];
    state[1][3] = temp;

    // Rotate second row 2 columns to left
    temp        = state[2][0];
    state[2][0] = state[2][2];
    state[2][2] = temp;
    temp        = state[2][1];
    state[2][1] = state[2][3];
    state[2][3] = temp;

    // Rotate third row 3 columns to left
    temp        = state[3][0];
    state[3][0] = state[3][3];
    state[3][3] = state[3][2];
    state[3][2] = state[3][1];
    state[3][1] = temp;
}

// xtime is multiplication by x in GF(2^8)
static uint8_t xtime(uint8_t x)
{
    return ((x << 1) ^ (((x >> 7) & 1) * 0x1b));
}

// MixColumns
static void aes_mix_columns(uint8_t state[][4])
{
    uint8_t i;
    uint8_t Tmp, Tm, t;

    for (i = 0; i < 4; ++i) {
        t   = state[0][i];
        Tmp = state[0][i] ^ state[1][i] ^ state[2][i] ^ state[3][i];
        Tm  = state[0][i] ^ state[1][i];
        Tm  = xtime(Tm);
        state[0][i] ^= Tm ^ Tmp;
        Tm = state[1][i] ^ state[2][i];
        Tm = xtime(Tm);
        state[1][i] ^= Tm ^ Tmp;
        Tm = state[2][i] ^ state[3][i];
        Tm = xtime(Tm);
        state[2][i] ^= Tm ^ Tmp;
        Tm = state[3][i] ^ t;
        Tm = xtime(Tm);
        state[3][i] ^= Tm ^ Tmp;
    }
}

// AES Cipher (encrypts a single 16-byte block)
static void aes_cipher(uint8_t state[][4], const uint8_t *roundKey)
{
    uint8_t round = 0;

    // Add the First round key to the state before starting the rounds.
    aes_add_round_key(0, state, roundKey);

    // There will be 10 rounds. (Nr=10 for 128-bit key)
    for (round = 1; round < 10; ++round) {
        aes_sub_bytes(state);
        aes_shift_rows(state);
        aes_mix_columns(state);
        aes_add_round_key(round, state, roundKey);
    }

    // The last round is special:
    aes_sub_bytes(state);
    aes_shift_rows(state);
    aes_add_round_key(10, state, roundKey);
}

// Public AES encrypt function
static void aes_encrypt(const uint8_t *input, uint8_t *output, const aes_context_t *ctx)
{
    uint8_t state[4][4];
    uint8_t i, j;

    // Copy input to state array
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            state[j][i] = input[(i * 4) + j];
        }
    }

    aes_cipher(state, ctx->RoundKey);

    // Copy state to output array
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            output[(i * 4) + j] = state[j][i];
        }
    }
}

// Public AES set key function
static void aes_set_key(const uint8_t *key, aes_context_t *ctx)
{
    aes_key_expansion(key, ctx->RoundKey);
}

// Public convenience function to encrypt a block directly with a key
void aes_encrypt_block(const uint8_t *key, const uint8_t *input, uint8_t *output)
{
    aes_context_t aes_ctx;

    // Set the key
    aes_set_key(key, &aes_ctx);

    // Encrypt the block
    aes_encrypt(input, output, &aes_ctx);
}

// Helper function: XOR two blocks
static void xor_block(uint8_t *dst, const uint8_t *src1, const uint8_t *src2)
{
    for (int i = 0; i < AES_BLOCK_SIZE; ++i) {
        dst[i] = src1[i] ^ src2[i];
    }
}

// Helper function: Left shift block by 1 bit
static void left_shift_block(uint8_t *block)
{
    uint8_t carry = 0;

    for (int i = AES_BLOCK_SIZE - 1; i >= 0; --i) {
        uint8_t next_carry = (block[i] & 0x80) ? 1 : 0;
        block[i]           = (block[i] << 1) | carry;
        carry              = next_carry;
    }
}

// Helper function: Generate subkeys K1 and K2
static void generate_subkeys(cmac_context_t *ctx)
{
    uint8_t L[AES_BLOCK_SIZE] = {0};

    // Encrypt the zero block to get L
    aes_encrypt(L, L, &ctx->AesContext);

    // Calculate K1
    memcpy(ctx->K1, L, AES_BLOCK_SIZE);
    left_shift_block(ctx->K1);
    if (L[0] & 0x80) {
        ctx->K1[AES_BLOCK_SIZE - 1] ^= CONST_Rb_128;
    }

    // Calculate K2
    memcpy(ctx->K2, ctx->K1, AES_BLOCK_SIZE);
    left_shift_block(ctx->K2);
    if (ctx->K1[0] & 0x80) {
        ctx->K2[AES_BLOCK_SIZE - 1] ^= CONST_Rb_128;
    }
}

// Initialize CMAC context
static void cmac_init(cmac_context_t *ctx)
{
    memset(ctx->X, 0, AES_BLOCK_SIZE);
    memset(ctx->Buffer, 0, AES_BLOCK_SIZE);
    ctx->BufferLen = 0;
}

// Set CMAC key
static void cmac_set_key(cmac_context_t *ctx, const uint8_t *key)
{
    aes_set_key(key, &ctx->AesContext);
    generate_subkeys(ctx);
}

// Update CMAC with message data
static void cmac_update(cmac_context_t *ctx, const uint8_t *msg, uint16_t msgLen)
{
    uint16_t       len = msgLen;
    const uint8_t *ptr = msg;

    // Process any buffered data from previous update
    if (ctx->BufferLen > 0) {
        uint16_t needed = AES_BLOCK_SIZE - ctx->BufferLen;
        if (len >= needed) {
            memcpy(ctx->Buffer + ctx->BufferLen, ptr, needed);
            xor_block(ctx->X, ctx->X, ctx->Buffer);
            aes_encrypt(ctx->X, ctx->X, &ctx->AesContext);
            ptr += needed;
            len -= needed;
            ctx->BufferLen = 0;
        } else {
            memcpy(ctx->Buffer + ctx->BufferLen, ptr, len);
            ctx->BufferLen += len;
            return; // Not enough data for a full block yet
        }
    }

    // Process full blocks
    while (len > AES_BLOCK_SIZE) {
        xor_block(ctx->X, ctx->X, ptr);
        aes_encrypt(ctx->X, ctx->X, &ctx->AesContext);
        ptr += AES_BLOCK_SIZE;
        len -= AES_BLOCK_SIZE;
    }

    // Buffer remaining partial block
    if (len > 0) {
        memcpy(ctx->Buffer, ptr, len);
        ctx->BufferLen = len;
    }
}

// Finalize CMAC computation
static void cmac_final(uint8_t *mac, cmac_context_t *ctx)
{
    uint8_t  final_block[AES_BLOCK_SIZE];
    uint8_t *subkey;

    if (ctx->BufferLen == AES_BLOCK_SIZE) {
        // Last block is complete
        subkey = ctx->K1;
        memcpy(final_block, ctx->Buffer, AES_BLOCK_SIZE);
    } else {
        // Last block is incomplete, needs padding
        subkey = ctx->K2;
        memcpy(final_block, ctx->Buffer, ctx->BufferLen);
        final_block[ctx->BufferLen] = 0x80; // Pad with 1 followed by 0s
        memset(final_block + ctx->BufferLen + 1, 0, AES_BLOCK_SIZE - ctx->BufferLen - 1);
    }

    xor_block(final_block, final_block, subkey);
    xor_block(ctx->X, ctx->X, final_block);
    aes_encrypt(ctx->X, mac, &ctx->AesContext);

    // Reset context (optional, good practice)
    memset(ctx, 0, sizeof(cmac_context_t));
}

void createAesNwkSkey(uint8_t *nwkSkey, uint8_t *appKey, uint8_t *appNonce, uint8_t *netId, uint8_t *devNonce)
{
    uint8_t buf[16] = {0};

    buf[0] = 0x01;
    memcpy(&buf[1], appNonce, 3);
    memcpy(&buf[4], netId, 2);
    memcpy(&buf[7], devNonce, 2);

    aes_encrypt_block(appKey, buf, nwkSkey);
}

void createMic(uint8_t *mic, uint8_t *data, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt)
{
    // Build the B0 block
    uint8_t b0_block[MIC_BLOCK_B0_SIZE] = {0};

    b0_block[0] = 0x49;
    b0_block[5] = dir;
    memcpy(b0_block + 6, addr, 2);        // DevAddr
    b0_block[10] = fCnt;                  // FCnt LSB
    b0_block[15] = (uint8_t)(len & 0xFF); // Message length LSB

    // Compute CMAC using the locally implemented functions
    cmac_context_t cmac_ctx;
    uint8_t        cmac_result[AES_BLOCK_SIZE]; // CMAC result is 16 bytes

    cmac_init(&cmac_ctx);
    cmac_set_key(&cmac_ctx, key);
    cmac_update(&cmac_ctx, b0_block, MIC_BLOCK_B0_SIZE);
    cmac_update(&cmac_ctx, data, len);
    cmac_final(cmac_result, &cmac_ctx);

    mic[0] = cmac_result[0];
    mic[1] = cmac_result[1];
}

void aesEncrypt(uint8_t *cipher, uint8_t *plain, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt)
{
    uint8_t turn              = (len % AES_BLOCK_SIZE) ? (len / AES_BLOCK_SIZE + 1) : (len / AES_BLOCK_SIZE);
    uint8_t a[AES_BLOCK_SIZE] = {0};
    uint8_t s[AES_BLOCK_SIZE] = {0};
    uint8_t b[AES_BLOCK_SIZE] = {0};

    a[0]  = 0x01;
    a[5]  = dir;
    a[10] = fCnt;
    memcpy(&a[6], addr, 2);

    for (uint8_t i = 0; i < turn; i++) {
        if (i < turn - 1) {
            memcpy(b, &plain[i * AES_BLOCK_SIZE], AES_BLOCK_SIZE);
        } else {
            memcpy(b, &plain[i * AES_BLOCK_SIZE], len - (i * AES_BLOCK_SIZE));
        }
        a[15] = i + 1;
        aes_encrypt_block(key, a, s);
        for (uint8_t j = 0; j < AES_BLOCK_SIZE; j++) {
            b[j] = b[j] ^ s[j];
        }
        if (i < turn - 1) {
            memcpy(&cipher[i * AES_BLOCK_SIZE], b, AES_BLOCK_SIZE);
        } else {
            memcpy(&cipher[i * AES_BLOCK_SIZE], b, len - (i * AES_BLOCK_SIZE));
        }
    }
}

void aesDecrypt(uint8_t *plain, uint8_t *cipher, uint16_t len, uint8_t *key, uint8_t dir, uint8_t *addr, uint8_t fCnt)
{
    aesEncrypt(plain, cipher, len, key, dir, addr, fCnt);
}
