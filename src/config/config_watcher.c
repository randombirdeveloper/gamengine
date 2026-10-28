#include "config/config_watcher.h"
#include <string.h>
#include "config/config_defs.h"
#include "config/config_parser.h"
#include "containers/dense_array.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct ConfigWatcher {
    Allocator *allocator;
    const VfsContext *vfs;
    char uri_bytes[CONFIG_MAX_URI_BYTES];
    size_t uri_length;
    const ConfigFieldSchema *schema_fields;
    size_t schema_field_count;
    ConfigStore *active_store;
    uint64_t last_modified_ticks;
    uint32_t reload_generation;
    DenseArray subscribers;
};

static EngineResult load_validated_store(
    const ConfigWatcher *watcher,
    StringView uri,
    ConfigStore **out_store)
{
    ConfigStore *staging = NULL;
    EngineResult st = config_store_create(watcher->allocator, &staging);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = config_parser_load_vfs(staging, watcher->vfs, uri, watcher->allocator);
    if (st == ENGINE_RESULT_OK && watcher->schema_field_count > SIZE_ZERO) {
        st = config_schema_validate_section(staging, watcher->schema_fields, watcher->schema_field_count);
    }
    if (st != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(staging));
        return st;
    }
    *out_store = staging;
    return ENGINE_RESULT_OK;
}

EngineResult config_watcher_create(const ConfigWatcherDesc *desc, ConfigWatcher **out_watcher)
{
    ConfigWatcher *watcher = NULL;
    DenseArrayConfig sub_cfg = {
        sizeof(ConfigReloadCallback), MEMORY_PTR_ALIGNMENT_BYTES, CONFIG_WATCHER_INITIAL_SUB_CAP};
    VfsEntryStat entry_stat = {0};
    EngineResult st = ENGINE_RESULT_OK;

    if (out_watcher != NULL) {
        *out_watcher = NULL;
    }
    if (desc == NULL || out_watcher == NULL || desc->allocator == NULL || desc->vfs == NULL ||
        string_view_is_empty(desc->config_uri) ||
        (desc->schema_field_count > SIZE_ZERO && desc->schema_fields == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (desc->config_uri.length_bytes >= CONFIG_MAX_URI_BYTES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    st = vfs_context_stat(desc->vfs, desc->config_uri, &entry_stat);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = allocator_alloc_zeroed(desc->allocator, sizeof(ConfigWatcher), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&watcher);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    watcher->allocator = desc->allocator;
    watcher->vfs = desc->vfs;
    memcpy(watcher->uri_bytes, desc->config_uri.bytes, desc->config_uri.length_bytes);
    watcher->uri_length = desc->config_uri.length_bytes;
    watcher->schema_fields = desc->schema_fields;
    watcher->schema_field_count = desc->schema_field_count;
    watcher->last_modified_ticks = entry_stat.modified_timestamp_ticks;
    watcher->reload_generation = U32_ONE;
    st = dense_array_create(desc->allocator, &sub_cfg, &watcher->subscribers);
    if (st == ENGINE_RESULT_OK) {
        st = load_validated_store(watcher, desc->config_uri, &watcher->active_store);
    }
    if (st != ENGINE_RESULT_OK) {
        engine_result_ignore(config_watcher_destroy(watcher));
        return st;
    }
    *out_watcher = watcher;
    return ENGINE_RESULT_OK;
}

EngineResult config_watcher_destroy(ConfigWatcher *watcher)
{
    Allocator *alloc = NULL;
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    alloc = watcher->allocator;
    if (watcher->active_store != NULL) {
        engine_result_ignore(config_store_destroy(watcher->active_store));
        watcher->active_store = NULL;
    }
    engine_result_ignore(dense_array_destroy(&watcher->subscribers));
    return allocator_free(alloc, watcher, sizeof(ConfigWatcher));
}

const ConfigStore *config_watcher_active_store(const ConfigWatcher *watcher)
{
    return (watcher != NULL) ? watcher->active_store : NULL;
}

uint32_t config_watcher_generation(const ConfigWatcher *watcher)
{
    return (watcher != NULL) ? watcher->reload_generation : U32_ZERO;
}

EngineResult config_watcher_subscribe(ConfigWatcher *watcher, ConfigReloadCallback callback)
{
    if (watcher == NULL || callback.on_reload == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return dense_array_push_back(&watcher->subscribers, &callback, NULL);
}

EngineResult config_watcher_poll(ConfigWatcher *watcher, bool *out_reloaded)
{
    VfsEntryStat stat = {0};
    StringView uri = {0};
    ConfigStore *staging = NULL;
    EngineResult st = ENGINE_RESULT_OK;

    if (out_reloaded != NULL) {
        *out_reloaded = false;
    }
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uri = string_view_from_parts(watcher->uri_bytes, watcher->uri_length);
    st = vfs_context_stat(watcher->vfs, uri, &stat);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    if (stat.modified_timestamp_ticks == watcher->last_modified_ticks) {
        return ENGINE_RESULT_OK;
    }
    st = load_validated_store(watcher, uri, &staging);
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    engine_result_ignore(config_store_destroy(watcher->active_store));
    watcher->active_store = staging;
    watcher->last_modified_ticks = stat.modified_timestamp_ticks;
    watcher->reload_generation += U32_ONE;
    if (out_reloaded != NULL) {
        *out_reloaded = true;
    }
    for (size_t idx = INDEX_FIRST; idx < dense_array_count(&watcher->subscribers); idx += INDEX_STEP) {
        const ConfigReloadCallback *cb =
            (const ConfigReloadCallback *)dense_array_get_const(&watcher->subscribers, idx);
        cb->on_reload(cb->user_data, uri, watcher->active_store, watcher->reload_generation);
    }
    return ENGINE_RESULT_OK;
}
