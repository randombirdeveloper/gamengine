#include "game/fps_gpu_mesh_assets.h"
#include "assets/asset_registry.h"
#include "assets/loader_mesh_3d.h"
#include "assets/loader_skinned_mesh.h"
#include "assets/loader_skeleton.h"
#include "assets/loader_texture.h"
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "game/fps_view_mesh.h"
#include "game/fps_animation_presentation_defs.h"

static EngineResult validate_skin(AssetRegistry *registry, const AssetSkinnedMesh *mesh, uint32_t slot)
{
    static const char *const keys[] = FPS_ANIMATION_SKELETON_KEYS;
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(keys[slot]), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    const AssetSkeleton *skeleton = data;
    if (status == ENGINE_RESULT_OK && (skeleton == NULL || skeleton->joint_count > SKINNED_MESH_MAX_JOINTS)) {
        status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    for (uint32_t vertex = U32_ZERO; status == ENGINE_RESULT_OK && vertex < mesh->vertex_count; vertex += U32_ONE) {
        for (uint32_t influence = U32_ZERO; influence < SKINNED_MESH_MAX_INFLUENCES; influence += U32_ONE) {
            if (mesh->vertices[vertex].joint_indices[influence] >= skeleton->joint_count) {
                status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
                break;
            }
        }
    }
    EngineResult released = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? released : status;
}

static EngineResult upload_asset(FpsGpuView *view, AssetRegistry *registry, const char *key, uint32_t slot)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(key), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    if (status == ENGINE_RESULT_OK && data == NULL) { status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    if (status == ENGINE_RESULT_OK) { status = mesh_gpu_upload(view->device, data, &view->meshes[slot]); }
    EngineResult release_status = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? release_status : status;
}

static EngineResult upload_skinned_asset(FpsGpuView *view, AssetRegistry *registry, const char *key, uint32_t slot)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(key), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    if (status == ENGINE_RESULT_OK && data == NULL) { status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    if (status == ENGINE_RESULT_OK) { status = validate_skin(registry, data, slot); }
    if (status == ENGINE_RESULT_OK) { status = skinned_mesh_gpu_upload(view->device, data, &view->skinned_meshes[slot]); }
    EngineResult release_status = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? release_status : status;
}

static EngineResult upload_named_texture(FpsGpuView *view, AssetRegistry *registry, const char *key, RhiTextureHandle *out_tex)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(registry, string_view_from_cstr(key), &handle);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = asset_registry_get_data(registry, handle, &data);
    const AssetTexture *texture = data;
    if (status == ENGINE_RESULT_OK && (texture == NULL || texture->channels != TEXTURE_DEFAULT_CHANNELS)) { status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    if (status == ENGINE_RESULT_OK) {
        RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, texture->width, texture->height,
            U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
        status = rhi_device_create_texture(view->device, &desc, out_tex);
        if (status == ENGINE_RESULT_OK) {
            status = rhi_device_update_texture(view->device, *out_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
                texture->width, texture->height, texture->pixels, (size_t)texture->width * texture->channels);
        }
    }
    EngineResult release_status = asset_registry_release(registry, handle);
    return status == ENGINE_RESULT_OK ? release_status : status;
}

static EngineResult upload_albedo(FpsGpuView *view, AssetRegistry *registry, const char *key, uint32_t slot)
{
    return upload_named_texture(view, registry, key, &view->albedos[slot]);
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
    EngineResult status = asset_manifest_create(view->allocator, FPS_GPU_MANIFEST_CAPACITY, &manifest);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = asset_manifest_load_vfs(view->allocator, vfs, string_view_from_cstr(FPS_GPU_ASSET_MANIFEST), &manifest);
    if (status == ENGINE_RESULT_OK) { status = asset_registry_create(view->allocator, vfs, &manifest, FPS_GPU_MANIFEST_CAPACITY, &registry); }
    AssetLoaderVTable loader = {0};
    if (status == ENGINE_RESULT_OK) { status = loader_mesh_3d_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    if (status == ENGINE_RESULT_OK) { status = loader_texture_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    if (status == ENGINE_RESULT_OK) { status = loader_skinned_mesh_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    if (status == ENGINE_RESULT_OK) { status = loader_skeleton_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&registry, &loader); }
    static const char *const albedo_keys[] = FPS_GPU_ALBEDO_KEYS;
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < count; index += INDEX_STEP) {
        status = upload_asset(view, &registry, keys[index], (uint32_t)(index + INDEX_STEP));
        if (status == ENGINE_RESULT_OK) { status = upload_albedo(view, &registry, albedo_keys[index], (uint32_t)(index + INDEX_STEP)); }
    }
    if (status == ENGINE_RESULT_OK) {
        status = upload_skinned_asset(view, &registry, FPS_GPU_ASSET_ARMS_SMESH, FPS_SKINNED_SLOT_ARMS);
        if (status == ENGINE_RESULT_OK) { view->has_arms_skinned = true; }
        if (status == ENGINE_RESULT_OK) { status = upload_skinned_asset(view, &registry, FPS_GPU_ASSET_ZOMBIE_SMESH, FPS_SKINNED_SLOT_ZOMBIE); }
        if (status == ENGINE_RESULT_OK) { view->has_zombie_skinned = true; }
        if (status == ENGINE_RESULT_OK) {
            engine_result_ignore(upload_named_texture(view, &registry, FPS_GPU_FLASH_ALBEDO_KEY, &view->flash_albedo));
            static const char *const decal_albedos[] = FPS_GPU_DECAL_ALBEDO_KEYS;
            static const char *const decal_normals[] = FPS_GPU_DECAL_NORMAL_KEYS;
            for (uint32_t d = U32_ZERO; d < FPS_GPU_DECAL_COUNT; d += U32_ONE) {
                engine_result_ignore(upload_named_texture(view, &registry, decal_albedos[d], &view->decal_albedos[d]));
                engine_result_ignore(upload_named_texture(view, &registry, decal_normals[d], &view->decal_normals[d]));
            }
        }
    }
    if (registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&registry)); }
    engine_result_ignore(asset_manifest_destroy(&manifest));
    return status;
}
