#include "game/fps_gpu_mesh_assets.h"
#include "assets/asset_registry.h"
#include "assets/loader_mesh_3d.h"
#include "assets/loader_skinned_mesh.h"
#include "assets/loader_skeleton.h"
#include "assets/loader_texture.h"
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "game/fps_graffiti_defs.h"
#include "game/fps_view_mesh.h"
#include "game/fps_animation_presentation_defs.h"

static EngineResult upload_cube(FpsGpuView *view)
{
    static const Vec3 positions[FPS_GPU_CUBE_VERTEX_COUNT] = FPS_GPU_CUBE_POSITIONS;
    static const Vec3 normals[FPS_GPU_CUBE_VERTEX_COUNT] = FPS_GPU_CUBE_NORMALS;
    uint32_t indices[FPS_GPU_CUBE_INDEX_COUNT] = FPS_GPU_CUBE_INDICES;
    Vertex3D vertices[FPS_GPU_CUBE_VERTEX_COUNT] = {0};
    for (uint32_t index = U32_ZERO; index < FPS_GPU_CUBE_VERTEX_COUNT; index += U32_ONE) {
        vertices[index].position = positions[index];
        vertices[index].normal = normals[index];
    }
    AssetMesh3D source = {0};
    source.vertices = vertices;
    source.indices = indices;
    source.vertex_count = FPS_GPU_CUBE_VERTEX_COUNT;
    source.index_count = FPS_GPU_CUBE_INDEX_COUNT;
    EngineResult status = mesh_gpu_upload(view->device, &source, &view->meshes[FPS_GPU_CUBE_SLOT]);
    const uint32_t white = FPS_GPU_WHITE_PIXEL;
    const uint32_t flat_normal = FPS_GPU_FLAT_NORMAL_PIXEL;
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    if (status == ENGINE_RESULT_OK) { status = rhi_device_create_texture(view->device, &desc, &view->albedos[FPS_GPU_CUBE_SLOT]); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_texture(view->device, view->albedos[FPS_GPU_CUBE_SLOT],
            U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO, U32_ONE, U32_ONE, &white, sizeof(white));
    }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_create_texture(view->device, &desc, &view->flat_normal_texture); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_texture(view->device, view->flat_normal_texture,
            U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO, U32_ONE, U32_ONE, &flat_normal, sizeof(flat_normal));
    }
    return status;
}

static EngineResult upload_quad(FpsGpuView *view)
{
    static const Vec3 positions[FPS_GPU_QUAD_VERTEX_COUNT] = FPS_GPU_QUAD_POSITIONS;
    static const Vec3 normals[FPS_GPU_QUAD_VERTEX_COUNT] = FPS_GPU_QUAD_NORMALS;
    static const Vec2 uvs[FPS_GPU_QUAD_VERTEX_COUNT] = FPS_GPU_QUAD_UVS;
    uint32_t indices[FPS_GPU_QUAD_INDEX_COUNT] = FPS_GPU_QUAD_INDICES;
    Vertex3D vertices[FPS_GPU_QUAD_VERTEX_COUNT] = {0};
    for (uint32_t i = U32_ZERO; i < FPS_GPU_QUAD_VERTEX_COUNT; i += U32_ONE) {
        vertices[i].position = positions[i];
        vertices[i].normal = normals[i];
        vertices[i].uv0 = uvs[i];
    }
    AssetMesh3D source = {0};
    source.vertices = vertices;
    source.indices = indices;
    source.vertex_count = FPS_GPU_QUAD_VERTEX_COUNT;
    source.index_count = FPS_GPU_QUAD_INDEX_COUNT;
    return mesh_gpu_upload(view->device, &source, &view->quad_mesh);
}

static EngineResult upload_tracer_and_decal_buffers(FpsGpuView *view)
{
    RhiBufferDesc vb_desc = {
        (size_t)FPS_EFFECTS_MAX_TRACERS * TRACER_PASS_VERTICES_PER_RIBBON * sizeof(Vertex3D),
        RHI_BUFFER_USAGE_VERTEX
    };
    EngineResult status = rhi_device_create_buffer(view->device, &vb_desc, &view->tracer_vb);
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t ib_bytes = (size_t)FPS_EFFECTS_MAX_TRACERS * TRACER_PASS_INDICES_PER_RIBBON * sizeof(uint32_t);
    RhiBufferDesc ib_desc = {ib_bytes, RHI_BUFFER_USAGE_INDEX};
    status = rhi_device_create_buffer(view->device, &ib_desc, &view->tracer_ib);
    if (status != ENGINE_RESULT_OK) { return status; }
    uint32_t indices[FPS_EFFECTS_MAX_TRACERS * TRACER_PASS_INDICES_PER_RIBBON];
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_TRACERS; i += U32_ONE) {
        uint32_t base_v = i * TRACER_PASS_VERTICES_PER_RIBBON;
        uint32_t base_i = i * TRACER_PASS_INDICES_PER_RIBBON;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_0] = base_v + TRACER_PASS_IDX_0;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_1] = base_v + TRACER_PASS_IDX_1;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_2] = base_v + TRACER_PASS_IDX_2;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_3] = base_v + TRACER_PASS_IDX_0;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_4] = base_v + TRACER_PASS_IDX_2;
        indices[base_i + FPS_GPU_TRACER_IB_OFFSET_5] = base_v + TRACER_PASS_IDX_3;
    }
    status = rhi_device_update_buffer(view->device, view->tracer_ib, SIZE_ZERO, indices, ib_bytes);
    if (status != ENGINE_RESULT_OK) { return status; }
    RhiBufferDesc decal_vb_desc = {
        (size_t)(FPS_DECAL_DEFAULT_CAPACITY + FPS_GRAFFITI_MAX_DECALS) * DECAL_PASS_MAX_POLY_VERTS * sizeof(Vertex3D),
        RHI_BUFFER_USAGE_VERTEX
    };
    status = rhi_device_create_buffer(view->device, &decal_vb_desc, &view->decal_vb);
    if (status != ENGINE_RESULT_OK) { return status; }
    RhiBufferDesc decal_ib_desc = {
        (size_t)(FPS_DECAL_DEFAULT_CAPACITY + FPS_GRAFFITI_MAX_DECALS) * DECAL_PASS_MAX_POLY_INDICES * sizeof(uint32_t),
        RHI_BUFFER_USAGE_INDEX
    };
    return rhi_device_create_buffer(view->device, &decal_ib_desc, &view->decal_ib);
}

EngineResult fps_gpu_mesh_assets_upload_primitives(FpsGpuView *view)
{
    if (view == NULL || view->device == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = upload_cube(view);
    if (status == ENGINE_RESULT_OK) { status = upload_quad(view); }
    if (status == ENGINE_RESULT_OK) { status = upload_tracer_and_decal_buffers(view); }
    return status;
}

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
        if (status == ENGINE_RESULT_OK) { status = upload_named_texture(view, &registry, albedo_keys[index], &view->albedos[index + INDEX_STEP]); }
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
            engine_result_ignore(upload_named_texture(view, &registry, FPS_GRAFFITI_ASSET_ATLAS_KEY, &view->graffiti_albedo));
            for (uint32_t d = U32_ZERO; d < FPS_GPU_DECAL_COUNT; d += U32_ONE) {
                engine_result_ignore(upload_named_texture(view, &registry, decal_albedos[d], &view->decal_albedos[d]));
                engine_result_ignore(upload_named_texture(view, &registry, decal_normals[d], &view->decal_normals[d]));
            }
        }
    }
    if (status == ENGINE_RESULT_OK) { status = upload_named_texture(view, &registry, FPS_GPU_LANDING_KEY, &view->landing_bg_texture); }
    static const char *const shop_keys[] = FPS_GPU_SHOP_KEYS;
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_SHOP_ITEM_COUNT; index += U32_ONE) {
        status = upload_named_texture(view, &registry, shop_keys[index], &view->shop_images[index]);
    }
    if (registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&registry)); }
    engine_result_ignore(asset_manifest_destroy(&manifest));
    return status;
}
