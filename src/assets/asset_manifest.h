#ifndef ASSETS_ASSET_MANIFEST_H
#define ASSETS_ASSET_MANIFEST_H

#include "assets/asset_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct AssetManifest {
    Allocator *allocator;
    AssetManifestRecord *records;
    size_t count;
    size_t capacity;
} AssetManifest;

ENGINE_NODISCARD EngineResult asset_manifest_create(
    Allocator *allocator,
    size_t initial_capacity,
    AssetManifest *out_manifest);

ENGINE_NODISCARD EngineResult asset_manifest_destroy(
    AssetManifest *manifest);

ENGINE_NODISCARD EngineResult asset_manifest_add_record(
    AssetManifest *manifest,
    const AssetManifestRecord *record);

ENGINE_NODISCARD EngineResult asset_manifest_find_by_id(
    const AssetManifest *manifest,
    AssetId asset_id,
    const AssetManifestRecord **out_record);

ENGINE_NODISCARD EngineResult asset_manifest_find_by_name(
    const AssetManifest *manifest,
    StringView logical_name,
    const AssetManifestRecord **out_record);

ENGINE_NODISCARD EngineResult asset_manifest_parse_text(
    Allocator *scratch_allocator,
    StringView text,
    AssetManifest *out_manifest);

ENGINE_NODISCARD EngineResult asset_manifest_load_vfs(
    Allocator *scratch_allocator,
    const VfsContext *vfs,
    StringView uri,
    AssetManifest *out_manifest);

AssetTypeId asset_manifest_resolve_type(
    StringView type_name);

#endif
