#include "renderer/passes_3d/decal_pass.h"
#include <math.h>
#include "core/core_defs.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_uniforms.h"

static Vec4 unpack_color(uint32_t color, float alpha_mult)
{
    float r = (float)((color >> DECAL_PASS_BYTE_SHIFT_RED) & DECAL_PASS_BYTE_MASK) / DECAL_PASS_COLOR_SCALE;
    float g = (float)((color >> DECAL_PASS_BYTE_SHIFT_GREEN) & DECAL_PASS_BYTE_MASK) / DECAL_PASS_COLOR_SCALE;
    float b = (float)(color & DECAL_PASS_BYTE_MASK) / DECAL_PASS_COLOR_SCALE;
    return (Vec4){r, g, b, alpha_mult};
}

static Mat4 make_decal_box(Vec3 center, Vec3 tangent, Vec3 bitangent, Vec3 normal, float size)
{
    Vec3 x_axis = vec3_scale(tangent, size);
    Vec3 y_axis = vec3_scale(bitangent, size);
    Vec3 z_axis = vec3_scale(normal, DECAL_PASS_THICKNESS);
    Mat4 m = mat4_identity();
    m.m[MAT4_IDX_0] = x_axis.x;
    m.m[MAT4_IDX_1] = x_axis.y;
    m.m[MAT4_IDX_2] = x_axis.z;
    m.m[MAT4_IDX_4] = y_axis.x;
    m.m[MAT4_IDX_5] = y_axis.y;
    m.m[MAT4_IDX_6] = y_axis.z;
    m.m[MAT4_IDX_8] = z_axis.x;
    m.m[MAT4_IDX_9] = z_axis.y;
    m.m[MAT4_IDX_10] = z_axis.z;
    m.m[MAT4_IDX_12] = center.x;
    m.m[MAT4_IDX_13] = center.y;
    m.m[MAT4_IDX_14] = center.z;
    return m;
}

static EngineResult draw_element(const DecalPassContext *ctx, Mat4 model, Vec4 tint)
{
    GpuObjectUniforms3D uniforms = {0};
    uniforms.view_projection = ctx->view_projection;
    uniforms.model = model;
    uniforms.tint = tint;
    EngineResult status = rhi_cmd_push_uniforms(ctx->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(ctx->commands, ctx->index_count, U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    return status;
}

static bool handles_equal(RhiTextureHandle a, RhiTextureHandle b)
{
    return a.slot_index == b.slot_index && a.generation == b.generation;
}

EngineResult decal_pass_record(
    const DecalPassContext *context,
    const DecalPassInstance *instances,
    size_t instance_count)
{
    if (context == NULL || context->commands == NULL || (instances == NULL && instance_count > SIZE_ZERO) ||
        !rhi_pipeline_handle_is_valid(context->pipeline) || !rhi_buffer_handle_is_valid(context->vertex_buffer) ||
        !rhi_buffer_handle_is_valid(context->index_buffer) || context->index_count == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (instance_count == SIZE_ZERO || instances == NULL) {
        return ENGINE_RESULT_OK;
    }
    EngineResult status = rhi_cmd_bind_pipeline(context->commands, context->pipeline);
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ZERO, context->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(context->commands, U32_ZERO, context->vertex_buffer, SIZE_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(context->commands, context->index_buffer, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    RhiTextureHandle current_albedo = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle current_normal = RHI_TEXTURE_HANDLE_INVALID;
    for (size_t i = SIZE_ZERO; i < instance_count; i += SIZE_ONE) {
        const DecalPassInstance *entry = &instances[i];
        if (entry->alpha < DECAL_PASS_MIN_ALPHA) { continue; }
        uint32_t slot = entry->material_slot < DECAL_PASS_MATERIAL_COUNT ? entry->material_slot : U32_ZERO;
        RhiTextureHandle target_albedo = rhi_texture_handle_is_valid(context->material_albedos[slot]) ?
            context->material_albedos[slot] : context->albedo;
        if (rhi_texture_handle_is_valid(target_albedo) && !handles_equal(target_albedo, current_albedo)) {
            status = rhi_cmd_bind_texture(context->commands, U32_ZERO, target_albedo);
            if (status != ENGINE_RESULT_OK) { return status; }
            current_albedo = target_albedo;
        }
        RhiTextureHandle target_normal = context->material_normals[slot];
        if (rhi_texture_handle_is_valid(target_normal) && !handles_equal(target_normal, current_normal)) {
            status = rhi_cmd_bind_texture(context->commands, U32_ONE, target_normal);
            if (status != ENGINE_RESULT_OK) { return status; }
            current_normal = target_normal;
        }
        Vec3 draw_pos = vec3_add(entry->world_position, vec3_scale(entry->world_normal, context->normal_offset));
        Mat4 model = make_decal_box(draw_pos, entry->tangent, entry->bitangent, entry->world_normal, entry->size);
        status = draw_element(context, model, unpack_color(entry->color, entry->alpha));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
