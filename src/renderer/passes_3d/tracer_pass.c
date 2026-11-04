#include "renderer/passes_3d/tracer_pass.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "renderer/rhi/rhi_uniforms.h"

static Vec4 unpack_color(uint32_t color, float alpha_mult)
{
    float r = (float)((color >> TRACER_PASS_BYTE_SHIFT_RED) & TRACER_PASS_BYTE_MASK) / TRACER_PASS_COLOR_SCALE;
    float g = (float)((color >> TRACER_PASS_BYTE_SHIFT_GREEN) & TRACER_PASS_BYTE_MASK) / TRACER_PASS_COLOR_SCALE;
    float b = (float)(color & TRACER_PASS_BYTE_MASK) / TRACER_PASS_COLOR_SCALE;
    return (Vec4){r, g, b, alpha_mult};
}

static Mat4 make_oriented_ribbon(Vec3 start, Vec3 end, float thickness, Vec3 camera_pos)
{
    Vec3 delta = vec3_sub(end, start);
    float len = vec3_length(delta);
    if (len < TRACER_PASS_MIN_LENGTH) { return mat4_zero(); }
    Vec3 z_axis = vec3_scale(delta, PASSES_3D_FLOAT_ONE / len);
    Vec3 center = vec3_scale(vec3_add(start, end), TRACER_PASS_HALF);
    Vec3 to_cam = vec3_sub(camera_pos, center);
    Vec3 x_axis = vec3_cross(z_axis, to_cam);
    float x_len = vec3_length(x_axis);
    if (x_len < TRACER_PASS_MIN_LENGTH) {
        Vec3 up_ref = fabsf(z_axis.y) > TRACER_PASS_UP_THRESHOLD ?
            vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE) :
            vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO);
        x_axis = vec3_normalize(vec3_cross(up_ref, z_axis));
    } else {
        x_axis = vec3_scale(x_axis, PASSES_3D_FLOAT_ONE / x_len);
    }
    Vec3 y_axis = vec3_cross(z_axis, x_axis);
    Mat4 m = mat4_identity();
    m.m[MAT4_IDX_0] = x_axis.x * thickness;
    m.m[MAT4_IDX_1] = x_axis.y * thickness;
    m.m[MAT4_IDX_2] = x_axis.z * thickness;
    m.m[MAT4_IDX_4] = y_axis.x * thickness;
    m.m[MAT4_IDX_5] = y_axis.y * thickness;
    m.m[MAT4_IDX_6] = y_axis.z * thickness;
    m.m[MAT4_IDX_8] = z_axis.x * len;
    m.m[MAT4_IDX_9] = z_axis.y * len;
    m.m[MAT4_IDX_10] = z_axis.z * len;
    m.m[MAT4_IDX_12] = center.x;
    m.m[MAT4_IDX_13] = center.y;
    m.m[MAT4_IDX_14] = center.z;
    return m;
}

static Mat4 make_billboard_quad(Vec3 center, float size, Vec3 camera_pos)
{
    Vec3 to_cam = vec3_sub(camera_pos, center);
    float dist = vec3_length(to_cam);
    Vec3 z_axis = dist > TRACER_PASS_MIN_LENGTH ? vec3_scale(to_cam, PASSES_3D_FLOAT_ONE / dist) :
        vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    Vec3 up_ref = fabsf(z_axis.y) > TRACER_PASS_UP_THRESHOLD ?
        vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE) :
        vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO);
    Vec3 x_axis = vec3_normalize(vec3_cross(up_ref, z_axis));
    Vec3 y_axis = vec3_cross(z_axis, x_axis);
    Mat4 m = mat4_identity();
    m.m[MAT4_IDX_0] = x_axis.x * size;
    m.m[MAT4_IDX_1] = x_axis.y * size;
    m.m[MAT4_IDX_2] = x_axis.z * size;
    m.m[MAT4_IDX_4] = y_axis.x * size;
    m.m[MAT4_IDX_5] = y_axis.y * size;
    m.m[MAT4_IDX_6] = y_axis.z * size;
    m.m[MAT4_IDX_8] = z_axis.x * size;
    m.m[MAT4_IDX_9] = z_axis.y * size;
    m.m[MAT4_IDX_10] = z_axis.z * size;
    m.m[MAT4_IDX_12] = center.x;
    m.m[MAT4_IDX_13] = center.y;
    m.m[MAT4_IDX_14] = center.z;
    return m;
}

static EngineResult draw_element(
    const TracerPassContext *ctx, Mat4 model, Vec4 tint)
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

EngineResult tracer_pass_record(const TracerPassContext *context, const TracerPassInstances *instances)
{
    if (context == NULL || context->commands == NULL || instances == NULL ||
        !rhi_pipeline_handle_is_valid(context->pipeline) || !rhi_buffer_handle_is_valid(context->vertex_buffer) ||
        !rhi_buffer_handle_is_valid(context->index_buffer) || context->index_count == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (instances->tracer_count == SIZE_ZERO && instances->flash_count == SIZE_ZERO && instances->particle_count == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    EngineResult status = rhi_cmd_bind_pipeline(context->commands, context->pipeline);
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_texture(context->commands, U32_ZERO, context->albedo); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ZERO, context->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(context->commands, U32_ZERO, context->vertex_buffer, SIZE_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(context->commands, context->index_buffer, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t i = SIZE_ZERO; i < instances->tracer_count; i += SIZE_ONE) {
        const TracerLineInstance *t = &instances->tracers[i];
        Mat4 model = make_oriented_ribbon(t->origin, t->end_point, t->thickness, context->camera_position);
        status = draw_element(context, model, unpack_color(t->color, t->alpha));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (instances->flash_count > SIZE_ZERO) {
        RhiTextureHandle flash_tex = rhi_texture_handle_is_valid(context->flash_albedo) ? context->flash_albedo : context->albedo;
        status = rhi_cmd_bind_texture(context->commands, U32_ZERO, flash_tex);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t i = SIZE_ZERO; i < instances->flash_count; i += SIZE_ONE) {
            const BillboardCubeInstance *f = &instances->flashes[i];
            Mat4 model = make_billboard_quad(f->position, f->size, context->camera_position);
            status = draw_element(context, model, unpack_color(f->color, f->alpha));
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        if (instances->particle_count > SIZE_ZERO) {
            status = rhi_cmd_bind_texture(context->commands, U32_ZERO, context->albedo);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    for (size_t i = SIZE_ZERO; i < instances->particle_count; i += SIZE_ONE) {
        const BillboardCubeInstance *p = &instances->particles[i];
        Mat4 model = make_billboard_quad(p->position, p->size, context->camera_position);
        status = draw_element(context, model, unpack_color(p->color, p->alpha));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
