#include "ui/ui_render_pass.h"
#include <string.h>
#include "renderer/rhi/rhi_uniforms.h"

static EngineResult ui_canvas_pass_build_indices(
    Allocator *allocator,
    RhiDevice *device,
    uint32_t max_quads,
    RhiBufferHandle *out_handle)
{
    size_t index_count = (size_t)max_quads * (size_t)UI_INDICES_PER_QUAD;
    size_t total_bytes = index_count * sizeof(uint16_t);
    void *mem = NULL;
    EngineResult res = allocator_alloc(allocator, total_bytes, UI_ALIGN_INDEX, &mem);
    if (engine_result_is_error(res)) return res;

    uint16_t *indices = (uint16_t *)mem;
    for (uint32_t i = UI_U32_ZERO; i < max_quads; ++i) {
        uint16_t base = (uint16_t)(i * UI_VERTICES_PER_QUAD);
        size_t off = (size_t)i * (size_t)UI_INDICES_PER_QUAD;
        indices[off + UI_INDEX_0] = (uint16_t)(base + UI_CORNER_0);
        indices[off + UI_INDEX_1] = (uint16_t)(base + UI_CORNER_1);
        indices[off + UI_INDEX_2] = (uint16_t)(base + UI_CORNER_2);
        indices[off + UI_INDEX_3] = (uint16_t)(base + UI_CORNER_2);
        indices[off + UI_INDEX_4] = (uint16_t)(base + UI_CORNER_3);
        indices[off + UI_INDEX_5] = (uint16_t)(base + UI_CORNER_0);
    }
    RhiBufferDesc ib_desc = { .size_bytes = total_bytes, .usage_flags = RHI_BUFFER_USAGE_INDEX };
    res = rhi_device_create_buffer(device, &ib_desc, out_handle);
    if (engine_result_is_ok(res)) {
        res = rhi_device_update_buffer(device, *out_handle, UI_U32_ZERO, mem, total_bytes);
    }
    engine_result_ignore(allocator_free(allocator, mem, total_bytes));
    return res;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_init(
    UiCanvasPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const UiCanvasPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)UI_U32_ZERO, sizeof(UiCanvasPass));
    uint32_t mq = desc->max_quads > UI_U32_ZERO ? desc->max_quads : UI_MAX_BATCH_QUADS;
    if (mq > UI_MAX_QUAD_INDEX_LIMIT) mq = UI_MAX_QUAD_INDEX_LIMIT;
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->sampler = desc->sampler;
    pass->color_target = desc->color_target;
    pass->default_texture = desc->default_texture;
    pass->max_quads = mq;

    size_t vb_bytes = (size_t)mq * (size_t)UI_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    EngineResult res = allocator_alloc(allocator, vb_bytes, UI_ALIGN_VERTEX, (void **)&pass->vertex_staging);
    if (engine_result_is_error(res)) return res;

    RhiBufferDesc vb_desc = { .size_bytes = vb_bytes, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    res = rhi_device_create_buffer(device, &vb_desc, &pass->vertex_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        memset(pass, (int)UI_U32_ZERO, sizeof(UiCanvasPass));
        return res;
    }
    res = ui_canvas_pass_build_indices(allocator, device, mq, &pass->index_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(rhi_device_destroy_buffer(device, pass->vertex_buffer));
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        memset(pass, (int)UI_U32_ZERO, sizeof(UiCanvasPass));
        return res;
    }
    pass->vtable.prepare = ui_canvas_pass_prepare;
    pass->vtable.execute = ui_canvas_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult ui_canvas_pass_cleanup(UiCanvasPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t vb_bytes = (size_t)pass->max_quads * (size_t)UI_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    if (pass->device != NULL) {
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->vertex_buffer));
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->index_buffer));
    }
    if (pass->vertex_staging != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->vertex_staging, vb_bytes));
    }
    memset(pass, (int)UI_U32_ZERO, sizeof(UiCanvasPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_submit(
    UiCanvasPass *pass,
    const UiWidgetTree *tree,
    float canvas_width,
    float canvas_height)
{
    if (pass == NULL || tree == NULL || canvas_width <= UI_FLOAT_ZERO || canvas_height <= UI_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->active_tree = tree;
    pass->canvas_width = canvas_width;
    pass->canvas_height = canvas_height;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_clear(UiCanvasPass *pass)
{
    if (pass == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    pass->active_tree = NULL;
    pass->draw_call_count = UI_U32_ZERO;
    pass->quad_count = UI_U32_ZERO;
    pass->uploaded_bytes = UI_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_get_vtable(
    UiCanvasPass *pass,
    const RenderPassVTable **out_vtable)
{
    if (pass == NULL || out_vtable == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_vtable = &pass->vtable;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    UiCanvasPass *pass = (UiCanvasPass *)self;
    if (pass == NULL || ctx == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->active_tree == NULL) return ENGINE_RESULT_OK;

    const UiWidgetTree *tree = pass->active_tree;
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        const UiWidget *w = &tree->widgets[i];
        if (!w->visible) continue;
        uint32_t tex_slot = w->texture.slot_index;
        RenderDrawCommand cmd = {
            .sort_key = render_key_build(UI_RENDER_LAYER, (uint8_t)RENDER_TRANSLUCENCY_TRANSLUCENT, (uint16_t)i, tex_slot, (uint16_t)i),
            .material_id = tex_slot,
            .user_data = (void *)(uintptr_t)i
        };
        EngineResult res = render_queue_push(ctx->queue, &cmd);
        if (engine_result_is_error(res)) return res;
    }
    return ENGINE_RESULT_OK;
}

static uint32_t ui_emit_widget_quads(
    UiCanvasPass *pass,
    const UiWidget *w,
    uint32_t quad_offset)
{
    if (quad_offset >= pass->max_quads) return UI_U32_ZERO;
    if (w->type == UI_WIDGET_TYPE_TEXT) {
        uint32_t to_emit = w->shaped.quad_count;
        if (quad_offset + to_emit > pass->max_quads) to_emit = pass->max_quads - quad_offset;
        float sc = (w->text_scale > UI_FLOAT_ZERO) ? w->text_scale : UI_FLOAT_ONE;
        for (uint32_t q = UI_U32_ZERO; q < to_emit; ++q) {
            SpriteVertex2D *dst = &pass->vertex_staging[(quad_offset + q) * UI_VERTICES_PER_QUAD];
            const UiTextQuad *tq = &w->shaped.quads[q];
            for (uint32_t v = UI_U32_ZERO; v < UI_VERTICES_PER_QUAD; ++v) {
                dst[v] = (SpriteVertex2D){
                    .position = vec3_create(w->computed_rect.x + (tq->vertices[v].position.x * sc),
                                            w->computed_rect.y + (tq->vertices[v].position.y * sc),
                                            UI_FLOAT_ZERO),
                    .uv = tq->vertices[v].uv,
                    .color = w->color
                };
            }
        }
        return to_emit;
    }
    float x0 = w->computed_rect.x;
    float y0 = w->computed_rect.y;
    float x1 = x0 + w->computed_rect.width;
    float y1 = y0 + w->computed_rect.height;
    SpriteVertex2D *dst = &pass->vertex_staging[quad_offset * UI_VERTICES_PER_QUAD];
    dst[UI_CORNER_0] = (SpriteVertex2D){ vec3_create(x0, y0, UI_FLOAT_ZERO), vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ZERO), w->color };
    dst[UI_CORNER_1] = (SpriteVertex2D){ vec3_create(x1, y0, UI_FLOAT_ZERO), vec2_create(UI_FLOAT_ONE, UI_FLOAT_ZERO), w->color };
    dst[UI_CORNER_2] = (SpriteVertex2D){ vec3_create(x1, y1, UI_FLOAT_ZERO), vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE), w->color };
    dst[UI_CORNER_3] = (SpriteVertex2D){ vec3_create(x0, y1, UI_FLOAT_ZERO), vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ONE), w->color };
    return UI_U32_ONE;
}

ENGINE_NODISCARD EngineResult ui_canvas_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    UiCanvasPass *pass = (UiCanvasPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->active_tree == NULL) return ENGINE_RESULT_OK;
    const UiWidgetTree *tree = pass->active_tree;
    EngineResult res = render_queue_sort(ctx->queue);
    if (engine_result_is_error(res)) return res;

    size_t cmd_count = render_queue_count(ctx->queue);
    uint32_t total_quads = UI_U32_ZERO;
    pass->draw_call_count = UI_U32_ZERO;
    pass->uploaded_bytes = UI_U32_ZERO;

    for (size_t i = UI_U32_ZERO; i < cmd_count; ++i) {
        RenderDrawCommand cmd = {0};
        res = render_queue_get(ctx->queue, i, &cmd);
        if (engine_result_is_error(res)) return res;
        uint32_t widget_idx = (uint32_t)(uintptr_t)cmd.user_data;
        if (widget_idx >= tree->widget_count) continue;
        const UiWidget *w = &tree->widgets[widget_idx];
        uint32_t needed = (w->type == UI_WIDGET_TYPE_TEXT) ? w->shaped.quad_count : UI_U32_ONE;
        if (total_quads + needed > pass->max_quads) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        total_quads += ui_emit_widget_quads(pass, w, total_quads);
    }
    pass->quad_count = total_quads;
    if (total_quads == UI_U32_ZERO) return ENGINE_RESULT_OK;

    size_t upload_bytes = (size_t)total_quads * (size_t)UI_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    res = rhi_device_update_buffer(pass->device, pass->vertex_buffer, UI_U32_ZERO, pass->vertex_staging, upload_bytes);
    if (engine_result_is_error(res)) return res;
    pass->uploaded_bytes = (uint32_t)upload_bytes;

    RhiRenderPassDesc pass_desc = {
        .color_attachments = { { .texture = pass->color_target, .load_op = RHI_LOAD_OP_LOAD, .store_op = RHI_STORE_OP_STORE } },
        .color_attachment_count = UI_U32_ONE
    };
    res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) return res;

    Mat4 ortho = mat4_ortho_rh_zo(UI_FLOAT_ZERO, pass->canvas_width, pass->canvas_height, UI_FLOAT_ZERO, -UI_FLOAT_ONE, UI_FLOAT_ONE);
    engine_result_ignore(rhi_cmd_push_uniforms(ctx->cmd_list, RHI_SHADER_STAGE_VERTEX, UI_U32_ZERO, &ortho, sizeof(Mat4)));

    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline)) &&
        engine_result_is_ok(rhi_cmd_bind_vertex_buffer(ctx->cmd_list, UI_U32_ZERO, pass->vertex_buffer, UI_U32_ZERO)) &&
        engine_result_is_ok(rhi_cmd_bind_index_buffer(ctx->cmd_list, pass->index_buffer, UI_U32_ZERO, RHI_INDEX_16BIT)) &&
        engine_result_is_ok(rhi_cmd_bind_sampler(ctx->cmd_list, UI_U32_ZERO, pass->sampler))) {
        RhiTextureHandle cur_tex = RHI_TEXTURE_HANDLE_INVALID;
        uint32_t batch_start = UI_U32_ZERO;
        uint32_t batch_quads = UI_U32_ZERO;
        uint32_t quad_cursor = UI_U32_ZERO;
        for (size_t i = UI_U32_ZERO; i < cmd_count; ++i) {
            RenderDrawCommand cmd = {0};
            engine_result_ignore(render_queue_get(ctx->queue, i, &cmd));
            uint32_t wi = (uint32_t)(uintptr_t)cmd.user_data;
            if (wi >= tree->widget_count) continue;
            const UiWidget *w = &tree->widgets[wi];
            uint32_t w_quads = (w->type == UI_WIDGET_TYPE_TEXT) ? w->shaped.quad_count : UI_U32_ONE;
            if (w_quads == UI_U32_ZERO) continue;
            RhiTextureHandle tex = rhi_texture_handle_is_valid(w->texture) ? w->texture : pass->default_texture;
            bool split = batch_quads > UI_U32_ZERO &&
                (tex.slot_index != cur_tex.slot_index || tex.generation != cur_tex.generation);
            if (split) {
                if (rhi_texture_handle_is_valid(cur_tex)) {
                    engine_result_ignore(rhi_cmd_bind_texture(ctx->cmd_list, UI_U32_ZERO, cur_tex));
                }
                res = rhi_cmd_draw_indexed(ctx->cmd_list, batch_quads * UI_INDICES_PER_QUAD, UI_U32_ONE,
                    batch_start * UI_INDICES_PER_QUAD, (int32_t)UI_U32_ZERO, UI_U32_ZERO);
                if (engine_result_is_ok(res)) pass->draw_call_count += UI_U32_ONE;
                batch_start = quad_cursor;
                batch_quads = UI_U32_ZERO;
            }
            cur_tex = tex;
            batch_quads += w_quads;
            quad_cursor += w_quads;
        }
        if (batch_quads > UI_U32_ZERO) {
            if (rhi_texture_handle_is_valid(cur_tex)) {
                engine_result_ignore(rhi_cmd_bind_texture(ctx->cmd_list, UI_U32_ZERO, cur_tex));
            }
            res = rhi_cmd_draw_indexed(ctx->cmd_list, batch_quads * UI_INDICES_PER_QUAD, UI_U32_ONE,
                batch_start * UI_INDICES_PER_QUAD, (int32_t)UI_U32_ZERO, UI_U32_ZERO);
            if (engine_result_is_ok(res)) pass->draw_call_count += UI_U32_ONE;
        }
    }
    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

uint32_t ui_canvas_pass_get_draw_call_count(const UiCanvasPass *pass) { return pass != NULL ? pass->draw_call_count : UI_U32_ZERO; }
uint32_t ui_canvas_pass_get_quad_count(const UiCanvasPass *pass) { return pass != NULL ? pass->quad_count : UI_U32_ZERO; }
uint32_t ui_canvas_pass_get_uploaded_bytes(const UiCanvasPass *pass) { return pass != NULL ? pass->uploaded_bytes : UI_U32_ZERO; }
