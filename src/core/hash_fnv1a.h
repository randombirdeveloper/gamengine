#ifndef CORE_HASH_FNV1A_H
#define CORE_HASH_FNV1A_H

#include <stddef.h>
#include <stdint.h>
#include "core/string_view.h"

uint32_t hash_fnv1a32_bytes(const void *data, size_t length_bytes);

uint64_t hash_fnv1a64_bytes(const void *data, size_t length_bytes);

uint32_t hash_fnv1a32_string_view(StringView view);

uint64_t hash_fnv1a64_string_view(StringView view);

#endif
