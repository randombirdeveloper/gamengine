#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_lighting.h"
#include <math.h>
#include <string.h>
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
        status = mesh_pipeline_create(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_THERMAL_FRAGMENT_SHADER), false, &view->thermal_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_skinned(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_SKINNED_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_THERMAL_FRAGMENT_SHADER), false, &view->thermal_skinned_pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = mesh_pipeline_create_decals(view->device, view->allocator, vfs,
            string_view_from_cstr(FPS_GPU_DECAL_VERTEX_SHADER), string_view_from_cstr(FPS_GPU_DECAL_FRAGMENT_SHADER), &view->decal_pipeline);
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
        status = fps_gpu_mesh_assets_upload_primitives(view);
    }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_lighting_create(view, vfs); }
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
        sampler.min_filter = RHI_FILTER_MODE_LINEAR;
        sampler.mag_filter = RHI_FILTER_MODE_LINEAR;
        status = rhi_device_create_sampler(view->device, &sampler, &view->ui_sampler);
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
                .landing_bg_texture = view->landing_bg_texture,
                .pipeline = view->ui_pipeline,
                .sampler = view->ui_sampler,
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
                memcpy(uir->shop_images, view->shop_images, sizeof(uir->shop_images));
                fps_ui_renderer_set_vfs(uir, vfs);
                fps_ui_renderer_set_action_map(uir, view->action_map);
                uir->i18n = view->i18n;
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
