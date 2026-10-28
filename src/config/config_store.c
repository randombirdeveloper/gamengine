#include "config/config_store.h"
#include <string.h>
#include "config/config_defs.h"
#include "containers/dense_array.h"
#include "containers/hash_table.h"
#include "containers/string_intern.h"
#include "core/core_defs.h"
#include "core/hash_fnv1a.h"
#include "memory/memory_defs.h"

typedef struct ConfigEntry {
    StringView key_view;
    ConfigValue value;
    size_t next_chain_index;
} ConfigEntry;

struct ConfigStore {
    Allocator *allocator;
    StringInternTable string_pool;
    DenseArray entries;
    HashTable hash_to_head_index;
};

void config_store_release_value(ConfigStore *store, ConfigValue *val)
{
    if (store == NULL || store->allocator == NULL || val == NULL || val->type != CONFIG_VALUE_TYPE_ARRAY || val->array_elems == NULL) {
        return;
    }
    ConfigValue *elems = (ConfigValue *)(uintptr_t)val->array_elems;
    for (size_t i = INDEX_FIRST; i < val->array_count; i += INDEX_STEP) {
        config_store_release_value(store, &elems[i]);
    }
    engine_result_ignore(allocator_free(store->allocator, elems, val->array_count * sizeof(ConfigValue)));
    val->array_elems = NULL;
    val->array_count = SIZE_ZERO;
}

static size_t find_entry_index(const ConfigStore *store, StringView key_path)
{
    uint64_t head_val = U64_ZERO;
    size_t cur_idx = CONFIG_STORE_NO_CHAIN_INDEX;
    if (hash_table_find(&store->hash_to_head_index, hash_fnv1a64_string_view(key_path), &head_val) != ENGINE_RESULT_OK) {
        return CONFIG_STORE_NO_CHAIN_INDEX;
    }
    cur_idx = (size_t)head_val;
    while (cur_idx != CONFIG_STORE_NO_CHAIN_INDEX && cur_idx < dense_array_count(&store->entries)) {
        const ConfigEntry *ent = (const ConfigEntry *)dense_array_get_const(&store->entries, cur_idx);
        if (string_view_equals(ent->key_view, key_path)) {
            return cur_idx;
        }
        cur_idx = ent->next_chain_index;
    }
    return CONFIG_STORE_NO_CHAIN_INDEX;
}

static EngineResult find_typed_value(
    const ConfigStore *store, StringView key_path, ConfigValueType expected_type,
    const void *out_guard, const ConfigValue **out_val)
{
    EngineResult st = (out_guard != NULL) ? config_store_find(store, key_path, out_val) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    return (st != ENGINE_RESULT_OK) ? st
           : (((*out_val)->type == expected_type) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
}

EngineResult config_store_create(Allocator *allocator, ConfigStore **out_store)
{
    ConfigStore *store = NULL;
    StringInternConfig intern_cfg = {CONFIG_STORE_INITIAL_CAPACITY, CONFIG_STORE_INTERN_PAGE_BYTES};
    DenseArrayConfig ent_cfg = {sizeof(ConfigEntry), MEMORY_PTR_ALIGNMENT_BYTES, CONFIG_STORE_INITIAL_CAPACITY};
    EngineResult st = ENGINE_RESULT_OK;
    if (out_store != NULL) {
        *out_store = NULL;
    }
    if (allocator == NULL || out_store == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    st = allocator_alloc_zeroed(allocator, sizeof(ConfigStore), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&store);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    store->allocator = allocator;
    st = string_intern_create(allocator, &intern_cfg, &store->string_pool);
    if (st == ENGINE_RESULT_OK) {
        st = dense_array_create(allocator, &ent_cfg, &store->entries);
    }
    if (st == ENGINE_RESULT_OK) {
        st = hash_table_create(allocator, CONFIG_STORE_INITIAL_CAPACITY, &store->hash_to_head_index);
    }
    if (st != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(store));
        return st;
    }
    *out_store = store;
    return ENGINE_RESULT_OK;
}

EngineResult config_store_destroy(ConfigStore *store)
{
    Allocator *alloc = NULL;
    size_t count = SIZE_ZERO;
    size_t idx = INDEX_FIRST;
    if (store == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    alloc = store->allocator;
    count = dense_array_count(&store->entries);
    for (idx = INDEX_FIRST; idx < count; idx += INDEX_STEP) {
        config_store_release_value(store, &((ConfigEntry *)dense_array_get_mutable(&store->entries, idx))->value);
    }
    engine_result_ignore(hash_table_destroy(&store->hash_to_head_index));
    engine_result_ignore(dense_array_destroy(&store->entries));
    engine_result_ignore(string_intern_destroy(&store->string_pool));
    return allocator_free(alloc, store, sizeof(ConfigStore));
}

Allocator *config_store_allocator(const ConfigStore *store)
{
    return (store != NULL) ? store->allocator : NULL;
}

EngineResult config_store_intern_string(ConfigStore *store, StringView text, StringView *out_interned)
{
    StringId id = U32_ZERO;
    EngineResult st = ENGINE_RESULT_OK;
    if (store == NULL || out_interned == NULL || (text.bytes == NULL && text.length_bytes > SIZE_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (text.length_bytes == SIZE_ZERO) {
        *out_interned = string_view_empty();
        return ENGINE_RESULT_OK;
    }
    st = string_intern_view(&store->string_pool, text, &id);
    return (st == ENGINE_RESULT_OK) ? string_intern_resolve_view(&store->string_pool, id, out_interned) : st;
}

EngineResult config_store_make_array(
    ConfigStore *store, ConfigValueType element_type,
    const ConfigValue *elements, size_t element_count, ConfigValue *out_array_value)
{
    ConfigValue *arr = NULL;
    if (store == NULL || out_array_value == NULL || (element_count > SIZE_ZERO && elements == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_array_value = (ConfigValue)CORE_ZERO_INIT;
    if (element_count > SIZE_ZERO) {
        EngineResult st = allocator_alloc_array_zeroed(
            store->allocator, element_count, sizeof(ConfigValue), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&arr);
        if (st != ENGINE_RESULT_OK) {
            return st;
        }
        memcpy(arr, elements, element_count * sizeof(ConfigValue));
    }
    out_array_value->type = CONFIG_VALUE_TYPE_ARRAY;
    out_array_value->array_elems = arr;
    out_array_value->array_count = element_count;
    out_array_value->array_element_type = element_type;
    return ENGINE_RESULT_OK;
}

EngineResult config_store_set(ConfigStore *store, StringView key_path, ConfigValue value)
{
    size_t existing_idx = CONFIG_STORE_NO_CHAIN_INDEX;
    uint64_t hash_key = U64_ZERO;
    uint64_t prev_head = U64_ZERO;
    ConfigEntry fresh = {0};
    size_t inserted_idx = SIZE_ZERO;
    EngineResult st = ENGINE_RESULT_OK;
    if (store == NULL || string_view_is_empty(key_path)) {
        config_store_release_value(store, &value);
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    existing_idx = find_entry_index(store, key_path);
    if (existing_idx != CONFIG_STORE_NO_CHAIN_INDEX) {
        ConfigEntry *ent = (ConfigEntry *)dense_array_get_mutable(&store->entries, existing_idx);
        config_store_release_value(store, &ent->value);
        ent->value = value;
        return ENGINE_RESULT_OK;
    }
    st = config_store_intern_string(store, key_path, &fresh.key_view);
    if (st == ENGINE_RESULT_OK) {
        hash_key = hash_fnv1a64_string_view(key_path);
        fresh.value = value;
        fresh.next_chain_index = (hash_table_find(&store->hash_to_head_index, hash_key, &prev_head) == ENGINE_RESULT_OK)
                                     ? (size_t)prev_head
                                     : CONFIG_STORE_NO_CHAIN_INDEX;
        st = dense_array_push_back(&store->entries, &fresh, &inserted_idx);
    }
    if (st == ENGINE_RESULT_OK) {
        st = hash_table_insert_or_assign(&store->hash_to_head_index, hash_key, (uint64_t)inserted_idx, NULL);
        if (st != ENGINE_RESULT_OK) {
            engine_result_ignore(dense_array_pop_back(&store->entries, NULL));
        }
    }
    if (st != ENGINE_RESULT_OK) {
        config_store_release_value(store, &value);
    }
    return st;
}

EngineResult config_store_find(const ConfigStore *store, StringView key_path, const ConfigValue **out_value)
{
    size_t idx = CONFIG_STORE_NO_CHAIN_INDEX;
    if (out_value != NULL) {
        *out_value = NULL;
    }
    if (store == NULL || out_value == NULL || string_view_is_empty(key_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    idx = find_entry_index(store, key_path);
    if (idx != CONFIG_STORE_NO_CHAIN_INDEX) {
        *out_value = &((const ConfigEntry *)dense_array_get_const(&store->entries, idx))->value;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult config_store_get_bool(const ConfigStore *store, StringView key_path, bool *out_value)
{
    const ConfigValue *val = NULL;
    EngineResult st = find_typed_value(store, key_path, CONFIG_VALUE_TYPE_BOOL, out_value, &val);
    if (st == ENGINE_RESULT_OK) {
        *out_value = val->bool_val;
    }
    return st;
}

EngineResult config_store_get_int64(const ConfigStore *store, StringView key_path, int64_t *out_value)
{
    const ConfigValue *val = NULL;
    EngineResult st = find_typed_value(store, key_path, CONFIG_VALUE_TYPE_INT64, out_value, &val);
    if (st == ENGINE_RESULT_OK) {
        *out_value = val->int64_val;
    }
    return st;
}

EngineResult config_store_get_float64(const ConfigStore *store, StringView key_path, double *out_value)
{
    const ConfigValue *val = NULL;
    EngineResult st = find_typed_value(store, key_path, CONFIG_VALUE_TYPE_FLOAT64, out_value, &val);
    if (st == ENGINE_RESULT_OK) {
        *out_value = val->float64_val;
    }
    return st;
}

EngineResult config_store_get_string(const ConfigStore *store, StringView key_path, StringView *out_value)
{
    const ConfigValue *val = NULL;
    EngineResult st = find_typed_value(store, key_path, CONFIG_VALUE_TYPE_STRING, out_value, &val);
    if (st == ENGINE_RESULT_OK) {
        *out_value = val->string_val;
    }
    return st;
}

EngineResult config_store_get_tuple(
    const ConfigStore *store, StringView key_path, size_t expected_arity, double *out_elements)
{
    const ConfigValue *val = NULL;
    EngineResult st = (out_elements != NULL) ? config_store_find(store, key_path, &val) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (st == ENGINE_RESULT_OK && (val->tuple_arity != expected_arity || expected_arity < CONFIG_MIN_TUPLE_ARITY)) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (st == ENGINE_RESULT_OK) {
        memcpy(out_elements, val->tuple_elems, expected_arity * sizeof(double));
    }
    return st;
}

EngineResult config_store_get_array(
    const ConfigStore *store, StringView key_path, const ConfigValue **out_elements, size_t *out_count)
{
    const ConfigValue *val = NULL;
    EngineResult st = find_typed_value(
        store, key_path, CONFIG_VALUE_TYPE_ARRAY, (out_elements != NULL) ? (const void *)out_count : NULL, &val);
    if (st == ENGINE_RESULT_OK) {
        *out_elements = val->array_elems;
        *out_count = val->array_count;
    }
    return st;
}

size_t config_store_entry_count(const ConfigStore *store)
{
    return (store != NULL) ? dense_array_count(&store->entries) : SIZE_ZERO;
}

EngineResult config_store_entry_at(
    const ConfigStore *store, size_t index, StringView *out_key_path, const ConfigValue **out_value)
{
    const ConfigEntry *ent = NULL;
    if (store == NULL || out_key_path == NULL || out_value == NULL || index >= dense_array_count(&store->entries)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ent = (const ConfigEntry *)dense_array_get_const(&store->entries, index);
    *out_key_path = ent->key_view;
    *out_value = &ent->value;
    return ENGINE_RESULT_OK;
}
