#include "game/fps_gpu_lighting.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_gpu_material.h"
#include "renderer/passes_3d/mesh_pipeline.h"
#include "renderer/rhi/rhi_uniforms.h"
#include "math/frustum.h"
#include "math/quat.h"
#include "math/scalar_ops.h"

EngineResult fps_gpu_lighting_create(FpsGpuView *view, VfsContext *vfs)
{
    if (view == NULL || vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    MeshPipelineShaderConfig config = {
        .vertex_uri = string_view_from_cstr(FPS_GPU_VERTEX_SHADER),
        .fragment_uri = string_view_from_cstr(FPS_GPU_LIT_FRAGMENT_SHADER), .fragment_uniform_count = U32_ONE
    };
    EngineResult status = mesh_pipeline_create_configured(view->device, view->allocator, vfs, &config, &view->lit_pipeline);
    config.skinned = true;
    config.vertex_uri = string_view_from_cstr(FPS_GPU_SKINNED_VERTEX_SHADER);
    if (status == ENGINE_RESULT_OK) { status = mesh_pipeline_create_configured(view->device, view->allocator, vfs, &config, &view->lit_skinned_pipeline); }
    config.decals = true;
    config.skinned = false;
    config.vertex_uri = string_view_from_cstr(FPS_GPU_DECAL_VERTEX_SHADER);
    config.fragment_uri = string_view_from_cstr(FPS_GPU_LIT_DECAL_FRAGMENT_SHADER);
    if (status == ENGINE_RESULT_OK) { status = mesh_pipeline_create_configured(view->device, view->allocator, vfs, &config, &view->lit_decal_pipeline); }
    return status;
}

EngineResult fps_gpu_lighting_prepare(FpsGpuView *view, const FpsRenderSnapshot *snapshot)
{
    if (view == NULL || snapshot == NULL || snapshot->room_lights.room_count > FPS_ROOM_LIGHT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsGpuLightingUniforms data = {0};
    for (uint32_t room = U32_ZERO; room < snapshot->room_lights.room_count; room += U32_ONE) {
        const FpsHospitalRoom *geometry = &snapshot->hospital.rooms[room];
        float enabled = fps_room_light_get_ambient(&snapshot->room_lights, room);
        data.room_min[room] = (Vec4){geometry->center.x - geometry->extents.x, FPS_F32_ZERO,
            geometry->center.z - geometry->extents.z, enabled};
        data.room_max[room] = (Vec4){geometry->center.x + geometry->extents.x, geometry->extents.y,
            geometry->center.z + geometry->extents.z, FPS_F32_ZERO};
        Vec3 position = snapshot->room_lights.lamp_positions[room];
        data.lamps[room] = (Vec4){position.x, position.y, position.z, enabled};
    }
    Vec3 eye = snapshot->player.position;
    eye.y += snapshot->player.current_eye_height;
    data.eye = (Vec4){eye.x, eye.y, eye.z, FPS_F32_ONE};
    Vec3 response = view->settings.light_response;
    data.response = (Vec4){response.x, response.y, response.z, FPS_HOSPITAL_WALL_THICK};
    float yaw = math_deg_to_rad_f32(snapshot->player.yaw_degrees);
    float pitch = math_deg_to_rad_f32(snapshot->player.pitch_degrees);
    float cutoff = snapshot->flashlight_enabled ? FPS_GPU_FLASHLIGHT_COS_CUTOFF : FPS_F32_ZERO;
    data.flashlight_dir = (Vec4){sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch), cutoff};
    view->lighting_uniforms = data;
    uint32_t room = U32_ZERO;
    EngineResult status = fps_hospital_get_room_by_position(&snapshot->hospital, snapshot->player.position, &room);
    if (status != ENGINE_RESULT_OK) { return status; }
    view->player_illumination = fps_room_light_get_ambient(&snapshot->room_lights, room);
    if (snapshot->flashlight_enabled && view->player_illumination < FPS_F32_HALF) {
        view->player_illumination = FPS_F32_HALF;
    }
    view->has_room_lighting = true;
    return rhi_cmd_push_uniforms(&view->commands, RHI_SHADER_STAGE_FRAGMENT, U32_ZERO, &data, sizeof(data));
}

EngineResult fps_gpu_lighting_draw_fixtures(FpsGpuView *view, const FpsRenderSnapshot *snapshot)
{
    if (view == NULL || snapshot == NULL || snapshot->room_lights.room_count > FPS_ROOM_LIGHT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 half = snapshot->room_lights.lamp_half_extents;
    if (half.y <= FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    Frustum frustum = frustum_from_view_proj(view->view_projection);
    for (uint32_t room = U32_ZERO; room < snapshot->room_lights.room_count; room += U32_ONE) {
        Vec3 position = snapshot->room_lights.lamp_positions[room];
        AABB3 lamp_bounds = aabb3_create(vec3_sub(position, half), vec3_add(position, half));
        if (!frustum_contains_aabb(&frustum, lamp_bounds)) { continue; }
        Vec3 body_pos = vec3_create(position.x, position.y + FPS_GPU_WALL_SEAM_INSET, position.z);
        Mat4 body = mat4_from_trs(body_pos, quat_identity(), vec3_scale(half, FPS_F32_TWO));
        EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, body, FPS_GPU_LAMP_CASE_COLOR);
        if (status != ENGINE_RESULT_OK) { return status; }
        position.y -= half.y;
        Vec3 dimensions = vec3_create((half.x - half.y) * FPS_F32_TWO, half.y, (half.z - half.y) * FPS_F32_TWO);
        Mat4 panel = mat4_from_trs(position, quat_identity(), dimensions);
        view->lamp_emissive = fps_room_light_is_lit(&snapshot->room_lights, room);
        uint32_t color = view->lamp_emissive ? FPS_GPU_LAMP_LIT_COLOR : FPS_GPU_LAMP_BROKEN_COLOR;
        status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, panel, color);
        view->lamp_emissive = false;
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
