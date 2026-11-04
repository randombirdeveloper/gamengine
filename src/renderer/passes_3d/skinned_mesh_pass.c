#include "renderer/passes_3d/skinned_mesh_pass.h"
_Static_assert(sizeof(FpsGpuSkinnedUniforms) <= RHI_MAX_PUSH_UNIFORM_BYTES, SKINNED_MESH_UNIFORM_CAPACITY_ERROR);
#include <string.h>
#include "core/core_defs.h"
#include "math/math_defs.h"
#include "renderer/rhi/rhi_uniforms.h"

EngineResult skinned_mesh_pass_draw(
    const SkinnedMeshPassContext *context,
    const SkinnedMeshDrawItem *item)
{
    if (context == NULL || context->commands == NULL || item == NULL ||
        !rhi_buffer_handle_is_valid(item->vertex_buffer) ||
        !rhi_buffer_handle_is_valid(item->index_buffer) ||
        item->index_count == SKINNED_MESH_PASS_COUNT_ZERO ||
        item->joint_count == SKINNED_MESH_PASS_COUNT_ZERO ||
        item->joint_count > SKINNED_MESH_MAX_JOINTS ||
        item->palette == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsGpuSkinnedUniforms uniforms = {0};
    uniforms.view_projection = context->view_projection;
    uniforms.model = item->model;
    uniforms.tint = item->tint;
    for (uint32_t index = SKINNED_MESH_PASS_COUNT_ZERO; index < SKINNED_MESH_MAX_JOINTS; index += SKINNED_MESH_PASS_COUNT_ONE) {
        if (index < item->joint_count) {
            uniforms.bone_palette[index] = item->palette[index];
        } else {
            uniforms.bone_palette[index] = mat4_identity();
        }
    }
    EngineResult status = ENGINE_RESULT_OK;
    if (rhi_pipeline_handle_is_valid(context->pipeline)) {
        status = rhi_cmd_bind_pipeline(context->commands, context->pipeline);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_push_uniforms(
            context->commands, RHI_SHADER_STAGE_VERTEX,
            SKINNED_MESH_PASS_SLOT_ZERO, &uniforms, sizeof(uniforms));
    }
    if (status == ENGINE_RESULT_OK && rhi_texture_handle_is_valid(context->albedo)) {
        status = rhi_cmd_bind_texture(
            context->commands, SKINNED_MESH_PASS_SLOT_ZERO, context->albedo);
    }
    if (status == ENGINE_RESULT_OK && rhi_sampler_handle_is_valid(context->sampler)) {
        status = rhi_cmd_bind_sampler(
            context->commands, SKINNED_MESH_PASS_SLOT_ZERO, context->sampler);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(
            context->commands, SKINNED_MESH_PASS_SLOT_ZERO, item->vertex_buffer, SIZE_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(
            context->commands, item->index_buffer, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(
            context->commands, item->index_count, SKINNED_MESH_PASS_COUNT_ONE,
            SKINNED_MESH_PASS_COUNT_ZERO, I32_ZERO, SKINNED_MESH_PASS_COUNT_ZERO);
    }
    return status;
}

EngineResult skinned_mesh_cpu_skin_vertex(
    const SkinnedVertex *vertex,
    const Mat4 *palette,
    uint32_t joint_count,
    Mat4 model,
    Vec3 *out_world_pos,
    Vec3 *out_world_norm)
{
    if (vertex == NULL || palette == NULL || joint_count == SKINNED_MESH_PASS_COUNT_ZERO ||
        joint_count > SKINNED_MESH_MAX_JOINTS || out_world_pos == NULL || out_world_norm == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Mat4 skin = mat4_zero();
    for (uint32_t inf = SKINNED_MESH_PASS_COUNT_ZERO; inf < SKINNED_MESH_MAX_INFLUENCES; inf += SKINNED_MESH_PASS_COUNT_ONE) {
        uint8_t joint_idx = vertex->joint_indices[inf];
        if (joint_idx >= joint_count) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        float weight = vertex->joint_weights[inf];
        for (uint32_t element = SKINNED_MESH_PASS_COUNT_ZERO; element < (uint32_t)MAT4_SIZE; element += SKINNED_MESH_PASS_COUNT_ONE) {
            skin.m[element] += palette[joint_idx].m[element] * weight;
        }
    }
    Vec3 local_pos = mat4_transform_vec3(skin, vertex->position);
    *out_world_pos = mat4_transform_vec3(model, local_pos);
    Mat4 combined = mat4_mul(model, skin);
    Vec3 world_norm = mat4_transform_vec3_dir(combined, vertex->normal);
    *out_world_norm = vec3_normalize(world_norm);
    return ENGINE_RESULT_OK;
}
