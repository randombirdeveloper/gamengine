#include "renderer/passes_2d/sprite_batch_pass.h"
#include <string.h>
#include "renderer/core/render_queue.h"

static EngineResult sprite_batch_build_indices(
    Allocator *allocator,
    RhiDevice *device,
    uint32_t max_sprites,
    RhiBufferHandle *out_handle)
{
    size_t index_count = (size_t)max_sprites * (size_t)SPRITE_INDICES_PER_QUAD;
    size_t total_bytes = index_count * sizeof(uint16_t);
    void *indices_mem = NULL;
    EngineResult res = allocator_alloc(allocator, total_bytes, SPRITE_ALIGN_INDEX, &indices_mem);
    if (engine_result_is_error(res)) {
        return res;
    }
    uint16_t *indices = (uint16_t *)indices_mem;
    for (uint32_t i = SPRITE_U32_ZERO; i < max_sprites; ++i) {
        uint16_t base = (uint16_t)(i * SPRITE_VERTICES_PER_QUAD);
        size_t off = (size_t)i * (size_t)SPRITE_INDICES_PER_QUAD;
        indices[off + SPRITE_INDEX_0] = (uint16_t)(base + SPRITE_CORNER_0);
        indices[off + SPRITE_INDEX_1] = (uint16_t)(base + SPRITE_CORNER_1);
        indices[off + SPRITE_INDEX_2] = (uint16_t)(base + SPRITE_CORNER_2);
        indices[off + SPRITE_INDEX_3] = (uint16_t)(base + SPRITE_CORNER_2);
        indices[off + SPRITE_INDEX_4] = (uint16_t)(base + SPRITE_CORNER_3);
        indices[off + SPRITE_INDEX_5] = (uint16_t)(base + SPRITE_CORNER_0);
    }
    RhiBufferDesc ib_desc = { .size_bytes = total_bytes, .usage_flags = RHI_BUFFER_USAGE_INDEX };
    res = rhi_device_create_buffer(device, &ib_desc, out_handle);
    if (engine_result_is_ok(res)) {
        res = rhi_device_update_buffer(device, *out_handle, SPRITE_BATCH_OFFSET_ZERO, indices_mem, total_bytes);
    }
    engine_result_ignore(allocator_free(allocator, indices_mem, total_bytes));
    return res;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_init(
    SpriteBatchPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const SpriteBatchPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)SPRITE_U32_ZERO, sizeof(SpriteBatchPass));
    uint32_t cap = desc->max_sprites > SPRITE_U32_ZERO ? desc->max_sprites : SPRITE_BATCH_DEFAULT_MAX_SPRITES;
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->sampler = desc->sampler;
    pass->color_target = desc->color_target;
    pass->max_sprites = cap;

    size_t vb_bytes = (size_t)cap * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    EngineResult res = allocator_alloc(allocator, vb_bytes, SPRITE_ALIGN_VERTEX, (void **)&pass->vertex_staging);
    if (engine_result_is_error(res)) {
        return res;
    }
    size_t items_bytes = (size_t)cap * sizeof(SpriteBatchItem);
    res = allocator_alloc(allocator, items_bytes, _Alignof(SpriteBatchItem), (void **)&pass->staged_items);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        return res;
    }
    RhiBufferDesc vb_desc = { .size_bytes = vb_bytes, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    res = rhi_device_create_buffer(device, &vb_desc, &pass->vertex_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->staged_items, items_bytes));
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        return res;
    }
    res = sprite_batch_build_indices(allocator, device, cap, &pass->index_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(rhi_device_destroy_buffer(device, pass->vertex_buffer));
        engine_result_ignore(allocator_free(allocator, pass->staged_items, items_bytes));
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        return res;
    }
    pass->vtable.prepare = sprite_batch_pass_prepare;
    pass->vtable.execute = sprite_batch_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult sprite_batch_pass_cleanup(SpriteBatchPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t vb_bytes = (size_t)pass->max_sprites * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    size_t items_bytes = (size_t)pass->max_sprites * sizeof(SpriteBatchItem);
    if (pass->device != NULL) {
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->vertex_buffer));
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->index_buffer));
    }
    if (pass->staged_items != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->staged_items, items_bytes));
    }
    if (pass->vertex_staging != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->vertex_staging, vb_bytes));
    }
    memset(pass, (int)SPRITE_U32_ZERO, sizeof(SpriteBatchPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_clear(SpriteBatchPass *pass)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->staged_count = SPRITE_U32_ZERO;
    pass->culled_count = SPRITE_U32_ZERO;
    pass->drawn_count = SPRITE_U32_ZERO;
    pass->draw_call_count = SPRITE_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_submit(
    SpriteBatchPass *pass,
    const Sprite2DComponent *sprite,
    const Transform3D *transform)
{
    if (pass == NULL || sprite == NULL || transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->staged_count >= pass->max_sprites) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    pass->staged_items[pass->staged_count].sprite = *sprite;
    pass->staged_items[pass->staged_count].transform = *transform;
    pass->staged_count += SPRITE_U32_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_get_vtable(
    SpriteBatchPass *pass,
    const RenderPassVTable **out_vtable)
{
    if (pass == NULL || out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_vtable = &pass->vtable;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    SpriteBatchPass *pass = (SpriteBatchPass *)self;
    if (pass == NULL || ctx == NULL || ctx->camera == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = SPRITE_U32_ZERO; i < pass->staged_count; ++i) {
        const SpriteBatchItem *item = &pass->staged_items[i];
        if (!item->sprite.visible) {
            continue;
        }
        AABB3 bounds = {0};
        EngineResult res = sprite_component_compute_bounds(&item->sprite, &item->transform, &bounds);
        if (engine_result_is_error(res)) {
            return res;
        }
        if (!frustum_contains_aabb(&ctx->camera->frustum, bounds)) {
            pass->culled_count += SPRITE_U32_ONE;
            continue;
        }
        uint8_t trans = item->sprite.color_tint.w < SPRITE_FLOAT_ONE ? (uint8_t)RENDER_TRANSLUCENCY_TRANSLUCENT : (uint8_t)RENDER_TRANSLUCENCY_OPAQUE;
        uint16_t depth = (uint16_t)(item->transform.position.z + (float)SPRITE_DEPTH_HALF_U16);
        RenderDrawCommand cmd = {
            .sort_key = render_key_build(item->sprite.layer, trans, depth, item->sprite.texture.slot_index, (uint16_t)i),
            .material_id = item->sprite.texture.slot_index,
            .user_data = (void *)(uintptr_t)i
        };
        res = render_queue_push(ctx->queue, &cmd);
        if (engine_result_is_error(res)) {
            return res;
        }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult sprite_batch_dispatch_runs(
    SpriteBatchPass *pass,
    RenderGraphContext *ctx,
    size_t count)
{
    size_t run_start = SPRITE_BATCH_OFFSET_ZERO;
    while (run_start < count) {
        RenderDrawCommand first_cmd = {0};
        EngineResult res = render_queue_get_filtered(ctx->queue, (uint8_t)RENDER_LAYER_2D_BACKGROUND, (uint8_t)RENDER_LAYER_2D_UI, run_start, &first_cmd);
        if (engine_result_is_error(res)) return res;
        uint32_t first_idx = (uint32_t)(uintptr_t)first_cmd.user_data;
        if (first_idx >= pass->staged_count) {
            run_start += (size_t)SPRITE_U32_ONE;
            continue;
        }
        RhiTextureHandle current_tex = pass->staged_items[first_idx].sprite.texture;
        size_t run_end = run_start + (size_t)SPRITE_U32_ONE;
        while (run_end < count) {
            RenderDrawCommand next_cmd = {0};
            res = render_queue_get_filtered(ctx->queue, (uint8_t)RENDER_LAYER_2D_BACKGROUND, (uint8_t)RENDER_LAYER_2D_UI, run_end, &next_cmd);
            if (engine_result_is_error(res) || next_cmd.material_id != first_cmd.material_id) break;
            run_end += (size_t)SPRITE_U32_ONE;
        }
        uint32_t run_sprites = (uint32_t)(run_end - run_start);
        uint32_t run_indices = run_sprites * SPRITE_INDICES_PER_QUAD;
        uint32_t first_index = (uint32_t)run_start * SPRITE_INDICES_PER_QUAD;
        res = rhi_cmd_bind_texture(ctx->cmd_list, SPRITE_BATCH_TEX_BIND_ZERO, current_tex);
        if (engine_result_is_error(res)) return res;
        res = rhi_cmd_draw_indexed(ctx->cmd_list, run_indices, SPRITE_BATCH_INSTANCE_ONE, first_index, SPRITE_BATCH_INT32_ZERO, SPRITE_U32_ZERO);
        if (engine_result_is_error(res)) return res;
        pass->draw_call_count += SPRITE_U32_ONE;
        run_start = run_end;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sprite_batch_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    SpriteBatchPass *pass = (SpriteBatchPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->staged_count == SPRITE_U32_ZERO) return ENGINE_RESULT_OK;
    EngineResult res = render_queue_sort(ctx->queue);
    if (engine_result_is_error(res)) return res;
    size_t count = render_queue_count_filtered(ctx->queue, (uint8_t)RENDER_LAYER_2D_BACKGROUND, (uint8_t)RENDER_LAYER_2D_UI);
    if (count == (size_t)SPRITE_U32_ZERO) return ENGINE_RESULT_OK;
    pass->drawn_count = SPRITE_U32_ZERO;
    pass->draw_call_count = SPRITE_U32_ZERO;
    for (size_t i = (size_t)SPRITE_U32_ZERO; i < count; ++i) {
        RenderDrawCommand cmd = {0};
        res = render_queue_get_filtered(ctx->queue, (uint8_t)RENDER_LAYER_2D_BACKGROUND, (uint8_t)RENDER_LAYER_2D_UI, i, &cmd);
        if (engine_result_is_error(res)) return res;
        uint32_t item_idx = (uint32_t)(uintptr_t)cmd.user_data;
        if (item_idx >= pass->staged_count || pass->drawn_count >= pass->max_sprites) continue;
        const SpriteBatchItem *item = &pass->staged_items[item_idx];
        SpriteVertex2D *dst = &pass->vertex_staging[pass->drawn_count * SPRITE_VERTICES_PER_QUAD];
        res = sprite_component_generate_vertices(&item->sprite, &item->transform, dst);
        if (engine_result_is_error(res)) return res;
        pass->drawn_count += SPRITE_U32_ONE;
    }
    size_t upload_bytes = (size_t)pass->drawn_count * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    res = rhi_device_update_buffer(pass->device, pass->vertex_buffer, SPRITE_BATCH_OFFSET_ZERO, pass->vertex_staging, upload_bytes);
    if (engine_result_is_error(res)) {
        return res;
    }
    RhiRenderPassDesc pass_desc = {
        .color_attachments = { { .texture = pass->color_target, .load_op = RHI_LOAD_OP_CLEAR, .store_op = RHI_STORE_OP_STORE } },
        .color_attachment_count = SPRITE_U32_ONE
    };
    res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) {
        return res;
    }
    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline)) &&
        engine_result_is_ok(rhi_cmd_bind_vertex_buffer(ctx->cmd_list, SPRITE_BATCH_VBO_BIND_ZERO, pass->vertex_buffer, (size_t)SPRITE_BATCH_OFFSET_ZERO)) &&
        engine_result_is_ok(rhi_cmd_bind_index_buffer(ctx->cmd_list, pass->index_buffer, (size_t)SPRITE_BATCH_OFFSET_ZERO, RHI_INDEX_16BIT)) &&
        engine_result_is_ok(rhi_cmd_bind_sampler(ctx->cmd_list, SPRITE_BATCH_SAMPLER_BIND_ZERO, pass->sampler))) {
        res = sprite_batch_dispatch_runs(pass, ctx, count);
    }
    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

uint32_t sprite_batch_pass_get_draw_call_count(const SpriteBatchPass *pass)
{
    return pass != NULL ? pass->draw_call_count : SPRITE_U32_ZERO;
}

uint32_t sprite_batch_pass_get_culled_count(const SpriteBatchPass *pass)
{
    return pass != NULL ? pass->culled_count : SPRITE_U32_ZERO;
}

uint32_t sprite_batch_pass_get_drawn_count(const SpriteBatchPass *pass)
{
    return pass != NULL ? pass->drawn_count : SPRITE_U32_ZERO;
}
