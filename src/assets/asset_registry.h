#ifndef ASSETS_ASSET_REGISTRY_H
#define ASSETS_ASSET_REGISTRY_H

#include "assets/asset_defs.h"
#include "assets/asset_loader_table.h"
#include "assets/asset_manifest.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct AssetRegistry {
    Allocator *allocator;
    const VfsContext *vfs;
    const AssetManifest *manifest;
    AssetSlot *slots;
    size_t slot_count;
    size_t slot_capacity;
    AssetLoaderTable loader_table;
} AssetRegistry;

ENGINE_NODISCARD EngineResult asset_registry_create(
    Allocator *allocator,
    const VfsContext *vfs,
    const AssetManifest *manifest,
    size_t initial_slot_capacity,
    AssetRegistry *out_registry);

ENGINE_NODISCARD EngineResult asset_registry_destroy(
    AssetRegistry *registry);

ENGINE_NODISCARD EngineResult asset_registry_register_loader(
    AssetRegistry *registry,
    const AssetLoaderVTable *loader);

ENGINE_NODISCARD EngineResult asset_registry_find_loader(
    const AssetRegistry *registry,
    AssetTypeId asset_type,
    const AssetLoaderVTable **out_loader);

ENGINE_NODISCARD EngineResult asset_registry_acquire_by_name(
    AssetRegistry *registry,
    StringView logical_name,
    AssetHandle *out_handle);

ENGINE_NODISCARD EngineResult asset_registry_acquire_by_id(
    AssetRegistry *registry,
    AssetId asset_id,
    AssetHandle *out_handle);

ENGINE_NODISCARD EngineResult asset_registry_release(
    AssetRegistry *registry,
    AssetHandle handle);

ENGINE_NODISCARD EngineResult asset_registry_get_data(
    const AssetRegistry *registry,
    AssetHandle handle,
    void **out_asset_data);

ENGINE_NODISCARD EngineResult asset_registry_get_state(
    const AssetRegistry *registry,
    AssetHandle handle,
    AssetLoadState *out_state);

ENGINE_NODISCARD EngineResult asset_registry_reload(
    AssetRegistry *registry,
    AssetHandle handle);

ENGINE_NODISCARD EngineResult asset_registry_reload_by_id(
    AssetRegistry *registry,
    AssetId asset_id);

size_t asset_registry_active_count(
    const AssetRegistry *registry);

#endif
