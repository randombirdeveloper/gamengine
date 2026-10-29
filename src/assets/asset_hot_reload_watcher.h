#ifndef ASSETS_ASSET_HOT_RELOAD_WATCHER_H
#define ASSETS_ASSET_HOT_RELOAD_WATCHER_H

#include "assets/asset_defs.h"
#include "assets/asset_hot_reload_watcher_defs.h"
#include "assets/asset_registry.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct WatchedAssetEntry {
    AssetId asset_id;
    uint64_t last_modified_ticks;
} WatchedAssetEntry;

typedef struct AssetHotReloadWatcher {
    Allocator *allocator;
    AssetRegistry *registry;
    const VfsContext *vfs;
    WatchedAssetEntry *entries;
    size_t count;
    size_t capacity;
} AssetHotReloadWatcher;

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_create(
    Allocator *allocator,
    AssetRegistry *registry,
    const VfsContext *vfs,
    size_t initial_capacity,
    AssetHotReloadWatcher **out_watcher);

EngineResult asset_hot_reload_watcher_destroy(
    AssetHotReloadWatcher *watcher);

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_watch(
    AssetHotReloadWatcher *watcher,
    AssetId asset_id);

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_unwatch(
    AssetHotReloadWatcher *watcher,
    AssetId asset_id);

ENGINE_NODISCARD EngineResult asset_hot_reload_watcher_poll(
    AssetHotReloadWatcher *watcher,
    size_t *out_reloaded_count);

size_t asset_hot_reload_watcher_count(
    const AssetHotReloadWatcher *watcher);

#endif
