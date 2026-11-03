#include "renderer/passes_3d/tracer_pass.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_gpu_view_types.h"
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

static Mat4 make_oriented_box(Vec3 start, Vec3 end, float thickness)
{
    Vec3 delta = vec3_sub(end, start);
    float len = vec3_length(delta);
    if (len < TRACER_PASS_MIN_LENGTH) { return mat4_zero(); }
    Vec3 z_axis = vec3_scale(delta, PASSES_3D_FLOAT_ONE / len);
    Vec3 up_ref = fabsf(z_axis.y) > TRACER_PASS_UP_THRESHOLD ?
        vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE) :
        vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO);
    Vec3 x_axis = vec3_normalize(vec3_cross(up_ref, z_axis));
    Vec3 y_axis = vec3_cross(z_axis, x_axis);
    Vec3 center = vec3_scale(vec3_add(start, end), TRACER_PASS_HALF);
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

static Mat4 make_billboard_cube(Vec3 center, float size)
{
    Mat4 m = mat4_identity();
    m.m[MAT4_IDX_0] = size;
    m.m[MAT4_IDX_5] = size;
    m.m[MAT4_IDX_10] = size;
    m.m[MAT4_IDX_12] = center.x;
    m.m[MAT4_IDX_13] = center.y;
    m.m[MAT4_IDX_14] = center.z;
    return m;
}

static EngineResult draw_element(
    const TracerPassContext *ctx, Mat4 model, Vec4 tint)
{
    FpsGpuObjectUniforms uniforms = {0};
    uniforms.view_projection = ctx->view_projection;
    uniforms.model = model;
    uniforms.tint = tint;
    EngineResult status = rhi_cmd_push_uniforms(ctx->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(ctx->commands, ctx->index_count, U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    return status;
}

EngineResult tracer_pass_record(const TracerPassContext *context, const FpsMuzzleEffects *effects)
{
    if (context == NULL || context->commands == NULL || effects == NULL ||
        !rhi_pipeline_handle_is_valid(context->pipeline) || !rhi_buffer_handle_is_valid(context->vertex_buffer) ||
        !rhi_buffer_handle_is_valid(context->index_buffer) || context->index_count == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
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
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_TRACERS; i += U32_ONE) {
        const FpsTracer *t = &effects->tracers[i];
        if (!t->is_active) { continue; }
        Mat4 model = make_oriented_box(t->origin, t->end_point, t->thickness);
        float alpha = PASSES_3D_FLOAT_ONE - (t->lifetime / t->max_lifetime);
        status = draw_element(context, model, unpack_color(t->color, alpha));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_FLASHES; i += U32_ONE) {
        const FpsMuzzleFlash *f = &effects->flashes[i];
        if (!f->is_active) { continue; }
        float factor = PASSES_3D_FLOAT_ONE - (f->lifetime / f->max_lifetime);
        Mat4 model = make_billboard_cube(f->position, f->scale * factor);
        status = draw_element(context, model, unpack_color(f->color, factor));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t i = U32_ZERO; i < FPS_EFFECTS_MAX_PARTICLES; i += U32_ONE) {
        const FpsImpactParticle *p = &effects->particles[i];
        if (!p->is_active) { continue; }
        float factor = PASSES_3D_FLOAT_ONE - (p->lifetime / p->max_lifetime);
        Mat4 model = make_billboard_cube(p->position, p->scale * factor);
        status = draw_element(context, model, unpack_color(p->color, factor));
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}
