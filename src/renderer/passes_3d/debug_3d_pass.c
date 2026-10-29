#include "renderer/passes_3d/debug_3d_pass.h"
#include <string.h>

ENGINE_NODISCARD EngineResult debug_3d_pass_init(
    Debug3DPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const Debug3DPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(Debug3DPass));
    uint32_t ml = desc->max_lines > PASSES_3D_U32_ZERO ? desc->max_lines : DEBUG_3D_MAX_LINES;
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->color_target = desc->color_target;
    pass->depth_target = desc->depth_target;
    pass->max_lines = ml;
    pass->enabled = true;

    size_t vb_bytes = (size_t)ml * (size_t)DEBUG_3D_VERTICES_PER_LINE * sizeof(DebugVertex3D);
    EngineResult res = allocator_alloc(allocator, vb_bytes, DEBUG_3D_ALIGN_VERTEX, (void **)&pass->staging_vertices);
    if (engine_result_is_error(res)) {
        return res;
    }

    RhiBufferDesc vb_desc = {
        .size_bytes = vb_bytes,
        .usage_flags = RHI_BUFFER_USAGE_VERTEX
    };
    res = rhi_device_create_buffer(device, &vb_desc, &pass->vertex_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->staging_vertices, vb_bytes));
        return res;
    }

    pass->vtable.prepare = debug_3d_pass_prepare;
    pass->vtable.execute = debug_3d_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult debug_3d_pass_cleanup(
    Debug3DPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t vb_bytes = (size_t)pass->max_lines * (size_t)DEBUG_3D_VERTICES_PER_LINE * sizeof(DebugVertex3D);
    if (pass->device != NULL) {
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->vertex_buffer));
    }
    if (pass->staging_vertices != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->staging_vertices, vb_bytes));
    }
    memset(pass, (int)PASSES_3D_U32_ZERO, sizeof(Debug3DPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_3d_pass_clear(
    Debug3DPass *pass)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->line_count = PASSES_3D_U32_ZERO;
    pass->draw_call_count = PASSES_3D_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_3d_pass_add_line(
    Debug3DPass *pass,
    Vec3 start,
    Vec3 end,
    Vec4 color)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->line_count >= pass->max_lines) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = pass->line_count * DEBUG_3D_VERTICES_PER_LINE;
    pass->staging_vertices[idx].position = start;
    pass->staging_vertices[idx].color = color;
    pass->staging_vertices[idx + PASSES_3D_U32_ONE].position = end;
    pass->staging_vertices[idx + PASSES_3D_U32_ONE].color = color;
    pass->line_count += PASSES_3D_U32_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_3d_pass_add_box(
    Debug3DPass *pass,
    AABB3 box,
    Vec4 color)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 p000 = vec3_create(box.min.x, box.min.y, box.min.z);
    Vec3 p001 = vec3_create(box.min.x, box.min.y, box.max.z);
    Vec3 p010 = vec3_create(box.min.x, box.max.y, box.min.z);
    Vec3 p011 = vec3_create(box.min.x, box.max.y, box.max.z);
    Vec3 p100 = vec3_create(box.max.x, box.min.y, box.min.z);
    Vec3 p101 = vec3_create(box.max.x, box.min.y, box.max.z);
    Vec3 p110 = vec3_create(box.max.x, box.max.y, box.min.z);
    Vec3 p111 = vec3_create(box.max.x, box.max.y, box.max.z);

    EngineResult res = debug_3d_pass_add_line(pass, p000, p100, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p010, p110, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p001, p101, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p011, p111, color);
    if (engine_result_is_error(res)) return res;

    res = debug_3d_pass_add_line(pass, p000, p010, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p100, p110, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p001, p011, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p101, p111, color);
    if (engine_result_is_error(res)) return res;

    res = debug_3d_pass_add_line(pass, p000, p001, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p100, p101, color);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, p010, p011, color);
    if (engine_result_is_error(res)) return res;
    return debug_3d_pass_add_line(pass, p110, p111, color);
}

ENGINE_NODISCARD EngineResult debug_3d_pass_add_ray(
    Debug3DPass *pass,
    Ray3 ray,
    float length,
    Vec4 color)
{
    if (pass == NULL || length <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 end = vec3_add(ray.origin, vec3_scale(ray.direction, length));
    return debug_3d_pass_add_line(pass, ray.origin, end, color);
}

ENGINE_NODISCARD EngineResult debug_3d_pass_add_axes(
    Debug3DPass *pass,
    const Transform3D *transform,
    float axis_length)
{
    if (pass == NULL || transform == NULL || axis_length <= PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 origin = transform3d_transform_point(transform, vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO));
    Vec3 dir_x = transform3d_transform_direction(transform, vec3_create(axis_length, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO));
    Vec3 dir_y = transform3d_transform_direction(transform, vec3_create(PASSES_3D_FLOAT_ZERO, axis_length, PASSES_3D_FLOAT_ZERO));
    Vec3 dir_z = transform3d_transform_direction(transform, vec3_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, axis_length));

    Vec4 red = vec4_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    Vec4 green = vec4_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE);
    Vec4 blue = vec4_create(PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ZERO, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);

    EngineResult res = debug_3d_pass_add_line(pass, origin, vec3_add(origin, dir_x), red);
    if (engine_result_is_error(res)) return res;
    res = debug_3d_pass_add_line(pass, origin, vec3_add(origin, dir_y), green);
    if (engine_result_is_error(res)) return res;
    return debug_3d_pass_add_line(pass, origin, vec3_add(origin, dir_z), blue);
}

ENGINE_NODISCARD EngineResult debug_3d_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    Debug3DPass *pass = (Debug3DPass *)self;
    if (pass == NULL || ctx == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled || pass->line_count == PASSES_3D_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    RenderDrawCommand cmd = {
        .sort_key = render_key_build(
            (uint8_t)DEBUG_3D_LAYER,
            (uint8_t)RENDER_TRANSLUCENCY_OPAQUE,
            (uint16_t)PASSES_3D_U32_ZERO,
            PASSES_3D_U32_ZERO,
            (uint16_t)PASSES_3D_U32_ZERO),
        .material_id = PASSES_3D_U32_ZERO,
        .user_data = pass
    };
    return render_queue_push(ctx->queue, &cmd);
}

ENGINE_NODISCARD EngineResult debug_3d_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    Debug3DPass *pass = (Debug3DPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled || pass->line_count == PASSES_3D_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    size_t upload_bytes = (size_t)pass->line_count * (size_t)DEBUG_3D_VERTICES_PER_LINE * sizeof(DebugVertex3D);
    EngineResult res = rhi_device_update_buffer(pass->device, pass->vertex_buffer, PASSES_3D_U32_ZERO, pass->staging_vertices, upload_bytes);
    if (engine_result_is_error(res)) {
        return res;
    }

    RhiRenderPassDesc pass_desc = {
        .color_attachments = {
            {
                .texture = pass->color_target,
                .load_op = RHI_LOAD_OP_LOAD,
                .store_op = RHI_STORE_OP_STORE
            }
        },
        .color_attachment_count = PASSES_3D_U32_ONE,
        .has_depth_stencil = true,
        .depth_stencil_attachment = {
            .texture = pass->depth_target,
            .load_op = RHI_LOAD_OP_LOAD,
            .store_op = RHI_STORE_OP_STORE,
            .clear_depth = PASSES_3D_CLEAR_DEPTH_ONE,
            .clear_stencil = (uint8_t)PASSES_3D_CLEAR_STENCIL_ZERO
        }
    };

    res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) {
        return res;
    }

    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline)) &&
        engine_result_is_ok(rhi_cmd_bind_vertex_buffer(ctx->cmd_list, PASSES_3D_U32_ZERO, pass->vertex_buffer, (size_t)PASSES_3D_U32_ZERO))) {
        uint32_t vertex_count = pass->line_count * DEBUG_3D_VERTICES_PER_LINE;
        res = rhi_cmd_draw(ctx->cmd_list, vertex_count, PASSES_3D_U32_ONE, PASSES_3D_U32_ZERO, PASSES_3D_U32_ZERO);
        if (engine_result_is_ok(res)) {
            pass->draw_call_count += PASSES_3D_U32_ONE;
        }
    }

    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

const RenderPassVTable *debug_3d_pass_get_vtable(
    const Debug3DPass *pass)
{
    return pass != NULL ? &pass->vtable : NULL;
}

uint32_t debug_3d_pass_get_line_count(
    const Debug3DPass *pass)
{
    return pass != NULL ? pass->line_count : PASSES_3D_U32_ZERO;
}

uint32_t debug_3d_pass_get_draw_call_count(
    const Debug3DPass *pass)
{
    return pass != NULL ? pass->draw_call_count : PASSES_3D_U32_ZERO;
}
