#include "assets/asset_hot_reload_watcher.h"
#include <string.h>
#include "core/string_view.h"
#include "memory/memory_defs.h"

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_create(
    Allocator *allocator,
    AssetRegistry *registry,
    const VfsContext *vfs,
    size_t initial_capacity,
    AssetHotReloadWatcher **out_watcher)
{
    if (allocator == NULL || registry == NULL || vfs == NULL || out_watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_watcher = NULL;
    size_t cap = initial_capacity > ASSET_HOT_RELOAD_COUNT_ZERO ? initial_capacity : ASSET_HOT_RELOAD_WATCHER_DEFAULT_CAPACITY;
    if (cap > (SIZE_MAX / sizeof(WatchedAssetEntry))) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }

    AssetHotReloadWatcher *w = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(AssetHotReloadWatcher), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&w);
    if (engine_result_is_error(res)) {
        return res;
    }

    res = allocator_alloc_zeroed(allocator, cap * sizeof(WatchedAssetEntry), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&w->entries);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, w, sizeof(AssetHotReloadWatcher)));
        return res;
    }

    w->allocator = allocator;
    w->registry = registry;
    w->vfs = vfs;
    w->capacity = cap;
    w->count = ASSET_HOT_RELOAD_COUNT_ZERO;
    *out_watcher = w;
    return ENGINE_RESULT_OK;
}

EngineResult asset_hot_reload_watcher_destroy(
    AssetHotReloadWatcher *watcher)
{
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = watcher->allocator;
    if (watcher->entries != NULL) {
        engine_result_ignore(allocator_free(allocator, watcher->entries, watcher->capacity * sizeof(WatchedAssetEntry)));
        watcher->entries = NULL;
    }
    return allocator_free(allocator, watcher, sizeof(AssetHotReloadWatcher));
}

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_watch(
    AssetHotReloadWatcher *watcher,
    AssetId asset_id)
{
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = ASSET_HOT_RELOAD_INDEX_FIRST; i < watcher->count; i += ASSET_HOT_RELOAD_INDEX_STEP) {
        if (watcher->entries[i].asset_id == asset_id) {
            return ENGINE_RESULT_OK;
        }
    }
    if (watcher->count == watcher->capacity) {
        size_t new_cap = watcher->capacity + watcher->capacity;
        if (new_cap <= watcher->capacity || new_cap > (SIZE_MAX / sizeof(WatchedAssetEntry))) {
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }
        WatchedAssetEntry *new_entries = NULL;
        EngineResult res = allocator_alloc_zeroed(watcher->allocator, new_cap * sizeof(WatchedAssetEntry), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&new_entries);
        if (engine_result_is_error(res)) {
            return res;
        }
        memcpy(new_entries, watcher->entries, watcher->count * sizeof(WatchedAssetEntry));
        engine_result_ignore(allocator_free(watcher->allocator, watcher->entries, watcher->capacity * sizeof(WatchedAssetEntry)));
        watcher->entries = new_entries;
        watcher->capacity = new_cap;
    }
    watcher->entries[watcher->count].asset_id = asset_id;
    watcher->entries[watcher->count].last_modified_ticks = ASSET_HOT_RELOAD_TICKS_ZERO;
    watcher->count += ASSET_HOT_RELOAD_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_unwatch(
    AssetHotReloadWatcher *watcher,
    AssetId asset_id)
{
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = ASSET_HOT_RELOAD_INDEX_FIRST; i < watcher->count; i += ASSET_HOT_RELOAD_INDEX_STEP) {
        if (watcher->entries[i].asset_id == asset_id) {
            watcher->entries[i] = watcher->entries[watcher->count - ASSET_HOT_RELOAD_COUNT_ONE];
            watcher->count -= ASSET_HOT_RELOAD_COUNT_ONE;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_poll(
    AssetHotReloadWatcher *watcher,
    size_t *out_reloaded_count)
{
    if (watcher == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t reloaded = ASSET_HOT_RELOAD_COUNT_ZERO;
    for (size_t i = ASSET_HOT_RELOAD_INDEX_FIRST; i < watcher->count; i += ASSET_HOT_RELOAD_INDEX_STEP) {
        WatchedAssetEntry *entry = &watcher->entries[i];
        const char *uri = NULL;
        for (size_t s = ASSET_HOT_RELOAD_INDEX_FIRST; s < watcher->registry->slot_count; s += ASSET_HOT_RELOAD_INDEX_STEP) {
            if (watcher->registry->slots[s].asset_id == entry->asset_id) {
                uri = watcher->registry->slots[s].uri;
                break;
            }
        }
        if (uri == NULL) {
            continue;
        }
        VfsEntryStat st;
        EngineResult stat_res = vfs_context_stat(watcher->vfs, string_view_from_cstr(uri), &st);
        if (engine_result_is_error(stat_res) || !st.exists) {
            continue;
        }
        if (entry->last_modified_ticks == ASSET_HOT_RELOAD_TICKS_ZERO) {
            entry->last_modified_ticks = st.modified_timestamp_ticks;
        } else if (st.modified_timestamp_ticks > entry->last_modified_ticks) {
            entry->last_modified_ticks = st.modified_timestamp_ticks;
            EngineResult reload_res = asset_registry_reload_by_id(watcher->registry, entry->asset_id);
            if (reload_res == ENGINE_RESULT_OK) {
                reloaded += ASSET_HOT_RELOAD_COUNT_ONE;
            }
        }
    }
    if (out_reloaded_count != NULL) {
        *out_reloaded_count = reloaded;
    }
    return ENGINE_RESULT_OK;
}

size_t asset_hot_reload_watcher_count(
    const AssetHotReloadWatcher *watcher)
{
    return (watcher != NULL) ? watcher->count : ASSET_HOT_RELOAD_COUNT_ZERO;
}
