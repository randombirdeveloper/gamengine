#include "game/fps_gpu_frame.h"
#include "game/fps_gpu_lighting.h"
#include "game/fps_graffiti.h"
#include <string.h>
#include "game/fps_gpu_draw.h"
#include "game/fps_hud_model.h"
#include "game/fps_recoil.h"
#include "game/fps_ui_renderer.h"
#include "game/fps_view_hud.h"
#include "game/fps_weapon_pose.h"
#include "renderer/passes_3d/decal_pass.h"
#include "renderer/passes_3d/tracer_pass.h"
#include "renderer/rhi/rhi_uniforms.h"

static EngineResult begin_pass(
    FpsGpuView *view, RhiTextureHandle target, bool clear_color, bool depth, bool clear_depth, RhiPipelineHandle pipeline)
{
    RhiRenderPassDesc desc = {0};
    desc.color_attachment_count = U32_ONE;
    desc.color_attachments[INDEX_FIRST].texture = target;
    desc.color_attachments[INDEX_FIRST].load_op = clear_color ? RHI_LOAD_OP_CLEAR : RHI_LOAD_OP_LOAD;
    desc.color_attachments[INDEX_FIRST].store_op = RHI_STORE_OP_STORE;
    desc.has_depth_stencil = depth;
    desc.depth_stencil_attachment.texture = view->depth;
    desc.depth_stencil_attachment.load_op = clear_depth ? RHI_LOAD_OP_CLEAR : RHI_LOAD_OP_LOAD;
    desc.depth_stencil_attachment.store_op = RHI_STORE_OP_STORE;
    desc.depth_stencil_attachment.clear_depth = FPS_F32_ONE;
    EngineResult status = rhi_cmd_begin_render_pass(&view->commands, &desc);
    RhiViewport viewport = {FPS_F32_ZERO, FPS_F32_ZERO, (float)view->width, (float)view->height, FPS_F32_ZERO, FPS_F32_ONE};
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_set_viewport(&view->commands, &viewport); }
    if (status == ENGINE_RESULT_OK && rhi_pipeline_handle_is_valid(pipeline)) {
        status = rhi_cmd_bind_pipeline(&view->commands, pipeline);
    }
    return status;
}

EngineResult fps_gpu_frame_record(FpsGpuView *view, const FpsRenderSnapshot *game, RhiTextureHandle target)
{
    if (view == NULL || game == NULL || !rhi_texture_handle_is_valid(target)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    rhi_cmd_list_reset(&view->commands);
    bool thermal = fps_binoculars_is_active(&game->binoculars);
    view->thermal_surface = (Vec4){thermal ? game->binoculars.raise_blend : FPS_F32_ZERO,
        (float)game->binoculars.thermal_mode, view->settings.thermal_heat.x, FPS_F32_ZERO};
    view->world_lighting = true;
    EngineResult status = begin_pass(view, target, true, true, true, thermal ? view->thermal_pipeline : view->lit_pipeline);
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_lighting_prepare(view, game); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_world(view, game); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    if (status == ENGINE_RESULT_OK && !thermal && rhi_pipeline_handle_is_valid(view->decal_pipeline)) {
        status = begin_pass(view, target, false, true, false, view->lit_decal_pipeline);
        if (status == ENGINE_RESULT_OK) {
            status = rhi_cmd_push_uniforms(
                &view->commands, RHI_SHADER_STAGE_FRAGMENT, U32_ZERO, &view->lighting_uniforms, sizeof(view->lighting_uniforms));
        }
        if (status == ENGINE_RESULT_OK) {
            size_t graffiti_count = SIZE_ZERO;
            engine_result_ignore(fps_graffiti_extract_instances(
                &game->graffiti, view->decal_instances, FPS_DECAL_DEFAULT_CAPACITY, &graffiti_count));
            if (graffiti_count > SIZE_ZERO) {
                RhiTextureHandle graf_tex = rhi_texture_handle_is_valid(view->graffiti_albedo)
                    ? view->graffiti_albedo : view->albedos[FPS_GPU_CUBE_SLOT];
                DecalPassContext graf_ctx = {
                    .device = view->device,
                    .commands = &view->commands,
                    .pipeline = view->lit_decal_pipeline,
                    .vertex_buffer = view->decal_vb,
                    .index_buffer = view->decal_ib,
                    .albedo = graf_tex,
                    .material_albedos = {graf_tex, graf_tex, graf_tex, graf_tex},
                    .material_normals = {
                        view->flat_normal_texture, view->flat_normal_texture,
                        view->flat_normal_texture, view->flat_normal_texture
                    },
                    .sampler = view->sampler,
                    .view_projection = view->view_projection,
                    .index_count = DECAL_PASS_MAX_POLY_INDICES,
                    .normal_offset = FPS_F32_ZERO,
                    .staging_vertices = view->decal_staging_vertices,
                    .staging_vertex_capacity = (size_t)FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_VERTS,
                    .staging_indices = view->decal_staging_indices,
                    .staging_index_capacity = (size_t)FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_INDICES,
                    .default_normal = view->flat_normal_texture
                };
                engine_result_ignore(decal_pass_record(&graf_ctx, view->decal_instances, graffiti_count));
            }
            size_t decal_count = SIZE_ZERO;
            status = fps_impact_pool_extract_instances(
                &view->impact_pool, view->decal_instances, FPS_DECAL_DEFAULT_CAPACITY, &decal_count);
            if (status == ENGINE_RESULT_OK) {
                DecalPassContext decal_ctx = {
                    .device = view->device,
                    .commands = &view->commands,
                    .pipeline = view->lit_decal_pipeline,
                    .vertex_buffer = view->decal_vb,
                    .index_buffer = view->decal_ib,
                    .albedo = view->albedos[FPS_GPU_CUBE_SLOT],
                    .material_albedos = {
                        view->decal_albedos[FPS_GPU_SLOT_0], view->decal_albedos[FPS_GPU_SLOT_1],
                        view->decal_albedos[FPS_GPU_SLOT_2], view->decal_albedos[FPS_GPU_SLOT_3]
                    },
                    .material_normals = {
                        view->decal_normals[FPS_GPU_SLOT_0], view->decal_normals[FPS_GPU_SLOT_1],
                        view->decal_normals[FPS_GPU_SLOT_2], view->decal_normals[FPS_GPU_SLOT_3]
                    },
                    .sampler = view->sampler,
                    .view_projection = view->view_projection,
                    .index_count = DECAL_PASS_MAX_POLY_INDICES,
                    .normal_offset = view->impact_pool.normal_offset,
                    .staging_vertices = view->decal_staging_vertices,
                    .staging_vertex_capacity = (size_t)FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_VERTS,
                    .staging_indices = view->decal_staging_indices,
                    .staging_index_capacity = (size_t)FPS_DECAL_DEFAULT_CAPACITY * DECAL_PASS_MAX_POLY_INDICES,
                    .default_normal = view->flat_normal_texture,
                    .vertex_offset = (size_t)FPS_GRAFFITI_MAX_DECALS * DECAL_PASS_MAX_POLY_VERTS,
                    .index_offset = (size_t)FPS_GRAFFITI_MAX_DECALS * DECAL_PASS_MAX_POLY_INDICES
                };
                status = decal_pass_record(&decal_ctx, view->decal_instances, decal_count);
            }
        }
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    }
    if (status == ENGINE_RESULT_OK && !thermal && rhi_pipeline_handle_is_valid(view->effect_pipeline)) {
        status = begin_pass(view, target, false, true, false, view->effect_pipeline);
        if (status == ENGINE_RESULT_OK) {
            FpsWeaponPoseRequest pose_req = {
                &game->player, &game->weapons, game->elapsed_seconds,
                game->viewmodel_lower_weight, game->camera_orientation
            };
            FpsWeaponPose pose = {0};
            if (fps_weapon_pose_resolve(&pose_req, &pose) == ENGINE_RESULT_OK) {
                engine_result_ignore(fps_muzzle_effects_sync_muzzle(&view->effects, pose.muzzle));
            }
            TracerPassInstances pass_instances = {0};
            FpsMuzzleEffectsExtractParam extract_param = {
                view->tracer_instances, FPS_EFFECTS_MAX_TRACERS,
                view->flash_instances, FPS_EFFECTS_MAX_FLASHES,
                view->particle_instances, FPS_EFFECTS_MAX_PARTICLES
            };
            status = fps_muzzle_effects_extract_instances(&view->effects, &pass_instances, &extract_param);
            if (status == ENGINE_RESULT_OK) {
                TracerPassContext tracer_ctx = {
                    .device = view->device,
                    .commands = &view->commands,
                    .pipeline = view->effect_pipeline,
                    .alpha_pipeline = view->alpha_effect_pipeline,
                    .vertex_buffer = view->quad_mesh.vertices,
                    .index_buffer = view->quad_mesh.indices,
                    .quad_vertex_buffer = view->quad_mesh.vertices,
                    .quad_index_buffer = view->quad_mesh.indices,
                    .tracer_vertex_buffer = view->tracer_vb,
                    .tracer_index_buffer = view->tracer_ib,
                    .tracer_staging_vertices = view->tracer_staging_vertices,
                    .tracer_staging_capacity = (size_t)FPS_EFFECTS_MAX_TRACERS * TRACER_PASS_VERTICES_PER_RIBBON,
                    .albedo = view->albedos[FPS_GPU_CUBE_SLOT],
                    .flash_albedo = view->flash_albedo,
                    .sampler = view->sampler,
                    .view_projection = view->view_projection,
                    .index_count = view->quad_mesh.index_count,
                    .quad_index_count = view->quad_mesh.index_count,
                    .camera_position = vec3_create(game->player.position.x, game->player.position.y + game->player.current_eye_height, game->player.position.z),
                    .out_stats = NULL
                };
                status = tracer_pass_record(&tracer_ctx, &pass_instances);
            }
        }
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    }
    view->world_lighting = false;
    if (status == ENGINE_RESULT_OK) { status = begin_pass(view, target, false, true, true, view->pipeline); }
    if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_weapon(view, game); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
    if (status == ENGINE_RESULT_OK) {
        if (view->ui_renderer != NULL) {
            status = fps_ui_renderer_record(view->ui_renderer, &view->commands, target);
        } else {
            status = begin_pass(view, target, false, false, false, view->hud_pipeline);
            if (status == ENGINE_RESULT_OK) { status = fps_gpu_draw_hud(view, game); }
            if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&view->commands); }
        }
    }
    return status;
}

EngineResult fps_gpu_frame_prepare_hud(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || game->weapons.active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Mat4 vp = (view->width > U32_ZERO && view->height > U32_ZERO) ?
        fps_gpu_camera_matrix_snapshot(game, (float)view->width / (float)view->height,
            &view->settings, game->weapons.recoil.pitch_degrees, game->weapons.recoil.yaw_degrees) : view->view_projection;
    uint32_t sw = (view->ui_renderer != NULL) ? view->width : view->hud_width;
    uint32_t sh = (view->ui_renderer != NULL) ? view->height : view->hud_height;
    float dt = view->last_delta_time > FPS_F32_ZERO ? view->last_delta_time : FPS_F32_ZERO;
    float hud_dt = view->hud_timers_updated_in_tick ? FPS_F32_ZERO : dt;
    view->hud_timers_updated_in_tick = false;
    if (view->has_frame_clock) {
        if (view->current_frame_id != U64_ZERO && view->current_frame_id == view->last_consumed_frame_id) {
            dt = FPS_F32_ZERO;
        } else {
            dt = view->frame_delta_time > FPS_F32_ZERO ? view->frame_delta_time : FPS_F32_ZERO;
            view->last_consumed_frame_id = view->current_frame_id;
        }
        hud_dt = dt;
    }
    FpsHudModelRequest hud_req = {
        .snapshot = game, .view_projection = vp, .screen_width = sw,
        .screen_height = sh, .delta_time = hud_dt
    };
    EngineResult hud_status = fps_hud_model_build(&hud_req, &view->hud_model);
    if (hud_status != ENGINE_RESULT_OK) { return hud_status; }
    if (view->ui_renderer != NULL) {
        fps_ui_renderer_set_hud_texts(view->ui_renderer, view->hud_texts);
        if (view->has_frame_clock) {
            fps_ui_renderer_set_frame_clock(view->ui_renderer, view->current_frame_id, view->frame_delta_time);
        }
        return fps_ui_renderer_prepare(view->ui_renderer, game, &view->hud_model, dt);
    }
    if (view->hud_pixels == NULL || view->hud_width == U32_ZERO || view->hud_height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(view->hud_pixels, BYTE_ZERO, (size_t)view->hud_width * view->hud_height * sizeof(uint32_t));
    float eff_spread = fps_recoil_compute_effective_spread(
        &game->weapons.recoil, &game->weapons.settings.weapons[game->weapons.active_slot], &game->player);
    int32_t gap = fps_recoil_crosshair_gap(eff_spread);
    fps_view_hud_draw_crosshair_gap(view->hud_pixels, view->hud_width, view->hud_height,
        view->hud_model.crosshair_hit_marker, gap);
    fps_view_hud_draw_enemy_bars(view->hud_pixels, view->hud_width, view->hud_height, view->hud_model.enemy_bars, view->hud_model.enemy_bar_count);
    fps_view_hud_draw_tooltip(view->hud_pixels, view->hud_width, view->hud_height, &view->hud_model.tooltip);
    fps_view_hud_draw_status(view->hud_pixels, view->hud_width, view->hud_height,
        &game->player, &game->weapons, game->score, game->kill_count, view->hud_texts);
    fps_view_hud_draw_banner(view->hud_pixels, view->hud_width, view->hud_height, game->is_victory, game->is_game_over, view->hud_texts);
    if (game->is_paused) { fps_view_hud_draw_pause_menu(view->hud_pixels, view->hud_width, view->hud_height, view->hud_texts); }
    return rhi_device_update_texture(view->device, view->hud, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
        view->hud_width, view->hud_height, view->hud_pixels, (size_t)view->hud_width * sizeof(uint32_t));
}
