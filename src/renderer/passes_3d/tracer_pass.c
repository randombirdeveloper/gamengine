#include "renderer/passes_3d/tracer_pass.h"
#include <math.h>
#include <string.h>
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
    const TracerPassContext *ctx, Mat4 model, Vec4 tint, uint32_t index_count)
{
    GpuObjectUniforms3D uniforms = {0};
    uniforms.view_projection = ctx->view_projection;
    uniforms.model = model;
    uniforms.tint = tint;
    EngineResult status = rhi_cmd_push_uniforms(ctx->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(ctx->commands, index_count, U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    return status;
}

static void build_tracer_ribbon_quad(
    const TracerLineInstance *t, Vec3 camera_pos, Vertex3D out_vertices[TRACER_PASS_VERTICES_PER_RIBBON])
{
    Vec3 delta = vec3_sub(t->end_point, t->origin);
    float len = vec3_length(delta);
    if (len < TRACER_PASS_MIN_LENGTH) {
        Vec4 zero_tan = {PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO};
        for (uint32_t v = U32_ZERO; v < TRACER_PASS_VERTICES_PER_RIBBON; v += U32_ONE) {
            out_vertices[v] = (Vertex3D){t->origin, vec3_zero(), zero_tan, vec2_zero()};
        }
        return;
    }
    Vec3 z_axis = vec3_scale(delta, PASSES_3D_FLOAT_ONE / len);
    Vec3 center = vec3_scale(vec3_add(t->origin, t->end_point), TRACER_PASS_HALF);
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
    Vec3 half_w = vec3_scale(x_axis, t->thickness * TRACER_PASS_HALF);
    Vec2 uv0 = vec2_create(TRACER_PASS_UV_MIN, TRACER_PASS_UV_MIN);
    Vec2 uv1 = vec2_create(TRACER_PASS_UV_MAX, TRACER_PASS_UV_MIN);
    Vec2 uv2 = vec2_create(TRACER_PASS_UV_MAX, TRACER_PASS_UV_MAX);
    Vec2 uv3 = vec2_create(TRACER_PASS_UV_MIN, TRACER_PASS_UV_MAX);
    Vec4 zero_tangent = {PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO};
    out_vertices[TRACER_PASS_IDX_0] = (Vertex3D){vec3_sub(t->origin, half_w), z_axis, zero_tangent, uv0};
    out_vertices[TRACER_PASS_IDX_1] = (Vertex3D){vec3_add(t->origin, half_w), z_axis, zero_tangent, uv1};
    out_vertices[TRACER_PASS_IDX_2] = (Vertex3D){vec3_add(t->end_point, half_w), z_axis, zero_tangent, uv2};
    out_vertices[TRACER_PASS_IDX_3] = (Vertex3D){vec3_sub(t->end_point, half_w), z_axis, zero_tangent, uv3};
}

static EngineResult batch_tracers(const TracerPassContext *ctx, const TracerPassInstances *insts)
{
    size_t count = insts->tracer_count;
    size_t max_count = ctx->tracer_staging_capacity / TRACER_PASS_VERTICES_PER_RIBBON;
    if (count > max_count) { count = max_count; }
    if (count > TRACER_PASS_MAX_BATCH_TRACERS) { count = TRACER_PASS_MAX_BATCH_TRACERS; }
    for (size_t i = SIZE_ZERO; i < count; i += SIZE_ONE) {
        build_tracer_ribbon_quad(&insts->tracers[i], ctx->camera_position,
            &ctx->tracer_staging_vertices[i * TRACER_PASS_VERTICES_PER_RIBBON]);
    }
    size_t upload_bytes = count * TRACER_PASS_VERTICES_PER_RIBBON * sizeof(Vertex3D);
    EngineResult status = rhi_device_update_buffer(ctx->device, ctx->tracer_vertex_buffer, SIZE_ZERO,
        ctx->tracer_staging_vertices, upload_bytes);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = rhi_cmd_bind_vertex_buffer(ctx->commands, U32_ZERO, ctx->tracer_vertex_buffer, SIZE_ZERO);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(ctx->commands, ctx->tracer_index_buffer, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status == ENGINE_RESULT_OK) {
        Vec4 tint = unpack_color(insts->tracers[INDEX_FIRST].color, insts->tracers[INDEX_FIRST].alpha);
        GpuObjectUniforms3D uniforms = {.view_projection = ctx->view_projection, .model = mat4_identity(), .tint = tint};
        status = rhi_cmd_push_uniforms(ctx->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(ctx->commands, (uint32_t)count * TRACER_PASS_INDICES_PER_RIBBON,
            U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    if (status == ENGINE_RESULT_OK && ctx->out_stats != NULL) {
        ctx->out_stats->tracer_draw_count = U32_ONE;
        ctx->out_stats->upload_count += U32_ONE;
        ctx->out_stats->vertex_upload_bytes += (uint32_t)upload_bytes;
    }
    return status;
}

static EngineResult draw_tracers_fallback(const TracerPassContext *ctx, const TracerPassInstances *insts)
{
    RhiBufferHandle vb = rhi_buffer_handle_is_valid(ctx->quad_vertex_buffer) ? ctx->quad_vertex_buffer : ctx->vertex_buffer;
    RhiBufferHandle ib = rhi_buffer_handle_is_valid(ctx->quad_index_buffer) ? ctx->quad_index_buffer : ctx->index_buffer;
    uint32_t idx_count = ctx->quad_index_count > U32_ZERO ? ctx->quad_index_count : ctx->index_count;
    EngineResult status = rhi_cmd_bind_vertex_buffer(ctx->commands, U32_ZERO, vb, SIZE_ZERO);
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_index_buffer(ctx->commands, ib, SIZE_ZERO, RHI_INDEX_32BIT); }
    if (status != ENGINE_RESULT_OK) { return status; }
    for (size_t i = SIZE_ZERO; i < insts->tracer_count; i += SIZE_ONE) {
        const TracerLineInstance *t = &insts->tracers[i];
        Mat4 model = make_oriented_ribbon(t->origin, t->end_point, t->thickness, ctx->camera_position);
        status = draw_element(ctx, model, unpack_color(t->color, t->alpha), idx_count);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (ctx->out_stats != NULL) { ctx->out_stats->tracer_draw_count += U32_ONE; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult tracer_pass_record(const TracerPassContext *context, const TracerPassInstances *instances)
{
    if (context == NULL || context->commands == NULL || instances == NULL ||
        !rhi_pipeline_handle_is_valid(context->pipeline)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool has_geom = (rhi_buffer_handle_is_valid(context->vertex_buffer) && context->index_count > U32_ZERO) ||
        (rhi_buffer_handle_is_valid(context->quad_vertex_buffer) && context->quad_index_count > U32_ZERO);
    if (!has_geom) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (context->out_stats != NULL) { memset(context->out_stats, BYTE_ZERO, sizeof(*context->out_stats)); }
    if (instances->tracer_count == SIZE_ZERO && instances->flash_count == SIZE_ZERO && instances->particle_count == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    EngineResult status = ENGINE_RESULT_OK;
    if (instances->tracer_count > SIZE_ZERO) {
        status = rhi_cmd_bind_pipeline(context->commands, context->pipeline);
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_texture(context->commands, U32_ZERO, context->albedo); }
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ZERO, context->sampler); }
        if (status != ENGINE_RESULT_OK) { return status; }
        bool can_batch = context->tracer_staging_vertices != NULL &&
            rhi_buffer_handle_is_valid(context->tracer_vertex_buffer) &&
            rhi_buffer_handle_is_valid(context->tracer_index_buffer);
        status = can_batch ? batch_tracers(context, instances) : draw_tracers_fallback(context, instances);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    if (instances->flash_count > SIZE_ZERO || instances->particle_count > SIZE_ZERO) {
        RhiPipelineHandle alpha_pipe = rhi_pipeline_handle_is_valid(context->alpha_pipeline) ?
            context->alpha_pipeline : context->pipeline;
        status = rhi_cmd_bind_pipeline(context->commands, alpha_pipe);
        RhiBufferHandle q_vb = rhi_buffer_handle_is_valid(context->quad_vertex_buffer) ?
            context->quad_vertex_buffer : context->vertex_buffer;
        RhiBufferHandle q_ib = rhi_buffer_handle_is_valid(context->quad_index_buffer) ?
            context->quad_index_buffer : context->index_buffer;
        uint32_t q_idx = context->quad_index_count > U32_ZERO ? context->quad_index_count : context->index_count;
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_vertex_buffer(context->commands, U32_ZERO, q_vb, SIZE_ZERO); }
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_index_buffer(context->commands, q_ib, SIZE_ZERO, RHI_INDEX_32BIT); }
        if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ZERO, context->sampler); }
        if (status != ENGINE_RESULT_OK) { return status; }
        if (instances->flash_count > SIZE_ZERO) {
            RhiTextureHandle flash_tex = rhi_texture_handle_is_valid(context->flash_albedo) ? context->flash_albedo : context->albedo;
            status = rhi_cmd_bind_texture(context->commands, U32_ZERO, flash_tex);
            if (status != ENGINE_RESULT_OK) { return status; }
            for (size_t i = SIZE_ZERO; i < instances->flash_count; i += SIZE_ONE) {
                const BillboardCubeInstance *f = &instances->flashes[i];
                Mat4 model = make_billboard_quad(f->position, f->size, context->camera_position);
                status = draw_element(context, model, unpack_color(f->color, f->alpha), q_idx);
                if (status != ENGINE_RESULT_OK) { return status; }
                if (context->out_stats != NULL) { context->out_stats->flash_draw_count += U32_ONE; }
            }
        }
        if (instances->particle_count > SIZE_ZERO) {
            status = rhi_cmd_bind_texture(context->commands, U32_ZERO, context->albedo);
            if (status != ENGINE_RESULT_OK) { return status; }
            for (size_t i = SIZE_ZERO; i < instances->particle_count; i += SIZE_ONE) {
                const BillboardCubeInstance *p = &instances->particles[i];
                Mat4 model = make_billboard_quad(p->position, p->size, context->camera_position);
                status = draw_element(context, model, unpack_color(p->color, p->alpha), q_idx);
                if (status != ENGINE_RESULT_OK) { return status; }
                if (context->out_stats != NULL) { context->out_stats->particle_draw_count += U32_ONE; }
            }
        }
    }
    if (context->out_stats != NULL) {
        context->out_stats->total_draw_count = context->out_stats->tracer_draw_count +
            context->out_stats->flash_draw_count + context->out_stats->particle_draw_count;
    }
    return ENGINE_RESULT_OK;
}
