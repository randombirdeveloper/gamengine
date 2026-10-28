#include "core/hash_fnv1a.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a_defs.h"

uint32_t hash_fnv1a32_bytes(const void *data, size_t length_bytes)
{
    const uint8_t *byte_stream = (const uint8_t *)data;
    uint32_t hash_value = HASH_FNV1A32_OFFSET_BASIS;
    size_t byte_index = INDEX_FIRST;

    if (byte_stream == NULL || length_bytes == SIZE_ZERO) {
        return hash_value;
    }

    for (byte_index = INDEX_FIRST; byte_index < length_bytes; byte_index += INDEX_STEP) {
        hash_value ^= (uint32_t)byte_stream[byte_index];
        hash_value *= HASH_FNV1A32_PRIME;
    }

    return hash_value;
}

uint64_t hash_fnv1a64_bytes(const void *data, size_t length_bytes)
{
    const uint8_t *byte_stream = (const uint8_t *)data;
    uint64_t hash_value = HASH_FNV1A64_OFFSET_BASIS;
    size_t byte_index = INDEX_FIRST;

    if (byte_stream == NULL || length_bytes == SIZE_ZERO) {
        return hash_value;
    }

    for (byte_index = INDEX_FIRST; byte_index < length_bytes; byte_index += INDEX_STEP) {
        hash_value ^= (uint64_t)byte_stream[byte_index];
        hash_value *= HASH_FNV1A64_PRIME;
    }

    return hash_value;
}

uint32_t hash_fnv1a32_string_view(StringView view)
{
    if (string_view_is_empty(view)) {
        return HASH_FNV1A32_OFFSET_BASIS;
    }
    return hash_fnv1a32_bytes(view.bytes, view.length_bytes);
}

uint64_t hash_fnv1a64_string_view(StringView view)
{
    if (string_view_is_empty(view)) {
        return HASH_FNV1A64_OFFSET_BASIS;
    }
    return hash_fnv1a64_bytes(view.bytes, view.length_bytes);
}
