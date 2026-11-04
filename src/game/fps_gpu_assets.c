#include "game/fps_gpu_assets.h"
#include <math.h>
#include "assets/loader_font_atlas.h"
#include "core/core_defs.h"
#include "game/fps_gpu_mesh_assets.h"
#include "game/fps_ui_menu.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_ui_renderer_defs.h"
#include "game/fps_ui_theme.h"
#include "game/fps_weapon_defs.h"
#include "renderer/passes_3d/mesh_pipeline.h"

static EngineResult load_and_upload_font(
    FpsGpuView *view, VfsContext *vfs, const char *path, AssetFontAtlas **out_font, RhiTextureHandle *out_tex)
{
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(vfs, string_view_from_cstr(path), view->allocator, &bytes, &count);
    if (status != ENGINE_RESULT_OK) return status;

    void *data = NULL;
    status = loader_font_atlas_load(view->allocator, bytes, count, &data);
    engine_result_ignore(allocator_free(view->allocator, bytes, count));
    if (status != ENGINE_RESULT_OK) return status;

    AssetFontAtlas *font = (AssetFontAtlas *)data;
    size_t pixel_count = (size_t)font->atlas_width * (size_t)font->atlas_height;
    size_t rgba_bytes = pixel_count * sizeof(uint32_t);
    uint32_t *rgba = NULL;
    status = allocator_alloc(view->allocator, rgba_bytes, _Alignof(uint32_t), (void **)&rgba);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(loader_font_atlas_unload(view->allocator, font));
        return status;
    }
    for (size_t i = SIZE_ZERO; i < pixel_count; ++i) {
        uint32_t a = font->atlas_pixels != NULL ? (uint32_t)font->atlas_pixels[i] : U32_ZERO;
        rgba[i] = (a << FPS_UI_ALPHA_BYTE_SHIFT) | FPS_UI_RGB_WHITE_MASK;
    }
    RhiTextureDesc desc = {
        RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM, font->atlas_width, font->atlas_height,
        U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING
    };
    status = rhi_device_create_texture(view->device, &desc, out_tex);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_texture(view->device, *out_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
            font->atlas_width, font->atlas_height, rgba, (size_t)font->atlas_width * sizeof(uint32_t));
    }
    engine_result_ignore(allocator_free(view->allocator, rgba, rgba_bytes));
    if (status == ENGINE_RESULT_OK) {
        *out_font = font;
    } else {
        engine_result_ignore(loader_font_atlas_unload(view->allocator, font));
    }
    return status;
}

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

static EngineResult upload_tracer_buffers(FpsGpuView *view)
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
    return rhi_device_update_buffer(view->device, view->tracer_ib, SIZE_ZERO, indices, ib_bytes);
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
        status = mesh_pipeline_create_alpha_effects(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_FRAGMENT_SHADER), &view->alpha_effect_pipeline);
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
    if (status == ENGINE_RESULT_OK) {
        status = upload_quad(view);
    }
    if (status == ENGINE_RESULT_OK) {
        status = upload_tracer_buffers(view);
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
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_ui(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_UI_VERTEX_SHADER), string_view_from_cstr(FPS_UI_FRAGMENT_SHADER), &view->ui_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = load_and_upload_font(view, vfs, FPS_UI_FONT_REGULAR_PATH, &view->font_regular, &view->font_texture_regular);
    }
    if (status == ENGINE_RESULT_OK) {
        status = load_and_upload_font(view, vfs, FPS_UI_FONT_BOLD_PATH, &view->font_bold, &view->font_texture_bold);
    }
    if (status == ENGINE_RESULT_OK) {
        FpsUiRenderer *uir = NULL;
        status = allocator_alloc_zeroed(view->allocator, sizeof(*uir), _Alignof(FpsUiRenderer), (void **)&uir);
        if (status == ENGINE_RESULT_OK) {
            FpsUiRendererDesc udesc = {
                .pipeline = view->ui_pipeline,
                .sampler = view->sampler,
                .white_texture = view->albedos[FPS_GPU_CUBE_SLOT],
                .font_regular = view->font_regular,
                .font_bold = view->font_bold,
                .font_texture_regular = view->font_texture_regular,
                .font_texture_bold = view->font_texture_bold,
                .canvas_width = (float)view->width,
                .canvas_height = (float)view->height
            };
            status = fps_ui_renderer_init(uir, view->allocator, view->device, &udesc);
            if (status == ENGINE_RESULT_OK) {
                view->ui_renderer = uir;
                status = fps_ui_theme_load(vfs, view->allocator, &uir->theme);
            }
            if (status == ENGINE_RESULT_OK) {
                status = fps_ui_menu_prefs_load(&uir->menu.prefs, vfs, FPS_MENU_PREFS_URI, view->allocator);
            }
            if (status == ENGINE_RESULT_OK) {
                uir->theme.text_scale = uir->menu.prefs.text_scale;
                uir->feedback.reduced_motion = uir->menu.prefs.reduced_motion;
                status = fps_hud_layout_compute(&uir->theme, uir->canvas_width, uir->canvas_height, &uir->layout);
            }
            if (status == ENGINE_RESULT_OK) {
                status = fps_ui_menu_layout(&uir->menu, uir->canvas_width, uir->canvas_height);
            }
            if (engine_result_is_error(status) && view->ui_renderer == NULL) {
                engine_result_ignore(allocator_free(view->allocator, uir, sizeof(*uir)));
            }
        }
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
    if (view->ui_renderer != NULL) {
        engine_result_ignore(fps_ui_renderer_resize(view->ui_renderer, (float)width, (float)height));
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
