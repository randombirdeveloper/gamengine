#include "i18n/i18n_catalog.h"
#include <stdbool.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "containers/dense_array.h"
#include "containers/hash_table.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "i18n/i18n_defs.h"
#include "i18n/i18n_formatter.h"
#include "i18n/i18n_utf8.h"
#include "memory/memory_defs.h"

typedef struct I18nCatalogEntry {
    StringId key_id;
    StringView key_view;
    StringView value_view;
    size_t next_chain_index;
} I18nCatalogEntry;

struct I18nCatalog {
    Allocator *allocator;
    StringInternTable *key_pool;
    StringInternTable owned_key_pool;
    bool owns_key_pool;
    StringInternTable value_pool;
    DenseArray entries;
    HashTable id_to_index;
    HashTable hash_to_head_index;
};

static size_t find_index_by_key(const I18nCatalog *catalog, StringView key_path)
{
    uint64_t head_index = U64_ZERO;
    size_t current_index = I18N_CATALOG_NO_CHAIN_INDEX;
    if (hash_table_find(&catalog->hash_to_head_index, hash_fnv1a64_string_view(key_path), &head_index) != ENGINE_RESULT_OK) {
        return I18N_CATALOG_NO_CHAIN_INDEX;
    }
    current_index = (size_t)head_index;
    while (current_index != I18N_CATALOG_NO_CHAIN_INDEX && current_index < dense_array_count(&catalog->entries)) {
        const I18nCatalogEntry *entry =
            (const I18nCatalogEntry *)dense_array_get_const(&catalog->entries, current_index);
        if (string_view_equals(entry->key_view, key_path)) {
            return current_index;
        }
        current_index = entry->next_chain_index;
    }
    return I18N_CATALOG_NO_CHAIN_INDEX;
}

static EngineResult intern_value_text(I18nCatalog *catalog, StringView text, StringView *out_view)
{
    StringId value_id = U32_ZERO;
    EngineResult status = i18n_utf8_validate(text);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (text.length_bytes == SIZE_ZERO) {
        *out_view = string_view_empty();
        return ENGINE_RESULT_OK;
    }
    status = string_intern_view(&catalog->value_pool, text, &value_id);
    return (status == ENGINE_RESULT_OK) ? string_intern_resolve_view(&catalog->value_pool, value_id, out_view) : status;
}

EngineResult i18n_catalog_create(
    Allocator *allocator, StringInternTable *shared_key_pool, I18nCatalog **out_catalog)
{
    I18nCatalog *catalog = NULL;
    StringInternConfig pool_config = {I18N_CATALOG_INITIAL_CAPACITY, I18N_CATALOG_ARENA_PAGE_BYTES};
    DenseArrayConfig entry_config = {
        sizeof(I18nCatalogEntry), MEMORY_PTR_ALIGNMENT_BYTES, I18N_CATALOG_INITIAL_CAPACITY};
    EngineResult status = (allocator != NULL && out_catalog != NULL)
                              ? allocator_alloc_zeroed(
                                    allocator, sizeof(I18nCatalog), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&catalog)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (out_catalog != NULL) {
        *out_catalog = NULL;
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    catalog->allocator = allocator;
    if (shared_key_pool != NULL) {
        catalog->key_pool = shared_key_pool;
    } else {
        status = string_intern_create(allocator, &pool_config, &catalog->owned_key_pool);
        catalog->owns_key_pool = (status == ENGINE_RESULT_OK);
        catalog->key_pool = &catalog->owned_key_pool;
    }
    if (status == ENGINE_RESULT_OK) {
        status = string_intern_create(allocator, &pool_config, &catalog->value_pool);
    }
    if (status == ENGINE_RESULT_OK) {
        status = dense_array_create(allocator, &entry_config, &catalog->entries);
    }
    if (status == ENGINE_RESULT_OK) {
        status = hash_table_create(allocator, I18N_CATALOG_INITIAL_CAPACITY, &catalog->id_to_index);
    }
    if (status == ENGINE_RESULT_OK) {
        status = hash_table_create(allocator, I18N_CATALOG_INITIAL_CAPACITY, &catalog->hash_to_head_index);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(i18n_catalog_destroy(catalog));
        return status;
    }
    *out_catalog = catalog;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_catalog_destroy(I18nCatalog *catalog)
{
    Allocator *allocator = NULL;
    if (catalog == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = catalog->allocator;
    engine_result_ignore(hash_table_destroy(&catalog->hash_to_head_index));
    engine_result_ignore(hash_table_destroy(&catalog->id_to_index));
    engine_result_ignore(dense_array_destroy(&catalog->entries));
    engine_result_ignore(string_intern_destroy(&catalog->value_pool));
    if (catalog->owns_key_pool) {
        engine_result_ignore(string_intern_destroy(&catalog->owned_key_pool));
    }
    return allocator_free(allocator, catalog, sizeof(I18nCatalog));
}

EngineResult i18n_catalog_intern_key(I18nCatalog *catalog, StringView key_path, StringId *out_key_id)
{
    if (catalog == NULL || out_key_id == NULL || string_view_is_empty(key_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return string_intern_view(catalog->key_pool, key_path, out_key_id);
}

static EngineResult insert_catalog_entry(
    I18nCatalog *catalog, StringId key_id, StringView key, StringView val)
{
    uint64_t hash_key = hash_fnv1a64_string_view(key);
    uint64_t prev_head = U64_ZERO;
    size_t ins_idx = SIZE_ZERO;
    I18nCatalogEntry entry = {
        key_id, key, val,
        (hash_table_find(&catalog->hash_to_head_index, hash_key, &prev_head) == ENGINE_RESULT_OK)
            ? (size_t)prev_head : I18N_CATALOG_NO_CHAIN_INDEX};
    EngineResult st = dense_array_push_back(&catalog->entries, &entry, &ins_idx);
    if (st == ENGINE_RESULT_OK) {
        st = hash_table_insert_or_assign(&catalog->id_to_index, (uint64_t)key_id, (uint64_t)ins_idx, NULL);
    }
    if (st == ENGINE_RESULT_OK) {
        st = hash_table_insert_or_assign(&catalog->hash_to_head_index, hash_key, (uint64_t)ins_idx, NULL);
    }
    return st;
}

EngineResult i18n_catalog_set(
    I18nCatalog *catalog, StringView key_path, StringView utf8_value, StringId *out_key_id)
{
    StringId key_id = U32_ZERO;
    StringView interned_key = {0};
    StringView interned_value = {0};
    size_t existing_index = I18N_CATALOG_NO_CHAIN_INDEX;
    EngineResult status = (catalog != NULL && !string_view_is_empty(key_path))
                              ? string_intern_view(catalog->key_pool, key_path, &key_id)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status == ENGINE_RESULT_OK) {
        status = string_intern_resolve_view(catalog->key_pool, key_id, &interned_key);
    }
    if (status == ENGINE_RESULT_OK) {
        status = intern_value_text(catalog, utf8_value, &interned_value);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    existing_index = find_index_by_key(catalog, key_path);
    if (existing_index != I18N_CATALOG_NO_CHAIN_INDEX) {
        I18nCatalogEntry *entry = (I18nCatalogEntry *)dense_array_get_mutable(&catalog->entries, existing_index);
        entry->value_view = interned_value;
    } else {
        status = insert_catalog_entry(catalog, key_id, interned_key, interned_value);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    if (out_key_id != NULL) {
        *out_key_id = key_id;
    }
    return ENGINE_RESULT_OK;
}

EngineResult i18n_catalog_parse_text(I18nCatalog *catalog, StringView utf8_loc_text)
{
    ConfigStore *parsed_store = NULL;
    EngineResult status = (catalog != NULL) ? config_store_create(catalog->allocator, &parsed_store)
                                           : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = config_parser_parse_text(parsed_store, utf8_loc_text);
    for (size_t entry_index = INDEX_FIRST;
         status == ENGINE_RESULT_OK && entry_index < config_store_entry_count(parsed_store);
         entry_index += INDEX_STEP) {
        StringView key_path = {0};
        const ConfigValue *parsed_value = NULL;
        status = config_store_entry_at(parsed_store, entry_index, &key_path, &parsed_value);
        if (status == ENGINE_RESULT_OK && parsed_value->type != CONFIG_VALUE_TYPE_STRING) {
            status = ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX;
        }
        if (status == ENGINE_RESULT_OK) {
            status = i18n_catalog_set(catalog, key_path, parsed_value->string_val, NULL);
        }
    }
    engine_result_ignore(config_store_destroy(parsed_store));
    return status;
}

EngineResult i18n_catalog_load_vfs(
    I18nCatalog *catalog, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator)
{
    uint8_t *raw_bytes = NULL;
    size_t raw_size_bytes = SIZE_ZERO;
    EngineResult status = (catalog != NULL && vfs != NULL && scratch_allocator != NULL)
                              ? vfs_context_read_entire_file(vfs, uri, scratch_allocator, &raw_bytes, &raw_size_bytes)
                              : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = i18n_catalog_parse_text(catalog, string_view_from_parts((const char *)raw_bytes, raw_size_bytes));
    engine_result_ignore(allocator_free(scratch_allocator, raw_bytes, raw_size_bytes));
    return status;
}

EngineResult i18n_catalog_find_by_id(const I18nCatalog *catalog, StringId key_id, StringView *out_utf8_value)
{
    uint64_t found_index = U64_ZERO;
    if (catalog == NULL || out_utf8_value == NULL || key_id == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (hash_table_find(&catalog->id_to_index, (uint64_t)key_id, &found_index) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_utf8_value =
        ((const I18nCatalogEntry *)dense_array_get_const(&catalog->entries, (size_t)found_index))->value_view;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_catalog_find_by_key(const I18nCatalog *catalog, StringView key_path, StringView *out_utf8_value)
{
    size_t entry_index = I18N_CATALOG_NO_CHAIN_INDEX;
    if (catalog == NULL || out_utf8_value == NULL || string_view_is_empty(key_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    entry_index = find_index_by_key(catalog, key_path);
    if (entry_index == I18N_CATALOG_NO_CHAIN_INDEX) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_utf8_value = ((const I18nCatalogEntry *)dense_array_get_const(&catalog->entries, entry_index))->value_view;
    return ENGINE_RESULT_OK;
}

size_t i18n_catalog_entry_count(const I18nCatalog *catalog)
{
    return (catalog != NULL) ? dense_array_count(&catalog->entries) : SIZE_ZERO;
}

EngineResult i18n_catalog_entry_at(
    const I18nCatalog *catalog, size_t index, StringView *out_key_path, StringView *out_utf8_value)
{
    const I18nCatalogEntry *entry = NULL;
    if (catalog == NULL || out_key_path == NULL || out_utf8_value == NULL ||
        index >= dense_array_count(&catalog->entries)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    entry = (const I18nCatalogEntry *)dense_array_get_const(&catalog->entries, index);
    *out_key_path = entry->key_view;
    *out_utf8_value = entry->value_view;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_catalog_verify_parity(const I18nCatalog *primary, const I18nCatalog *secondary)
{
    if (primary == NULL || secondary == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (i18n_catalog_entry_count(primary) != i18n_catalog_entry_count(secondary)) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    for (size_t entry_index = INDEX_FIRST; entry_index < i18n_catalog_entry_count(primary); entry_index += INDEX_STEP) {
        StringView key_view = {0};
        StringView value_primary = {0};
        StringView value_secondary = {0};
        if (i18n_catalog_entry_at(primary, entry_index, &key_view, &value_primary) != ENGINE_RESULT_OK ||
            i18n_catalog_find_by_key(secondary, key_view, &value_secondary) != ENGINE_RESULT_OK ||
            i18n_formatter_verify_token_parity(value_primary, value_secondary) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    return ENGINE_RESULT_OK;
}
