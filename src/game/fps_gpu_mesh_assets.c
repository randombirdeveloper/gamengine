#include "game/fps_gpu_mesh_assets.h"
#include "assets/asset_registry.h"
#include "assets/loader_raw_binary.h"
#include "assets/mesh_obj_loader.h"
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "game/fps_view_mesh.h"

static EngineResult upload_asset(FpsGpuView *view, AssetRegistry *registry, const char *key, uint32_t slot)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(key), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    AssetMesh3D *mesh = NULL;
    if (status == ENGINE_RESULT_OK && data != NULL) {
        const AssetRawBinary *source = data;
        status = mesh_obj_load_from_bytes(view->allocator, source->bytes, source->byte_count, &mesh);
    } else if (status == ENGINE_RESULT_OK) {
        status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (status == ENGINE_RESULT_OK) {
        if (slot < FPS_GPU_ARMS_SLOT) { fps_view_mesh_normalize(mesh); }
        status = mesh_gpu_upload(view->device, mesh, &view->meshes[slot]);
    }
    fps_view_mesh_free(view->allocator, mesh);
    EngineResult release_status = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? release_status : status;
}

EngineResult fps_gpu_mesh_assets_upload(FpsGpuView *view, VfsContext *vfs)
{
    if (view == NULL || view->allocator == NULL || view->device == NULL || vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetManifest manifest = {0};
    AssetRegistry registry = {0};
    static const char *const keys[] = FPS_GPU_ASSET_KEYS;
    size_t count = sizeof(keys) / sizeof(keys[INDEX_FIRST]);
    EngineResult status = asset_manifest_create(view->allocator, count, &manifest);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = asset_manifest_load_vfs(view->allocator, vfs, string_view_from_cstr(FPS_GPU_ASSET_MANIFEST), &manifest);
    if (status == ENGINE_RESULT_OK) { status = asset_registry_create(view->allocator, vfs, &manifest, count, &registry); }
    AssetLoaderVTable loader = {0};
    if (status == ENGINE_RESULT_OK) { status = loader_raw_binary_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < count; index += INDEX_STEP) {
        status = upload_asset(view, &registry, keys[index], (uint32_t)(index + INDEX_STEP));
    }
    if (registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&registry)); }
    engine_result_ignore(asset_manifest_destroy(&manifest));
    return status;
}
