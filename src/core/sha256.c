#include "core/sha256.h"
#include <string.h>

static const uint32_t k_sha256_constants[SHA256_ROUNDS_COUNT] = {
    SHA256_K_00, SHA256_K_01, SHA256_K_02, SHA256_K_03,
    SHA256_K_04, SHA256_K_05, SHA256_K_06, SHA256_K_07,
    SHA256_K_08, SHA256_K_09, SHA256_K_10, SHA256_K_11,
    SHA256_K_12, SHA256_K_13, SHA256_K_14, SHA256_K_15,
    SHA256_K_16, SHA256_K_17, SHA256_K_18, SHA256_K_19,
    SHA256_K_20, SHA256_K_21, SHA256_K_22, SHA256_K_23,
    SHA256_K_24, SHA256_K_25, SHA256_K_26, SHA256_K_27,
    SHA256_K_28, SHA256_K_29, SHA256_K_30, SHA256_K_31,
    SHA256_K_32, SHA256_K_33, SHA256_K_34, SHA256_K_35,
    SHA256_K_36, SHA256_K_37, SHA256_K_38, SHA256_K_39,
    SHA256_K_40, SHA256_K_41, SHA256_K_42, SHA256_K_43,
    SHA256_K_44, SHA256_K_45, SHA256_K_46, SHA256_K_47,
    SHA256_K_48, SHA256_K_49, SHA256_K_50, SHA256_K_51,
    SHA256_K_52, SHA256_K_53, SHA256_K_54, SHA256_K_55,
    SHA256_K_56, SHA256_K_57, SHA256_K_58, SHA256_K_59,
    SHA256_K_60, SHA256_K_61, SHA256_K_62, SHA256_K_63
};

static uint32_t sha256_rotr(uint32_t val, uint32_t bits)
{
    return (val >> bits) | (val << (SHA256_BITS_TOTAL_WORD - bits));
}

static uint32_t sha256_choose(uint32_t e, uint32_t f, uint32_t g)
{
    return (e & f) ^ (~e & g);
}

static uint32_t sha256_majority(uint32_t a, uint32_t b, uint32_t c)
{
    return (a & b) ^ (a & c) ^ (b & c);
}

static uint32_t sha256_big_sigma0(uint32_t a)
{
    return sha256_rotr(a, SHA256_SHIFT_02) ^
           sha256_rotr(a, SHA256_SHIFT_13) ^
           sha256_rotr(a, SHA256_SHIFT_22);
}

static uint32_t sha256_big_sigma1(uint32_t e)
{
    return sha256_rotr(e, SHA256_SHIFT_06) ^
           sha256_rotr(e, SHA256_SHIFT_11) ^
           sha256_rotr(e, SHA256_SHIFT_25);
}

static uint32_t sha256_small_sigma0(uint32_t x)
{
    return sha256_rotr(x, SHA256_SHIFT_07) ^
           sha256_rotr(x, SHA256_SHIFT_18) ^
           (x >> SHA256_SHIFT_03);
}

static uint32_t sha256_small_sigma1(uint32_t x)
{
    return sha256_rotr(x, SHA256_SHIFT_17) ^
           sha256_rotr(x, SHA256_SHIFT_19) ^
           (x >> SHA256_SHIFT_10);
}

static void sha256_transform_block(Sha256Context *ctx, const uint8_t block[SHA256_BLOCK_SIZE_BYTES])
{
    uint32_t w[SHA256_ROUNDS_COUNT];
    for (size_t i = SHA256_SZ_ZERO; i < SHA256_SCHEDULE_INIT_WORDS; i += SHA256_SZ_ONE) {
        size_t offset = i * sizeof(uint32_t);
        w[i] = ((uint32_t)block[offset] << SHA256_SHIFT_24) |
               ((uint32_t)block[offset + SHA256_OFFSET_1] << SHA256_SHIFT_16) |
               ((uint32_t)block[offset + SHA256_OFFSET_2] << SHA256_SHIFT_08) |
               ((uint32_t)block[offset + SHA256_OFFSET_3]);
    }
    for (size_t i = SHA256_SCHEDULE_INIT_WORDS; i < SHA256_ROUNDS_COUNT; i += SHA256_SZ_ONE) {
        w[i] = sha256_small_sigma1(w[i - SHA256_OFFSET_2]) + w[i - SHA256_OFFSET_7] +
               sha256_small_sigma0(w[i - SHA256_OFFSET_15]) + w[i - SHA256_OFFSET_16];
    }

    uint32_t a = ctx->state[SHA256_IDX_0];
    uint32_t b = ctx->state[SHA256_IDX_1];
    uint32_t c = ctx->state[SHA256_IDX_2];
    uint32_t d = ctx->state[SHA256_IDX_3];
    uint32_t e = ctx->state[SHA256_IDX_4];
    uint32_t f = ctx->state[SHA256_IDX_5];
    uint32_t g = ctx->state[SHA256_IDX_6];
    uint32_t h = ctx->state[SHA256_IDX_7];

    for (size_t i = SHA256_SZ_ZERO; i < SHA256_ROUNDS_COUNT; i += SHA256_SZ_ONE) {
        uint32_t t1 = h + sha256_big_sigma1(e) + sha256_choose(e, f, g) +
                      k_sha256_constants[i] + w[i];
        uint32_t t2 = sha256_big_sigma0(a) + sha256_majority(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    ctx->state[SHA256_IDX_0] += a;
    ctx->state[SHA256_IDX_1] += b;
    ctx->state[SHA256_IDX_2] += c;
    ctx->state[SHA256_IDX_3] += d;
    ctx->state[SHA256_IDX_4] += e;
    ctx->state[SHA256_IDX_5] += f;
    ctx->state[SHA256_IDX_6] += g;
    ctx->state[SHA256_IDX_7] += h;
}

EngineResult sha256_init(Sha256Context *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->state[SHA256_IDX_0] = SHA256_H_INIT_0;
    ctx->state[SHA256_IDX_1] = SHA256_H_INIT_1;
    ctx->state[SHA256_IDX_2] = SHA256_H_INIT_2;
    ctx->state[SHA256_IDX_3] = SHA256_H_INIT_3;
    ctx->state[SHA256_IDX_4] = SHA256_H_INIT_4;
    ctx->state[SHA256_IDX_5] = SHA256_H_INIT_5;
    ctx->state[SHA256_IDX_6] = SHA256_H_INIT_6;
    ctx->state[SHA256_IDX_7] = SHA256_H_INIT_7;
    ctx->total_bits = SHA256_U32_ZERO;
    ctx->buffer_len = SHA256_SZ_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult sha256_update(Sha256Context *ctx, const void *data, size_t length_bytes)
{
    if (ctx == NULL || (data == NULL && length_bytes > SHA256_SZ_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const uint8_t *bytes = (const uint8_t *)data;
    size_t remaining = length_bytes;

    ctx->total_bits += (uint64_t)length_bytes * (uint64_t)SHA256_BITS_PER_BYTE;

    while (remaining > SHA256_SZ_ZERO) {
        size_t space = SHA256_BLOCK_SIZE_BYTES - ctx->buffer_len;
        size_t to_copy = (remaining < space) ? remaining : space;
        memcpy(&ctx->buffer[ctx->buffer_len], bytes, to_copy);
        ctx->buffer_len += to_copy;
        bytes += to_copy;
        remaining -= to_copy;

        if (ctx->buffer_len == SHA256_BLOCK_SIZE_BYTES) {
            sha256_transform_block(ctx, ctx->buffer);
            ctx->buffer_len = SHA256_SZ_ZERO;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult sha256_final(Sha256Context *ctx, uint8_t out_digest[SHA256_DIGEST_SIZE_BYTES])
{
    if (ctx == NULL || out_digest == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    ctx->buffer[ctx->buffer_len] = (uint8_t)SHA256_PAD_BYTE;
    ctx->buffer_len += SHA256_SZ_ONE;

    if (ctx->buffer_len > SHA256_PAD_LENGTH_BYTES) {
        memset(&ctx->buffer[ctx->buffer_len], (int)SHA256_ZERO_BYTE,
               SHA256_BLOCK_SIZE_BYTES - ctx->buffer_len);
        sha256_transform_block(ctx, ctx->buffer);
        ctx->buffer_len = SHA256_SZ_ZERO;
    }

    memset(&ctx->buffer[ctx->buffer_len], (int)SHA256_ZERO_BYTE,
           SHA256_PAD_LENGTH_BYTES - ctx->buffer_len);

    for (size_t i = SHA256_SZ_ZERO; i < SHA256_LEN_ENCODE_BYTES; i += SHA256_SZ_ONE) {
        uint32_t shift = (uint32_t)((SHA256_OFFSET_7 - i) * SHA256_BITS_PER_BYTE);
        ctx->buffer[SHA256_PAD_LENGTH_BYTES + i] = (uint8_t)((ctx->total_bits >> shift) & SHA256_BYTE_MASK);
    }
    sha256_transform_block(ctx, ctx->buffer);

    for (size_t i = SHA256_SZ_ZERO; i < SHA256_STATE_WORDS; i += SHA256_SZ_ONE) {
        size_t offset = i * sizeof(uint32_t);
        out_digest[offset] = (uint8_t)((ctx->state[i] >> SHA256_SHIFT_24) & SHA256_BYTE_MASK);
        out_digest[offset + SHA256_OFFSET_1] = (uint8_t)((ctx->state[i] >> SHA256_SHIFT_16) & SHA256_BYTE_MASK);
        out_digest[offset + SHA256_OFFSET_2] = (uint8_t)((ctx->state[i] >> SHA256_SHIFT_08) & SHA256_BYTE_MASK);
        out_digest[offset + SHA256_OFFSET_3] = (uint8_t)(ctx->state[i] & SHA256_BYTE_MASK);
    }

    return ENGINE_RESULT_OK;
}

EngineResult sha256_compute(
    const void *data,
    size_t length_bytes,
    uint8_t out_digest[SHA256_DIGEST_SIZE_BYTES])
{
    Sha256Context ctx;
    EngineResult res = sha256_init(&ctx);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = sha256_update(&ctx, data, length_bytes);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return sha256_final(&ctx, out_digest);
}
