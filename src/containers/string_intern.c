#include "containers/string_intern.h"
#include <string.h>
#include "containers/string_intern_defs.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "memory/linear_arena.h"
#include "memory/memory_defs.h"

typedef struct StringInternEntry {
    const char *cstr_bytes;
    size_t length_bytes;
    StringId next_collision_id;
} StringInternEntry;

static EngineResult copy_view_into_page(
    LinearArena *page,
    StringView source_view,
    size_t copy_with_null,
    const char **out_cstr)
{
    void *dest_mem = NULL;
    char *dest_chars = NULL;
    EngineResult status = allocator_alloc(
        linear_arena_as_allocator(page),
        copy_with_null,
        MEMORY_MIN_ALIGNMENT_BYTES,
        &dest_mem);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    dest_chars = (char *)dest_mem;
    if (source_view.length_bytes > SIZE_ZERO) {
        memcpy(dest_chars, source_view.bytes, source_view.length_bytes);
    }
    dest_chars[source_view.length_bytes] = CHAR_NULL_TERMINATOR;
    *out_cstr = dest_chars;
    return ENGINE_RESULT_OK;
}

static EngineResult allocate_string_copy_in_pages(
    StringInternTable *table,
    StringView source_view,
    const char **out_cstr)
{
    size_t copy_with_null = SIZE_ZERO;
    size_t page_count = dense_array_count(&table->text_pages);
    size_t new_page_cap = SIZE_ZERO;
    LinearArena fresh_page = {0};
    size_t page_idx = SIZE_ZERO;
    LinearArena *stored_page = NULL;
    EngineResult status = memory_add_size_checked(source_view.length_bytes, SIZE_ONE, &copy_with_null);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (page_count > SIZE_ZERO) {
        LinearArena *active_page =
            (LinearArena *)dense_array_get_mutable(&table->text_pages, page_count - SIZE_ONE);
        if (active_page != NULL &&
            linear_arena_remaining_bytes(active_page) >= copy_with_null &&
            copy_view_into_page(active_page, source_view, copy_with_null, out_cstr) == ENGINE_RESULT_OK) {
            return ENGINE_RESULT_OK;
        }
    }

    new_page_cap = (copy_with_null > table->default_page_bytes) ? copy_with_null : table->default_page_bytes;
    status = dense_array_reserve(&table->text_pages, page_count + SIZE_ONE);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = linear_arena_create(table->allocator, new_page_cap, MEMORY_DEFAULT_ALIGNMENT_BYTES, &fresh_page);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = dense_array_push_back(&table->text_pages, &fresh_page, &page_idx);
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_page = linear_arena_destroy(&fresh_page);
        (void)cleanup_page;
        return status;
    }
    stored_page = (LinearArena *)dense_array_get_mutable(&table->text_pages, page_idx);
    return copy_view_into_page(stored_page, source_view, copy_with_null, out_cstr);
}

static const StringInternEntry *lookup_intern_entry(const StringInternTable *table, StringId string_id)
{
    if (table == NULL || string_id == STRING_ID_INVALID) {
        return NULL;
    }
    return (const StringInternEntry *)dense_array_get_const(&table->entries, (size_t)(string_id - U32_ONE));
}

EngineResult string_intern_create(
    Allocator *allocator,
    const StringInternConfig *config,
    StringInternTable *out_table)
{
    DenseArrayConfig entry_cfg = {0};
    DenseArrayConfig page_cfg = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || config == NULL || out_table == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_table = (StringInternTable)CORE_ZERO_INIT;
    out_table->allocator = allocator;
    out_table->default_page_bytes = (config->page_size_bytes > SIZE_ZERO)
                                        ? config->page_size_bytes
                                        : STRING_INTERN_DEFAULT_PAGE_BYTES;

    entry_cfg.element_stride_bytes = sizeof(StringInternEntry);
    entry_cfg.element_alignment_bytes = MEMORY_PTR_ALIGNMENT_BYTES;
    entry_cfg.initial_capacity = config->initial_entry_capacity;

    page_cfg.element_stride_bytes = sizeof(LinearArena);
    page_cfg.element_alignment_bytes = MEMORY_PTR_ALIGNMENT_BYTES;
    page_cfg.initial_capacity = SIZE_ZERO;

    status = dense_array_create(allocator, &entry_cfg, &out_table->entries);
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_create(allocator, &page_cfg, &out_table->text_pages);
    }
    if (status == ENGINE_RESULT_OK) {
        status = hash_table_create(allocator, config->initial_entry_capacity, &out_table->hash_to_head_id);
    }
    if (status != ENGINE_RESULT_OK) {
        EngineResult cleanup_status = string_intern_destroy(out_table);
        (void)cleanup_status;
        return status;
    }
    return ENGINE_RESULT_OK;
}

EngineResult string_intern_destroy(StringInternTable *table)
{
    size_t page_count = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    EngineResult s1 = ENGINE_RESULT_OK;
    EngineResult s2 = ENGINE_RESULT_OK;
    EngineResult s3 = ENGINE_RESULT_OK;

    if (table == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    page_count = dense_array_count(&table->text_pages);
    for (idx = INDEX_FIRST; idx < page_count; idx += INDEX_STEP) {
        LinearArena *page = (LinearArena *)dense_array_get_mutable(&table->text_pages, idx);
        if (page != NULL) {
            EngineResult page_status = linear_arena_destroy(page);
            if (page_status != ENGINE_RESULT_OK && s1 == ENGINE_RESULT_OK) {
                s1 = page_status;
            }
        }
    }
    s1 = hash_table_destroy(&table->hash_to_head_id);
    s2 = dense_array_destroy(&table->text_pages);
    s3 = dense_array_destroy(&table->entries);
    *table = (StringInternTable)CORE_ZERO_INIT;
    if (s1 != ENGINE_RESULT_OK) {
        return s1;
    }
    if (s2 != ENGINE_RESULT_OK) {
        return s2;
    }
    return s3;
}

EngineResult string_intern_view(StringInternTable *table, StringView view, StringId *out_id)
{
    uint64_t hash64 = U64_ZERO;
    uint64_t head_id_u64 = U64_ZERO;
    StringId chain_id = STRING_ID_INVALID;
    size_t next_count = SIZE_ZERO;
    const char *copied_cstr = NULL;
    StringInternEntry fresh_entry = {0};
    size_t inserted_idx = SIZE_ZERO;
    StringId new_id = STRING_ID_INVALID;
    EngineResult status = ENGINE_RESULT_OK;

    if (table == NULL || out_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_id = STRING_ID_INVALID;
    if (view.bytes == NULL && view.length_bytes > SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    hash64 = hash_fnv1a64_string_view(view);
    if (hash_table_find(&table->hash_to_head_id, hash64, &head_id_u64) == ENGINE_RESULT_OK) {
        chain_id = (StringId)head_id_u64;
        while (chain_id != STRING_ID_INVALID) {
            const StringInternEntry *existing = lookup_intern_entry(table, chain_id);
            if (existing == NULL) {
                break;
            }
            if (string_view_equals(string_view_from_parts(existing->cstr_bytes, existing->length_bytes), view)) {
                *out_id = chain_id;
                return ENGINE_RESULT_OK;
            }
            chain_id = existing->next_collision_id;
        }
    }

    next_count = dense_array_count(&table->entries) + SIZE_ONE;
    if (next_count > STRING_INTERN_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    status = dense_array_reserve(&table->entries, next_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = hash_table_reserve(&table->hash_to_head_id, next_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocate_string_copy_in_pages(table, view, &copied_cstr);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    fresh_entry.cstr_bytes = copied_cstr;
    fresh_entry.length_bytes = view.length_bytes;
    fresh_entry.next_collision_id = (StringId)head_id_u64;
    status = dense_array_push_back(&table->entries, &fresh_entry, &inserted_idx);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    new_id = (StringId)(inserted_idx + SIZE_ONE);
    status = hash_table_insert_or_assign(&table->hash_to_head_id, hash64, (uint64_t)new_id, NULL);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    *out_id = new_id;
    return ENGINE_RESULT_OK;
}

EngineResult string_intern_cstr(StringInternTable *table, const char *null_terminated_str, StringId *out_id)
{
    if (null_terminated_str == NULL || out_id == NULL) {
        if (out_id != NULL) {
            *out_id = STRING_ID_INVALID;
        }
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return string_intern_view(table, string_view_from_cstr(null_terminated_str), out_id);
}

EngineResult string_intern_resolve_view(const StringInternTable *table, StringId string_id, StringView *out_view)
{
    const StringInternEntry *entry = NULL;

    if (table == NULL || out_view == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_view = string_view_empty();
    entry = lookup_intern_entry(table, string_id);
    if (entry == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_view = string_view_from_parts(entry->cstr_bytes, entry->length_bytes);
    return ENGINE_RESULT_OK;
}

const char *string_intern_resolve_cstr(const StringInternTable *table, StringId string_id)
{
    const StringInternEntry *entry = lookup_intern_entry(table, string_id);
    return (entry != NULL) ? entry->cstr_bytes : NULL;
}

size_t string_intern_count(const StringInternTable *table)
{
    return (table != NULL) ? dense_array_count(&table->entries) : SIZE_ZERO;
}
