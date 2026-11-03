#include "game/fps_gpu_assets.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets.h"
#include "game/fps_weapon_defs.h"
#include "renderer/passes_3d/mesh_pipeline.h"

static EngineResult upload_cube(FpsGpuView *view)
{
    static const Vec3 positions[FPS_GPU_CUBE_VERTEX_COUNT] = FPS_GPU_CUBE_POSITIONS;
    uint32_t indices[FPS_GPU_CUBE_INDEX_COUNT] = FPS_GPU_CUBE_INDICES;
    Vertex3D vertices[FPS_GPU_CUBE_VERTEX_COUNT] = {0};
    for (uint32_t index = U32_ZERO; index < FPS_GPU_CUBE_VERTEX_COUNT; index += U32_ONE) {
        vertices[index].position = positions[index];
    }
    AssetMesh3D source = {0};
    source.vertices = vertices;
    source.indices = indices;
    source.vertex_count = FPS_GPU_CUBE_VERTEX_COUNT;
    source.index_count = FPS_GPU_CUBE_INDEX_COUNT;
    EngineResult status = mesh_gpu_upload(view->device, &source, &view->meshes[FPS_GPU_CUBE_SLOT]);
    const uint32_t white = FPS_GPU_WHITE_PIXEL;
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, U32_ONE, U32_ONE,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    if (status == ENGINE_RESULT_OK) { status = rhi_device_create_texture(view->device, &desc, &view->albedos[FPS_GPU_CUBE_SLOT]); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_update_texture(view->device, view->albedos[FPS_GPU_CUBE_SLOT],
        U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO, U32_ONE, U32_ONE, &white, sizeof(white)); }
    return status;
}

EngineResult fps_gpu_assets_init(FpsGpuView *view, VfsContext *vfs)
{
    if (view == NULL || view->device == NULL || view->allocator == NULL || vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = fps_render_settings_load(view->allocator, vfs, &view->settings);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = mesh_pipeline_create(view->device, view->allocator, vfs,
        string_view_from_cstr(FPS_GPU_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_FRAGMENT_SHADER), false, &view->pipeline);
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_decals(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_FRAGMENT_SHADER), &view->decal_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_effects(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_FRAGMENT_SHADER), &view->effect_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_skinned(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_SKINNED_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_SKINNED_FRAGMENT_SHADER), false, &view->skinned_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_HUD_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_HUD_FRAGMENT_SHADER), true, &view->hud_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = upload_cube(view);
    }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_mesh_assets_upload(view, vfs); }
    RhiSamplerDesc sampler = {0};
    sampler.min_filter = RHI_FILTER_MODE_NEAREST;
    sampler.mag_filter = RHI_FILTER_MODE_NEAREST;
    sampler.mipmap_mode = RHI_FILTER_MODE_NEAREST;
    sampler.address_u = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    sampler.address_v = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    sampler.address_w = RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE;
    sampler.max_anisotropy = FPS_F32_ONE;
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_create_sampler(view->device, &sampler, &view->sampler);
    }
    return status;
}

EngineResult fps_gpu_assets_resize(FpsGpuView *view, uint32_t width, uint32_t height)
{
    if (view == NULL || width == U32_ZERO || height == U32_ZERO || view->settings.hud_reference_height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (view->width == width && view->height == height) {
        return ENGINE_RESULT_OK;
    }
    double scale = (double)height / view->settings.hud_reference_height;
    if (scale < (double)FPS_F32_ONE) { scale = (double)FPS_F32_ONE; }
    uint32_t hud_width = (uint32_t)ceil((double)width / scale);
    uint32_t hud_height = (uint32_t)ceil((double)height / scale);
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(hud_width, hud_height, &bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(bytes, sizeof(uint32_t), &bytes);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    uint32_t *pixels = NULL;
    status = allocator_alloc_zeroed(view->allocator, bytes, _Alignof(uint32_t), (void **)&pixels);
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_D32_FLOAT, width, height,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET};
    RhiTextureHandle depth = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle hud = RHI_TEXTURE_HANDLE_INVALID;
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_create_texture(view->device, &desc, &depth);
    }
    desc.format = RHI_TEXTURE_FORMAT_BGRA8_UNORM;
    desc.usage_flags = RHI_TEXTURE_USAGE_SAMPLING;
    desc.width = hud_width;
    desc.height = hud_height;
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_create_texture(view->device, &desc, &hud);
    }
    if (status != ENGINE_RESULT_OK) {
        if (pixels != NULL) { engine_result_ignore(allocator_free(view->allocator, pixels, bytes)); }
        if (rhi_texture_handle_is_valid(depth)) { engine_result_ignore(rhi_device_destroy_texture(view->device, depth)); }
        return status;
    }
    if (view->hud_pixels != NULL) {
        engine_result_ignore(allocator_free(view->allocator, view->hud_pixels, (size_t)view->hud_width * view->hud_height * sizeof(uint32_t)));
    }
    if (rhi_texture_handle_is_valid(view->depth)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->depth)); }
    if (rhi_texture_handle_is_valid(view->hud)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->hud)); }
    view->depth = depth;
    view->hud = hud;
    view->hud_pixels = pixels;
    view->width = width;
    view->height = height;
    view->hud_width = hud_width;
    view->hud_height = hud_height;
    return ENGINE_RESULT_OK;
}
