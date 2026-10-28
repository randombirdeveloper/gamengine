#ifndef CONTAINERS_STRING_INTERN_H
#define CONTAINERS_STRING_INTERN_H

#include <stddef.h>
#include <stdint.h>
#include "containers/dense_array.h"
#include "containers/hash_table.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef uint32_t StringId;

typedef struct StringInternConfig {
    size_t initial_entry_capacity;
    size_t page_size_bytes;
} StringInternConfig;

typedef struct StringInternTable {
    Allocator *allocator;
    DenseArray entries;
    DenseArray text_pages;
    HashTable hash_to_head_id;
    size_t default_page_bytes;
} StringInternTable;

ENGINE_NODISCARD EngineResult string_intern_create(
    Allocator *allocator,
    const StringInternConfig *config,
    StringInternTable *out_table);

ENGINE_NODISCARD EngineResult string_intern_destroy(StringInternTable *table);

ENGINE_NODISCARD EngineResult string_intern_view(
    StringInternTable *table,
    StringView view,
    StringId *out_id);

ENGINE_NODISCARD EngineResult string_intern_cstr(
    StringInternTable *table,
    const char *null_terminated_str,
    StringId *out_id);

ENGINE_NODISCARD EngineResult string_intern_resolve_view(
    const StringInternTable *table,
    StringId string_id,
    StringView *out_view);

const char *string_intern_resolve_cstr(
    const StringInternTable *table,
    StringId string_id);

size_t string_intern_count(const StringInternTable *table);

#endif
