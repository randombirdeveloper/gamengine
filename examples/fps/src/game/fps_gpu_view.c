#include "game/fps_gpu_view.h"
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "game/fps_gpu_assets.h"
#include "game/fps_gpu_frame.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_view_hud.h"

void fps_gpu_view_set_hud_texts(FpsGpuView *view, const struct FpsHudTexts *texts)
{
    if (view != NULL) {
        view->hud_texts = texts;
        if (view->ui_renderer != NULL) { fps_ui_renderer_set_hud_texts(view->ui_renderer, texts); }
    }
}

void fps_gpu_view_set_input_context(FpsGpuView *view, const struct InputActionMap *action_map, struct I18nContext *i18n)
{
    if (view == NULL) { return; }
    view->action_map = action_map;
    view->i18n = i18n;
    if (view->ui_renderer != NULL) {
        fps_ui_renderer_set_action_map(view->ui_renderer, action_map);
        view->ui_renderer->i18n = i18n;
    }
}

void fps_gpu_view_set_frame_clock(FpsGpuView *view, uint64_t frame_id, float frame_delta_time)
{
    if (view == NULL) { return; }
    view->current_frame_id = frame_id;
    view->frame_delta_time = frame_delta_time;
    view->has_frame_clock = true;
    if (view->ui_renderer != NULL) {
        fps_ui_renderer_set_frame_clock(view->ui_renderer, frame_id, frame_delta_time);
    }
}

EngineResult fps_gpu_view_create(Allocator *allocator, RhiDevice *device, VfsContext *vfs, FpsGpuView **out_view)
{
    if (out_view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_view = NULL;
    if (allocator == NULL || device == NULL || vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsGpuView *view = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(*view), _Alignof(FpsGpuView), (void **)&view);
    if (status != ENGINE_RESULT_OK) { return status; }
    view->allocator = allocator;
    view->device = device;
    view->pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->decal_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->effect_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->alpha_effect_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->hud_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->skinned_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->thermal_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->lit_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->lit_skinned_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->lit_decal_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->thermal_skinned_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->ui_pipeline = RHI_PIPELINE_HANDLE_INVALID;
    view->depth = RHI_TEXTURE_HANDLE_INVALID;
    view->hud = RHI_TEXTURE_HANDLE_INVALID;
    view->font_texture_regular = RHI_TEXTURE_HANDLE_INVALID;
    view->font_texture_bold = RHI_TEXTURE_HANDLE_INVALID;
    view->flash_albedo = RHI_TEXTURE_HANDLE_INVALID;
    view->flat_normal_texture = RHI_TEXTURE_HANDLE_INVALID;
    view->graffiti_albedo = RHI_TEXTURE_HANDLE_INVALID;
    view->sampler = RHI_SAMPLER_HANDLE_INVALID;
    for (uint32_t index = U32_ZERO; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        view->albedos[index] = RHI_TEXTURE_HANDLE_INVALID;
        view->meshes[index].vertices = RHI_BUFFER_HANDLE_INVALID;
        view->meshes[index].indices = RHI_BUFFER_HANDLE_INVALID;
    }
    for (uint32_t index = U32_ZERO; index < FPS_SKINNED_MESH_COUNT; index += U32_ONE) {
        view->skinned_meshes[index].vertices = RHI_BUFFER_HANDLE_INVALID;
        view->skinned_meshes[index].indices = RHI_BUFFER_HANDLE_INVALID;
    }
    view->quad_mesh.vertices = RHI_BUFFER_HANDLE_INVALID;
    view->quad_mesh.indices = RHI_BUFFER_HANDLE_INVALID;
    view->tracer_vb = RHI_BUFFER_HANDLE_INVALID;
    view->tracer_ib = RHI_BUFFER_HANDLE_INVALID;
    view->decal_vb = RHI_BUFFER_HANDLE_INVALID;
    view->decal_ib = RHI_BUFFER_HANDLE_INVALID;
    for (uint32_t j = U32_ZERO; j < SKINNED_MESH_MAX_JOINTS; j += U32_ONE) {
        view->arms_palette[j] = mat4_identity();
        for (uint32_t index = U32_ZERO; index < FPS_MONSTER_MAX_COUNT; index += U32_ONE) { view->monster_palettes[index][j] = mat4_identity(); }
    }
    view->arms_joint_count = SKINNED_MESH_MAX_JOINTS;
    view->zombie_joint_count = SKINNED_MESH_MAX_JOINTS;
    FpsMuzzleEffectsConfig effects_cfg = {0};
    FpsDecalConfig decal_cfg = {0};
    FpsInteractionTuning interaction_tuning = {0};
    status = fps_muzzle_effects_config_load(allocator, vfs, &effects_cfg);
    if (status == ENGINE_RESULT_OK) { status = fps_decal_config_load(allocator, vfs, &decal_cfg); }
    if (status == ENGINE_RESULT_OK) { status = fps_interaction_tuning_load(allocator, vfs, &interaction_tuning); }
    if (status == ENGINE_RESULT_OK) { status = fps_muzzle_effects_init(&view->effects, &effects_cfg); }
    if (status == ENGINE_RESULT_OK) { status = fps_impact_pool_init(&view->impact_pool, allocator, &decal_cfg); }
    if (status == ENGINE_RESULT_OK) {
        status = fps_magazine_pool_init_with_tuning(
            &view->magazine_pool, &interaction_tuning.magazine);
    }
    if (status == ENGINE_RESULT_OK) { status = fps_hud_model_init(&view->hud_model); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_list_init(&view->commands, allocator, RHI_MAX_RECORDED_COMMANDS); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_assets_init(view, vfs); }
    if (status == ENGINE_RESULT_OK) { status = fps_animation_presentation_create(allocator, vfs, &view->animation); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_wait_idle(view->device); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_gpu_view_destroy(view));
        return status;
    }
    *out_view = view;
    return ENGINE_RESULT_OK;
}

EngineResult fps_gpu_view_reset(FpsGpuView *view)
{
    if (view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = fps_muzzle_effects_reset(&view->effects, U32_ONE);
    if (status == ENGINE_RESULT_OK) {
        status = fps_impact_pool_reset(&view->impact_pool);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_magazine_pool_clear(&view->magazine_pool);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_hud_model_init(&view->hud_model);
    }
    for (uint32_t j = U32_ZERO; j < SKINNED_MESH_MAX_JOINTS; j += U32_ONE) {
        view->arms_palette[j] = mat4_identity();
        for (uint32_t index = U32_ZERO; index < FPS_MONSTER_MAX_COUNT; index += U32_ONE) { view->monster_palettes[index][j] = mat4_identity(); }
    }
    return status;
}

EngineResult fps_gpu_view_consume_feedback_event(FpsGpuView *view, const FpsFeedbackEvent *event, const FpsHospital *hospital)
{
    if (view == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = fps_muzzle_effects_consume_event(&view->effects, event);
    if (status == ENGINE_RESULT_OK && event->kind == FPS_FEEDBACK_IMPACT) {
        status = fps_impact_pool_add(&view->impact_pool, event, hospital);
    }
    if (status == ENGINE_RESULT_OK && event->kind == FPS_FEEDBACK_MAGAZINE_DROP) {
        status = fps_magazine_pool_spawn(&view->magazine_pool, event->weapon, event->origin, event->position);
    }
    return status;
}

EngineResult fps_gpu_view_consume_hud_event(FpsGpuView *view, const FpsFeedbackEvent *event)
{
    if (view == NULL || event == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (event->kind == FPS_FEEDBACK_DAMAGE) {
        EngineResult status = fps_hud_model_feed_damage(&view->hud_model, event->damage);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (view->ui_renderer != NULL) {
            status = fps_ui_feedback_on_damage(&view->ui_renderer->feedback, event->damage);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_gpu_view_update_effects(FpsGpuView *view, float delta_time, const FpsHospital *hospital)
{
    if (view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    view->last_delta_time = delta_time;
    EngineResult status = fps_muzzle_effects_update(&view->effects, delta_time);
    if (status == ENGINE_RESULT_OK) {
        status = fps_impact_pool_update(&view->impact_pool, delta_time, hospital);
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_magazine_pool_update(&view->magazine_pool, delta_time, hospital);
    }
    if (status == ENGINE_RESULT_OK && !view->has_frame_clock) {
        status = fps_hud_model_update_timers(&view->hud_model, delta_time);
        view->hud_timers_updated_in_tick = true;
    }
    return status;
}

EngineResult fps_gpu_view_render(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || game->monster_count > FPS_MONSTER_MAX_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    RhiFrameInfo frame = {0};
    EngineResult status = rhi_device_begin_frame(view->device, &frame);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (!frame.is_renderable) { return rhi_device_end_frame(view->device); }
    status = fps_gpu_assets_resize(view, frame.width, frame.height);
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_frame_prepare_hud(view, game); }
    RhiTextureHandle target = RHI_TEXTURE_HANDLE_INVALID;
    uint32_t width = U32_ZERO;
    uint32_t height = U32_ZERO;
    if (status == ENGINE_RESULT_OK) { status = rhi_device_acquire_swapchain_texture(view->device, &target, &width, &height); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_frame_record(view, game, target); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_submit_command_list(view->device, &view->commands); }
    EngineResult end_status = rhi_device_end_frame(view->device);
    return status == ENGINE_RESULT_OK ? end_status : status;
}

EngineResult fps_gpu_view_destroy(FpsGpuView *view)
{
    if (view == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    engine_result_ignore(rhi_device_wait_idle(view->device));
    if (rhi_sampler_handle_is_valid(view->ui_sampler)) { engine_result_ignore(rhi_device_destroy_sampler(view->device, view->ui_sampler)); }
    if (rhi_texture_handle_is_valid(view->landing_bg_texture)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->landing_bg_texture)); }
    for (uint32_t index = U32_ZERO; index < FPS_SHOP_ITEM_COUNT; index += U32_ONE) {
        if (rhi_texture_handle_is_valid(view->shop_images[index])) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->shop_images[index])); }
    }
    if (view->animation != NULL) { engine_result_ignore(fps_animation_presentation_destroy(view->animation)); }
    for (uint32_t index = U32_ZERO; index < FPS_GPU_MESH_COUNT; index += U32_ONE) {
        engine_result_ignore(mesh_gpu_release(view->device, &view->meshes[index]));
        if (rhi_texture_handle_is_valid(view->albedos[index])) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->albedos[index])); }
    }
    if (rhi_texture_handle_is_valid(view->flash_albedo)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->flash_albedo)); }
    if (rhi_texture_handle_is_valid(view->flat_normal_texture)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->flat_normal_texture)); }
    if (rhi_texture_handle_is_valid(view->graffiti_albedo)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->graffiti_albedo)); }
    for (uint32_t index = U32_ZERO; index < DECAL_PASS_MATERIAL_COUNT; index += U32_ONE) {
        if (rhi_texture_handle_is_valid(view->decal_albedos[index])) {
            engine_result_ignore(rhi_device_destroy_texture(view->device, view->decal_albedos[index]));
        }
        if (rhi_texture_handle_is_valid(view->decal_normals[index])) {
            engine_result_ignore(rhi_device_destroy_texture(view->device, view->decal_normals[index]));
        }
    }
    for (uint32_t index = U32_ZERO; index < FPS_SKINNED_MESH_COUNT; index += U32_ONE) {
        engine_result_ignore(mesh_gpu_release(view->device, &view->skinned_meshes[index]));
    }
    engine_result_ignore(mesh_gpu_release(view->device, &view->quad_mesh));
    if (rhi_buffer_handle_is_valid(view->tracer_vb)) { engine_result_ignore(rhi_device_destroy_buffer(view->device, view->tracer_vb)); }
    if (rhi_buffer_handle_is_valid(view->tracer_ib)) { engine_result_ignore(rhi_device_destroy_buffer(view->device, view->tracer_ib)); }
    if (rhi_buffer_handle_is_valid(view->decal_vb)) { engine_result_ignore(rhi_device_destroy_buffer(view->device, view->decal_vb)); }
    if (rhi_buffer_handle_is_valid(view->decal_ib)) { engine_result_ignore(rhi_device_destroy_buffer(view->device, view->decal_ib)); }
    if (rhi_pipeline_handle_is_valid(view->pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->thermal_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->thermal_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->lit_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->lit_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->lit_skinned_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->lit_skinned_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->lit_decal_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->lit_decal_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->thermal_skinned_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->thermal_skinned_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->decal_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->decal_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->effect_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->effect_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->alpha_effect_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->alpha_effect_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->skinned_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->skinned_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->hud_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->hud_pipeline)); }
    if (rhi_pipeline_handle_is_valid(view->ui_pipeline)) { engine_result_ignore(rhi_device_destroy_pipeline(view->device, view->ui_pipeline)); }
    if (view->ui_renderer != NULL) {
        engine_result_ignore(fps_ui_renderer_cleanup(view->ui_renderer));
        engine_result_ignore(allocator_free(view->allocator, view->ui_renderer, sizeof(*view->ui_renderer)));
        view->ui_renderer = NULL;
    }
    if (view->font_regular != NULL) {
        engine_result_ignore(loader_font_atlas_unload(view->allocator, view->font_regular));
        view->font_regular = NULL;
    }
    if (view->font_bold != NULL) {
        engine_result_ignore(loader_font_atlas_unload(view->allocator, view->font_bold));
        view->font_bold = NULL;
    }
    if (rhi_texture_handle_is_valid(view->font_texture_regular)) {
        engine_result_ignore(rhi_device_destroy_texture(view->device, view->font_texture_regular));
    }
    if (rhi_texture_handle_is_valid(view->font_texture_bold)) {
        engine_result_ignore(rhi_device_destroy_texture(view->device, view->font_texture_bold));
    }
    if (rhi_texture_handle_is_valid(view->depth)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->depth)); }
    if (rhi_texture_handle_is_valid(view->hud)) { engine_result_ignore(rhi_device_destroy_texture(view->device, view->hud)); }
    if (rhi_sampler_handle_is_valid(view->sampler)) { engine_result_ignore(rhi_device_destroy_sampler(view->device, view->sampler)); }
    engine_result_ignore(fps_impact_pool_destroy(&view->impact_pool));
    engine_result_ignore(rhi_cmd_list_cleanup(&view->commands));
    if (view->hud_pixels != NULL) {
        engine_result_ignore(allocator_free(view->allocator, view->hud_pixels, (size_t)view->hud_width * view->hud_height * sizeof(uint32_t)));
    }
    return allocator_free(view->allocator, view, sizeof(*view));
}
