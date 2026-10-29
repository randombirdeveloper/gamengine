#include "renderer/passes_2d/debug_2d_pass.h"
#include <math.h>
#include <string.h>

ENGINE_NODISCARD EngineResult debug_2d_pass_init(
    Debug2DPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const Debug2DPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)DEBUG_2D_U32_ZERO, sizeof(Debug2DPass));
    uint32_t ml = desc->max_lines > DEBUG_2D_U32_ZERO ? desc->max_lines : DEBUG_2D_MAX_LINES;
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->color_target = desc->color_target;
    pass->max_lines = ml;
    pass->enabled = true;

    size_t vb_bytes = (size_t)ml * (size_t)DEBUG_2D_VERTICES_PER_LINE * sizeof(DebugVertex2D);
    EngineResult res = allocator_alloc(allocator, vb_bytes, DEBUG_2D_ALIGN_VERTEX, (void **)&pass->staging_vertices);
    if (engine_result_is_error(res)) return res;

    RhiBufferDesc vb_desc = { .size_bytes = vb_bytes, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    res = rhi_device_create_buffer(device, &vb_desc, &pass->vertex_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->staging_vertices, vb_bytes));
        return res;
    }
    pass->vtable.prepare = debug_2d_pass_prepare;
    pass->vtable.execute = debug_2d_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult debug_2d_pass_cleanup(Debug2DPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t vb_bytes = (size_t)pass->max_lines * (size_t)DEBUG_2D_VERTICES_PER_LINE * sizeof(DebugVertex2D);
    if (pass->device != NULL) {
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->vertex_buffer));
    }
    if (pass->staging_vertices != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->staging_vertices, vb_bytes));
    }
    memset(pass, (int)DEBUG_2D_U32_ZERO, sizeof(Debug2DPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_2d_pass_clear(Debug2DPass *pass)
{
    if (pass == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    pass->line_count = DEBUG_2D_U32_ZERO;
    pass->draw_call_count = DEBUG_2D_U32_ZERO;
    return ENGINE_RESULT_OK;
}

void debug_2d_pass_set_enabled(Debug2DPass *pass, bool enabled)
{
    if (pass != NULL) pass->enabled = enabled;
}

bool debug_2d_pass_is_enabled(const Debug2DPass *pass)
{
    return pass != NULL && pass->enabled;
}

ENGINE_NODISCARD EngineResult debug_2d_pass_add_line(
    Debug2DPass *pass,
    Vec3 start,
    Vec3 end,
    Vec4 color)
{
    if (pass == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (!pass->enabled) return ENGINE_RESULT_OK;
    if (pass->line_count >= pass->max_lines) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;

    uint32_t idx = pass->line_count * DEBUG_2D_VERTICES_PER_LINE;
    pass->staging_vertices[idx] = (DebugVertex2D){ start, color };
    pass->staging_vertices[idx + DEBUG_2D_U32_ONE] = (DebugVertex2D){ end, color };
    pass->line_count += DEBUG_2D_U32_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_2d_pass_add_box(
    Debug2DPass *pass,
    Vec3 center,
    Vec2 half_extents,
    Vec4 color)
{
    Vec3 p0 = vec3_create(center.x - half_extents.x, center.y - half_extents.y, center.z);
    Vec3 p1 = vec3_create(center.x + half_extents.x, center.y - half_extents.y, center.z);
    Vec3 p2 = vec3_create(center.x + half_extents.x, center.y + half_extents.y, center.z);
    Vec3 p3 = vec3_create(center.x - half_extents.x, center.y + half_extents.y, center.z);

    EngineResult res = debug_2d_pass_add_line(pass, p0, p1, color);
    if (engine_result_is_error(res)) return res;
    res = debug_2d_pass_add_line(pass, p1, p2, color);
    if (engine_result_is_error(res)) return res;
    res = debug_2d_pass_add_line(pass, p2, p3, color);
    if (engine_result_is_error(res)) return res;
    return debug_2d_pass_add_line(pass, p3, p0, color);
}

ENGINE_NODISCARD EngineResult debug_2d_pass_add_aabb(
    Debug2DPass *pass,
    AABB3 aabb,
    Vec4 color)
{
    Vec3 p0 = vec3_create(aabb.min.x, aabb.min.y, aabb.min.z);
    Vec3 p1 = vec3_create(aabb.max.x, aabb.min.y, aabb.min.z);
    Vec3 p2 = vec3_create(aabb.max.x, aabb.max.y, aabb.min.z);
    Vec3 p3 = vec3_create(aabb.min.x, aabb.max.y, aabb.min.z);

    EngineResult res = debug_2d_pass_add_line(pass, p0, p1, color);
    if (engine_result_is_error(res)) return res;
    res = debug_2d_pass_add_line(pass, p1, p2, color);
    if (engine_result_is_error(res)) return res;
    res = debug_2d_pass_add_line(pass, p2, p3, color);
    if (engine_result_is_error(res)) return res;
    return debug_2d_pass_add_line(pass, p3, p0, color);
}

ENGINE_NODISCARD EngineResult debug_2d_pass_add_circle(
    Debug2DPass *pass,
    Vec3 center,
    float radius,
    Vec4 color)
{
    float step = DEBUG_2D_TWO_PI / (float)DEBUG_2D_CIRCLE_SEGMENTS;
    for (uint32_t i = DEBUG_2D_U32_ZERO; i < DEBUG_2D_CIRCLE_SEGMENTS; ++i) {
        float a0 = (float)i * step;
        float a1 = (float)(i + DEBUG_2D_U32_ONE) * step;
        Vec3 p0 = vec3_create(center.x + (radius * cosf(a0)), center.y + (radius * sinf(a0)), center.z);
        Vec3 p1 = vec3_create(center.x + (radius * cosf(a1)), center.y + (radius * sinf(a1)), center.z);
        EngineResult res = debug_2d_pass_add_line(pass, p0, p1, color);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_2d_pass_add_ray(
    Debug2DPass *pass,
    Ray3 ray,
    float length,
    Vec4 color)
{
    Vec3 end = vec3_create(ray.origin.x + (ray.direction.x * length),
                           ray.origin.y + (ray.direction.y * length),
                           ray.origin.z + (ray.direction.z * length));
    return debug_2d_pass_add_line(pass, ray.origin, end, color);
}

ENGINE_NODISCARD EngineResult debug_2d_pass_get_vtable(
    Debug2DPass *pass,
    const RenderPassVTable **out_vtable)
{
    if (pass == NULL || out_vtable == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_vtable = &pass->vtable;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult debug_2d_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    Debug2DPass *pass = (Debug2DPass *)self;
    if (pass == NULL || ctx == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled || pass->line_count == DEBUG_2D_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    RenderDrawCommand cmd = {
        .sort_key = render_key_build(DEBUG_2D_RENDER_LAYER, (uint8_t)RENDER_TRANSLUCENCY_OPAQUE,
                                     (uint16_t)DEBUG_2D_U32_ZERO, DEBUG_2D_U32_ZERO, (uint16_t)DEBUG_2D_U32_ZERO),
        .material_id = DEBUG_2D_U32_ZERO,
        .user_data = pass
    };
    return render_queue_push(ctx->queue, &cmd);
}

ENGINE_NODISCARD EngineResult debug_2d_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    Debug2DPass *pass = (Debug2DPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!pass->enabled || pass->line_count == DEBUG_2D_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    size_t upload_bytes = (size_t)pass->line_count * (size_t)DEBUG_2D_VERTICES_PER_LINE * sizeof(DebugVertex2D);
    EngineResult res = rhi_device_update_buffer(pass->device, pass->vertex_buffer,
                                               DEBUG_2D_U32_ZERO, pass->staging_vertices, upload_bytes);
    if (engine_result_is_error(res)) return res;

    RhiRenderPassDesc pass_desc = {
        .color_attachments = { { .texture = pass->color_target, .load_op = RHI_LOAD_OP_LOAD, .store_op = RHI_STORE_OP_STORE } },
        .color_attachment_count = DEBUG_2D_U32_ONE
    };
    res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) return res;

    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline)) &&
        engine_result_is_ok(rhi_cmd_bind_vertex_buffer(ctx->cmd_list, DEBUG_2D_U32_ZERO, pass->vertex_buffer, (size_t)DEBUG_2D_U32_ZERO))) {
        uint32_t vertex_count = pass->line_count * DEBUG_2D_VERTICES_PER_LINE;
        res = rhi_cmd_draw(ctx->cmd_list, vertex_count, DEBUG_2D_U32_ONE, DEBUG_2D_U32_ZERO, DEBUG_2D_U32_ZERO);
        if (engine_result_is_ok(res)) {
            pass->draw_call_count += DEBUG_2D_U32_ONE;
        }
    }
    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

uint32_t debug_2d_pass_get_draw_call_count(const Debug2DPass *pass)
{
    return pass != NULL ? pass->draw_call_count : DEBUG_2D_U32_ZERO;
}

uint32_t debug_2d_pass_get_line_count(const Debug2DPass *pass)
{
    return pass != NULL ? pass->line_count : DEBUG_2D_U32_ZERO;
}
