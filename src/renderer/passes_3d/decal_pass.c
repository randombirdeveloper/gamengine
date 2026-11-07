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

static bool handles_equal(RhiTextureHandle a, RhiTextureHandle b)
{
    return a.slot_index == b.slot_index && a.generation == b.generation;
}

static uint32_t resolve_instance_polygon(
    const DecalPassInstance *entry,
    Vec3 out_verts[DECAL_PASS_MAX_POLY_VERTS],
    Vec2 out_uvs[DECAL_PASS_MAX_POLY_VERTS])
{
    if (entry->vertex_count >= DECAL_PASS_MIN_POLY_VERTS) {
        uint32_t count = entry->vertex_count <= DECAL_PASS_MAX_POLY_VERTS
            ? entry->vertex_count
            : DECAL_PASS_MAX_POLY_VERTS;
        for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
            out_verts[i] = entry->world_vertices[i];
            out_uvs[i] = entry->uvs[i];
        }
        return count;
    }
    float half = entry->size * DECAL_PASS_HALF_FACTOR;
    Vec3 t_half = vec3_scale(entry->tangent, half);
    Vec3 b_half = vec3_scale(entry->bitangent, half);
    out_verts[DECAL_PASS_QUAD_IDX_0] = vec3_sub(vec3_sub(entry->world_position, t_half), b_half);
    out_verts[DECAL_PASS_QUAD_IDX_1] = vec3_sub(vec3_add(entry->world_position, t_half), b_half);
    out_verts[DECAL_PASS_QUAD_IDX_2] = vec3_add(vec3_add(entry->world_position, t_half), b_half);
    out_verts[DECAL_PASS_QUAD_IDX_3] = vec3_add(vec3_sub(entry->world_position, t_half), b_half);
    out_uvs[DECAL_PASS_QUAD_IDX_0] = vec2_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO);
    out_uvs[DECAL_PASS_QUAD_IDX_1] = vec2_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO);
    out_uvs[DECAL_PASS_QUAD_IDX_2] = vec2_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    out_uvs[DECAL_PASS_QUAD_IDX_3] = vec2_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    return DECAL_PASS_QUAD_VERTS;
}

static EngineResult draw_polygon_element(
    const DecalPassContext *ctx, uint32_t first_index, uint32_t index_count, Vec4 tint)
{
    GpuObjectUniforms3D uniforms = {0};
    uniforms.view_projection = ctx->view_projection;
    uniforms.model = mat4_identity();
    uniforms.tint = tint;
    EngineResult status = rhi_cmd_push_uniforms(
        ctx->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(
            ctx->commands, index_count, U32_ONE, first_index, I32_ZERO, U32_ZERO);
    }
    return status;
}

EngineResult decal_pass_record(
    const DecalPassContext *context,
    const DecalPassInstance *instances,
    size_t instance_count)
{
    if (context == NULL || context->device == NULL || context->commands == NULL ||
        (instances == NULL && instance_count > SIZE_ZERO) ||
        !rhi_pipeline_handle_is_valid(context->pipeline) ||
        !rhi_buffer_handle_is_valid(context->vertex_buffer) ||
        !rhi_buffer_handle_is_valid(context->index_buffer) ||
        context->index_count == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (instance_count == SIZE_ZERO || instances == NULL) {
        return ENGINE_RESULT_OK;
    }
    Vertex3D fallback_vertices[DECAL_PASS_FALLBACK_CAP * DECAL_PASS_MAX_POLY_VERTS];
    uint32_t fallback_indices[DECAL_PASS_FALLBACK_CAP * DECAL_PASS_MAX_POLY_INDICES];
    Vertex3D *v_buf = context->staging_vertices != NULL ? context->staging_vertices : fallback_vertices;
    size_t v_cap = context->staging_vertices != NULL && context->staging_vertex_capacity > SIZE_ZERO
        ? context->staging_vertex_capacity
        : (size_t)(DECAL_PASS_FALLBACK_CAP * DECAL_PASS_MAX_POLY_VERTS);
    uint32_t *i_buf = context->staging_indices != NULL ? context->staging_indices : fallback_indices;
    size_t i_cap = context->staging_indices != NULL && context->staging_index_capacity > SIZE_ZERO
        ? context->staging_index_capacity
        : (size_t)(DECAL_PASS_FALLBACK_CAP * DECAL_PASS_MAX_POLY_INDICES);

    size_t total_v = SIZE_ZERO;
    size_t total_i = SIZE_ZERO;
    Vec3 poly_verts[DECAL_PASS_MAX_POLY_VERTS];
    Vec2 poly_uvs[DECAL_PASS_MAX_POLY_VERTS];
    for (size_t i = SIZE_ZERO; i < instance_count; i += SIZE_ONE) {
        const DecalPassInstance *entry = &instances[i];
        if (entry->alpha < DECAL_PASS_MIN_ALPHA) { continue; }
        uint32_t vcount = resolve_instance_polygon(entry, poly_verts, poly_uvs);
        uint32_t icount = (vcount - U32_TWO) * DECAL_PASS_INDICES_PER_TRI;
        if (total_v + (size_t)vcount > v_cap || total_i + (size_t)icount > i_cap) { break; }
        uint32_t base_v = (uint32_t)total_v;
        Vec3 bias = vec3_scale(entry->world_normal, context->normal_offset);
        Vec4 tangent4 = {entry->tangent.x, entry->tangent.y, entry->tangent.z, PASSES_3D_FLOAT_ONE};
        for (uint32_t k = U32_ZERO; k < vcount; k += U32_ONE) {
            Vertex3D *dst = &v_buf[total_v + (size_t)k];
            dst->position = vec3_add(poly_verts[k], bias);
            dst->normal = entry->world_normal;
            dst->tangent = tangent4;
            dst->uv0 = poly_uvs[k];
        }
        for (uint32_t t = U32_ONE; t + U32_ONE < vcount; t += U32_ONE) {
            i_buf[total_i + DECAL_PASS_FAN_OFFSET_0] = base_v;
            i_buf[total_i + DECAL_PASS_FAN_OFFSET_1] = base_v + t;
            i_buf[total_i + DECAL_PASS_FAN_OFFSET_2] = base_v + t + U32_ONE;
            total_i += DECAL_PASS_INDICES_PER_TRI;
        }
        total_v += (size_t)vcount;
    }
    if (total_v == SIZE_ZERO || total_i == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    size_t v_byte_offset = context->vertex_offset * sizeof(Vertex3D);
    size_t i_byte_offset = context->index_offset * sizeof(uint32_t);
    EngineResult status = rhi_device_update_buffer(
        context->device, context->vertex_buffer, v_byte_offset, v_buf, total_v * sizeof(Vertex3D));
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_buffer(
            context->device, context->index_buffer, i_byte_offset, i_buf, total_i * sizeof(uint32_t));
    }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_pipeline(context->commands, context->pipeline); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ZERO, context->sampler); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(context->commands, U32_ONE, context->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(context->commands, U32_ZERO, context->vertex_buffer, v_byte_offset);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(context->commands, context->index_buffer, i_byte_offset, RHI_INDEX_32BIT);
    }
    if (status != ENGINE_RESULT_OK) { return status; }

    RhiTextureHandle current_albedo = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle current_normal = RHI_TEXTURE_HANDLE_INVALID;
    size_t draw_v_cursor = SIZE_ZERO;
    uint32_t draw_i_cursor = U32_ZERO;
    for (size_t i = SIZE_ZERO; i < instance_count; i += SIZE_ONE) {
        const DecalPassInstance *entry = &instances[i];
        if (entry->alpha < DECAL_PASS_MIN_ALPHA) { continue; }
        uint32_t vcount = entry->vertex_count >= DECAL_PASS_MIN_POLY_VERTS
            ? (entry->vertex_count <= DECAL_PASS_MAX_POLY_VERTS ? entry->vertex_count : DECAL_PASS_MAX_POLY_VERTS)
            : DECAL_PASS_QUAD_VERTS;
        uint32_t icount = (vcount - U32_TWO) * DECAL_PASS_INDICES_PER_TRI;
        if (draw_v_cursor + (size_t)vcount > total_v || (size_t)(draw_i_cursor + icount) > total_i) { break; }
        uint32_t slot = entry->material_slot < DECAL_PASS_MATERIAL_COUNT ? entry->material_slot : U32_ZERO;
        RhiTextureHandle target_albedo = rhi_texture_handle_is_valid(context->material_albedos[slot])
            ? context->material_albedos[slot]
            : context->albedo;
        if (rhi_texture_handle_is_valid(target_albedo) && !handles_equal(target_albedo, current_albedo)) {
            status = rhi_cmd_bind_texture(context->commands, U32_ZERO, target_albedo);
            if (status != ENGINE_RESULT_OK) { return status; }
            current_albedo = target_albedo;
        }
        RhiTextureHandle target_normal = rhi_texture_handle_is_valid(context->material_normals[slot])
            ? context->material_normals[slot]
            : (rhi_texture_handle_is_valid(context->default_normal) ? context->default_normal : target_albedo);
        if (rhi_texture_handle_is_valid(target_normal) && !handles_equal(target_normal, current_normal)) {
            status = rhi_cmd_bind_texture(context->commands, U32_ONE, target_normal);
            if (status != ENGINE_RESULT_OK) { return status; }
            current_normal = target_normal;
        }
        status = draw_polygon_element(context, draw_i_cursor, icount, unpack_color(entry->color, entry->alpha));
        if (status != ENGINE_RESULT_OK) { return status; }
        draw_v_cursor += (size_t)vcount;
        draw_i_cursor += icount;
    }
    return ENGINE_RESULT_OK;
}
