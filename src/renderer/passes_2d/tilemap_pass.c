#include "renderer/passes_2d/tilemap_pass.h"
#include <string.h>
#include "renderer/core/render_queue.h"

static EngineResult tilemap_pass_build_indices(
    Allocator *allocator,
    RhiDevice *device,
    uint32_t max_quads,
    RhiBufferHandle *out_handle)
{
    size_t index_count = (size_t)max_quads * (size_t)SPRITE_INDICES_PER_QUAD;
    size_t total_bytes = index_count * sizeof(uint16_t);
    void *mem = NULL;
    EngineResult res = allocator_alloc(allocator, total_bytes, SPRITE_ALIGN_INDEX, &mem);
    if (engine_result_is_error(res)) {
        return res;
    }
    uint16_t *indices = (uint16_t *)mem;
    for (uint32_t i = SPRITE_U32_ZERO; i < max_quads; ++i) {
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
        res = rhi_device_update_buffer(device, *out_handle, SPRITE_BATCH_OFFSET_ZERO, mem, total_bytes);
    }
    engine_result_ignore(allocator_free(allocator, mem, total_bytes));
    return res;
}

ENGINE_NODISCARD EngineResult tilemap_pass_init(
    TilemapPass *pass,
    Allocator *allocator,
    RhiDevice *device,
    const TilemapPassDesc *desc)
{
    if (pass == NULL || allocator == NULL || device == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(pass, (int)SPRITE_U32_ZERO, sizeof(TilemapPass));
    uint32_t max_c = desc->max_visible_chunks > SPRITE_U32_ZERO ? desc->max_visible_chunks : TILEMAP_MAX_CHUNKS;
    pass->allocator = allocator;
    pass->device = device;
    pass->pipeline = desc->pipeline;
    pass->sampler = desc->sampler;
    pass->color_target = desc->color_target;
    pass->max_chunks = max_c;

    uint32_t max_quads = max_c * TILEMAP_DEFAULT_CHUNK_SIZE * TILEMAP_DEFAULT_CHUNK_SIZE;
    size_t vb_bytes = (size_t)max_quads * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    EngineResult res = allocator_alloc(allocator, vb_bytes, SPRITE_ALIGN_VERTEX, (void **)&pass->vertex_staging);
    if (engine_result_is_error(res)) {
        return res;
    }
    RhiBufferDesc vb_desc = { .size_bytes = vb_bytes, .usage_flags = RHI_BUFFER_USAGE_VERTEX };
    res = rhi_device_create_buffer(device, &vb_desc, &pass->vertex_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        return res;
    }
    res = tilemap_pass_build_indices(allocator, device, max_quads, &pass->index_buffer);
    if (engine_result_is_error(res)) {
        engine_result_ignore(rhi_device_destroy_buffer(device, pass->vertex_buffer));
        engine_result_ignore(allocator_free(allocator, pass->vertex_staging, vb_bytes));
        return res;
    }
    pass->vtable.prepare = tilemap_pass_prepare;
    pass->vtable.execute = tilemap_pass_execute;
    return ENGINE_RESULT_OK;
}

EngineResult tilemap_pass_cleanup(TilemapPass *pass)
{
    if (pass == NULL || pass->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t max_quads = pass->max_chunks * TILEMAP_DEFAULT_CHUNK_SIZE * TILEMAP_DEFAULT_CHUNK_SIZE;
    size_t vb_bytes = (size_t)max_quads * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    if (pass->device != NULL) {
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->vertex_buffer));
        engine_result_ignore(rhi_device_destroy_buffer(pass->device, pass->index_buffer));
    }
    if (pass->vertex_staging != NULL) {
        engine_result_ignore(allocator_free(pass->allocator, pass->vertex_staging, vb_bytes));
    }
    memset(pass, (int)SPRITE_U32_ZERO, sizeof(TilemapPass));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_pass_clear(TilemapPass *pass)
{
    if (pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->active_map = NULL;
    pass->visible_chunks = SPRITE_U32_ZERO;
    pass->culled_chunks = SPRITE_U32_ZERO;
    pass->draw_call_count = SPRITE_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_pass_submit(
    TilemapPass *pass,
    const TilemapComponent *comp,
    const Transform3D *transform)
{
    if (pass == NULL || comp == NULL || transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pass->active_map = comp;
    pass->active_transform = *transform;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_pass_get_vtable(
    TilemapPass *pass,
    const RenderPassVTable **out_vtable)
{
    if (pass == NULL || out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_vtable = &pass->vtable;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_pass_prepare(
    void *self,
    RenderGraphContext *ctx)
{
    TilemapPass *pass = (TilemapPass *)self;
    if (pass == NULL || ctx == NULL || ctx->camera == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->active_map == NULL || !pass->active_map->visible) {
        return ENGINE_RESULT_OK;
    }
    const TilemapComponent *comp = pass->active_map;
    pass->visible_chunks = SPRITE_U32_ZERO;
    pass->culled_chunks = SPRITE_U32_ZERO;

    for (uint32_t cy = SPRITE_U32_ZERO; cy < comp->chunks_y; ++cy) {
        for (uint32_t cx = SPRITE_U32_ZERO; cx < comp->chunks_x; ++cx) {
            uint32_t chunk_idx = cy * comp->chunks_x + cx;
            AABB3 bounds = {0};
            EngineResult res = tilemap_component_get_chunk_bounds(comp, &pass->active_transform, cx, cy, &bounds);
            if (engine_result_is_error(res)) return res;
            if (!frustum_contains_aabb(&ctx->camera->frustum, bounds)) {
                pass->culled_chunks += SPRITE_U32_ONE;
                continue;
            }
            pass->visible_chunks += SPRITE_U32_ONE;
            uint16_t depth = (uint16_t)(pass->active_transform.position.z + (float)SPRITE_DEPTH_HALF_U16);
            RenderDrawCommand cmd = {
                .sort_key = render_key_build(comp->render_layer, (uint8_t)RENDER_TRANSLUCENCY_OPAQUE, depth, comp->texture.slot_index, (uint16_t)chunk_idx),
                .material_id = comp->texture.slot_index,
                .user_data = (void *)(uintptr_t)chunk_idx
            };
            res = render_queue_push(ctx->queue, &cmd);
            if (engine_result_is_error(res)) return res;
        }
    }
    return ENGINE_RESULT_OK;
}

static uint32_t tilemap_emit_chunk_quads(
    TilemapPass *pass,
    TilemapComponent *comp,
    uint32_t cx,
    uint32_t cy,
    uint32_t quad_offset)
{
    uint32_t emitted = SPRITE_U32_ZERO;
    uint32_t max_quads = pass->max_chunks * TILEMAP_DEFAULT_CHUNK_SIZE * TILEMAP_DEFAULT_CHUNK_SIZE;
    Vec4 tint = vec4_create(SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE);

    for (uint32_t ly = SPRITE_U32_ZERO; ly < comp->layer_count; ++ly) {
        for (uint32_t ty = SPRITE_U32_ZERO; ty < comp->chunk_size; ++ty) {
            uint32_t gy = cy * comp->chunk_size + ty;
            if (gy >= comp->map_height) break;
            for (uint32_t tx = SPRITE_U32_ZERO; tx < comp->chunk_size; ++tx) {
                uint32_t gx = cx * comp->chunk_size + tx;
                if (gx >= comp->map_width) break;
                if (quad_offset + emitted >= max_quads) return emitted;
                uint32_t tile_id = SPRITE_U32_ZERO;
                engine_result_ignore(tilemap_component_get_tile(comp, ly, gx, gy, &tile_id));
                if (tile_id == TILEMAP_EMPTY_TILE) continue;

                float min_x = (float)gx * comp->tile_width;
                float min_y = (float)gy * comp->tile_height;
                float max_x = min_x + comp->tile_width;
                float max_y = min_y + comp->tile_height;

                SpriteVertex2D *dst = &pass->vertex_staging[(quad_offset + emitted) * SPRITE_VERTICES_PER_QUAD];
                dst[SPRITE_CORNER_0] = (SpriteVertex2D){ transform3d_transform_point(&pass->active_transform, vec3_create(min_x, min_y, SPRITE_FLOAT_ZERO)), vec2_create(SPRITE_FLOAT_ZERO, SPRITE_FLOAT_ZERO), tint };
                dst[SPRITE_CORNER_1] = (SpriteVertex2D){ transform3d_transform_point(&pass->active_transform, vec3_create(max_x, min_y, SPRITE_FLOAT_ZERO)), vec2_create(SPRITE_FLOAT_ONE, SPRITE_FLOAT_ZERO), tint };
                dst[SPRITE_CORNER_2] = (SpriteVertex2D){ transform3d_transform_point(&pass->active_transform, vec3_create(max_x, max_y, SPRITE_FLOAT_ZERO)), vec2_create(SPRITE_FLOAT_ONE, SPRITE_FLOAT_ONE), tint };
                dst[SPRITE_CORNER_3] = (SpriteVertex2D){ transform3d_transform_point(&pass->active_transform, vec3_create(min_x, max_y, SPRITE_FLOAT_ZERO)), vec2_create(SPRITE_FLOAT_ZERO, SPRITE_FLOAT_ONE), tint };
                emitted += SPRITE_U32_ONE;
            }
        }
    }
    return emitted;
}

ENGINE_NODISCARD EngineResult tilemap_pass_execute(
    void *self,
    RenderGraphContext *ctx)
{
    TilemapPass *pass = (TilemapPass *)self;
    if (pass == NULL || ctx == NULL || ctx->cmd_list == NULL || ctx->queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pass->active_map == NULL || pass->visible_chunks == SPRITE_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    TilemapComponent *comp = (TilemapComponent *)pass->active_map;
    EngineResult res = render_queue_sort(ctx->queue);
    if (engine_result_is_error(res)) return res;

    size_t count = render_queue_count(ctx->queue);
    uint32_t total_quads = SPRITE_U32_ZERO;
    pass->draw_call_count = SPRITE_U32_ZERO;

    for (size_t i = SPRITE_U32_ZERO; i < count; ++i) {
        RenderDrawCommand cmd = {0};
        res = render_queue_get(ctx->queue, i, &cmd);
        if (engine_result_is_error(res)) return res;
        uint32_t chunk_idx = (uint32_t)(uintptr_t)cmd.user_data;
        if (chunk_idx >= comp->chunks_x * comp->chunks_y) {
            continue;
        }
        bool dirty = false;
        engine_result_ignore(tilemap_component_is_chunk_dirty(comp, chunk_idx, &dirty));
        if (dirty) {
            pass->total_rebuild_count += SPRITE_U32_ONE;
            engine_result_ignore(tilemap_component_clear_chunk_dirty(comp, chunk_idx));
        }
        uint32_t cx = chunk_idx % comp->chunks_x;
        uint32_t cy = chunk_idx / comp->chunks_x;
        total_quads += tilemap_emit_chunk_quads(pass, comp, cx, cy, total_quads);
    }
    if (total_quads == SPRITE_U32_ZERO) return ENGINE_RESULT_OK;
    size_t upload_bytes = (size_t)total_quads * (size_t)SPRITE_VERTICES_PER_QUAD * sizeof(SpriteVertex2D);
    res = rhi_device_update_buffer(pass->device, pass->vertex_buffer, SPRITE_BATCH_OFFSET_ZERO, pass->vertex_staging, upload_bytes);
    if (engine_result_is_error(res)) return res;

    RhiRenderPassDesc pass_desc = {
        .color_attachments = { { .texture = pass->color_target, .load_op = RHI_LOAD_OP_CLEAR, .store_op = RHI_STORE_OP_STORE } },
        .color_attachment_count = SPRITE_U32_ONE
    };
    res = rhi_cmd_begin_render_pass(ctx->cmd_list, &pass_desc);
    if (engine_result_is_error(res)) return res;

    if (engine_result_is_ok(rhi_cmd_bind_pipeline(ctx->cmd_list, pass->pipeline)) &&
        engine_result_is_ok(rhi_cmd_bind_vertex_buffer(ctx->cmd_list, SPRITE_BATCH_VBO_BIND_ZERO, pass->vertex_buffer, (size_t)SPRITE_BATCH_OFFSET_ZERO)) &&
        engine_result_is_ok(rhi_cmd_bind_index_buffer(ctx->cmd_list, pass->index_buffer, (size_t)SPRITE_BATCH_OFFSET_ZERO, RHI_INDEX_16BIT)) &&
        engine_result_is_ok(rhi_cmd_bind_sampler(ctx->cmd_list, SPRITE_BATCH_SAMPLER_BIND_ZERO, pass->sampler)) &&
        engine_result_is_ok(rhi_cmd_bind_texture(ctx->cmd_list, SPRITE_BATCH_TEX_BIND_ZERO, comp->texture))) {
        res = rhi_cmd_draw_indexed(ctx->cmd_list, total_quads * SPRITE_INDICES_PER_QUAD, SPRITE_BATCH_INSTANCE_ONE, SPRITE_BATCH_OFFSET_ZERO, SPRITE_BATCH_INT32_ZERO, SPRITE_U32_ZERO);
        if (engine_result_is_ok(res)) {
            pass->draw_call_count += SPRITE_U32_ONE;
        }
    }
    EngineResult end_res = rhi_cmd_end_render_pass(ctx->cmd_list);
    return engine_result_is_error(res) ? res : end_res;
}

uint32_t tilemap_pass_get_draw_call_count(const TilemapPass *pass)
{
    return pass != NULL ? pass->draw_call_count : SPRITE_U32_ZERO;
}

uint32_t tilemap_pass_get_culled_chunks(const TilemapPass *pass)
{
    return pass != NULL ? pass->culled_chunks : SPRITE_U32_ZERO;
}

uint32_t tilemap_pass_get_visible_chunks(const TilemapPass *pass)
{
    return pass != NULL ? pass->visible_chunks : SPRITE_U32_ZERO;
}

uint32_t tilemap_pass_get_rebuild_count(const TilemapPass *pass)
{
    return pass != NULL ? pass->total_rebuild_count : SPRITE_U32_ZERO;
}
