#ifndef CORE_SHA256_H
#define CORE_SHA256_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/sha256_defs.h"

typedef struct Sha256Context {
    uint32_t state[SHA256_STATE_WORDS];
    uint64_t total_bits;
    uint8_t buffer[SHA256_BLOCK_SIZE_BYTES];
    size_t buffer_len;
} Sha256Context;

ENGINE_NODISCARD EngineResult sha256_init(
    Sha256Context *ctx);

ENGINE_NODISCARD EngineResult sha256_update(
    Sha256Context *ctx,
    const void *data,
    size_t length_bytes);

ENGINE_NODISCARD EngineResult sha256_final(
    Sha256Context *ctx,
    uint8_t out_digest[SHA256_DIGEST_SIZE_BYTES]);

ENGINE_NODISCARD EngineResult sha256_compute(
    const void *data,
    size_t length_bytes,
    uint8_t out_digest[SHA256_DIGEST_SIZE_BYTES]);

#endif
