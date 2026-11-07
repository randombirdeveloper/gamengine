#include "game/fps_gpu_material.h"
#include "core/core_defs.h"
#include "game/fps_view_hud.h"
#include "renderer/rhi/rhi_uniforms.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_view_mesh_defs.h"
#include "renderer/passes_3d/skinned_mesh_pass.h"

Vec4 fps_gpu_material_tint(const FpsGpuView *view, uint32_t color)
{
    if (view != NULL && view->thermal_surface.x > FPS_F32_ZERO) {
        return (Vec4){view->thermal_surface.z, view->thermal_surface.y, view->thermal_surface.x, FPS_F32_ONE};
    }
    Vec4 tint = (Vec4){
        (float)((color >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)((color >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)(color & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32, FPS_F32_ONE};
    if (view != NULL && view->world_lighting && view->lamp_emissive) { tint.w = FPS_GPU_LAMP_EMISSIVE_ALPHA; }
    if (view != NULL && view->has_room_lighting && !view->world_lighting) {
        tint.x *= view->player_illumination;
        tint.y *= view->player_illumination;
        tint.z *= view->player_illumination;
    }
    return tint;
}

EngineResult fps_gpu_draw_mesh(FpsGpuView *view, uint32_t slot, Mat4 model, uint32_t color)
{
    if (view == NULL || slot >= FPS_GPU_MESH_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const MeshGpu *mesh = &view->meshes[slot];
    FpsGpuObjectUniforms uniforms = {0};
    uniforms.view_projection = view->view_projection;
    uniforms.model = model;
    uniforms.tint = fps_gpu_material_tint(view, color);
    EngineResult status = rhi_cmd_push_uniforms(&view->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_texture(&view->commands, U32_ZERO, view->albedos[slot]); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(&view->commands, U32_ZERO, view->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(&view->commands, U32_ZERO, mesh->vertices, SIZE_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(&view->commands, mesh->indices, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(&view->commands, mesh->index_count, U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    return status;
}

EngineResult fps_gpu_material_draw_skinned(FpsGpuView *view, const FpsGpuSkinnedDraw *draw)
{
    if (view == NULL || draw == NULL || draw->skinned_slot >= FPS_SKINNED_MESH_COUNT || draw->albedo_slot >= FPS_GPU_MESH_COUNT || draw->palette == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const MeshGpu *mesh = &view->skinned_meshes[draw->skinned_slot];
    if (!rhi_buffer_handle_is_valid(mesh->vertices) || !rhi_buffer_handle_is_valid(mesh->indices) ||
        !rhi_pipeline_handle_is_valid(view->skinned_pipeline)) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    Vec4 tint = fps_gpu_material_tint(view, draw->color);
    SkinnedMeshPassContext pass_ctx = {
        &view->commands, view->thermal_surface.x > FPS_F32_ZERO ? view->thermal_skinned_pipeline :
            (view->world_lighting ? view->lit_skinned_pipeline : view->skinned_pipeline), view->albedos[draw->albedo_slot], view->sampler, view->view_projection
    };
    SkinnedMeshDrawItem item = {
        mesh->vertices, mesh->indices, mesh->index_count, draw->model, tint, draw->palette, draw->joint_count
    };
    EngineResult status = skinned_mesh_pass_draw(&pass_ctx, &item);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_pipeline(&view->commands, view->thermal_surface.x > FPS_F32_ZERO ? view->thermal_pipeline :
            (view->world_lighting ? view->lit_pipeline : view->pipeline));
    }
    return status;
}

