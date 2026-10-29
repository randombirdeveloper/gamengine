#include "renderer/passes_2d/tilemap_component.h"
#include <string.h>

ENGINE_NODISCARD EngineResult tilemap_component_init(
    TilemapComponent *comp,
    Allocator *allocator,
    uint32_t map_w,
    uint32_t map_h,
    float tile_w,
    float tile_h,
    uint32_t chunk_size,
    uint32_t layers)
{
    if (comp == NULL || allocator == NULL || map_w == SPRITE_U32_ZERO ||
        map_h == SPRITE_U32_ZERO || tile_w <= SPRITE_FLOAT_ZERO ||
        tile_h <= SPRITE_FLOAT_ZERO || chunk_size == SPRITE_U32_ZERO ||
        layers == SPRITE_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)SPRITE_U32_ZERO, sizeof(TilemapComponent));
    comp->allocator = allocator;
    comp->texture = RHI_TEXTURE_HANDLE_INVALID;
    comp->map_width = map_w;
    comp->map_height = map_h;
    comp->tile_width = tile_w;
    comp->tile_height = tile_h;
    comp->chunk_size = chunk_size;
    comp->layer_count = layers;
    comp->render_layer = SPRITE_DEFAULT_LAYER;
    comp->visible = true;

    uint32_t cx = (map_w + chunk_size - SPRITE_U32_ONE) / chunk_size;
    uint32_t cy = (map_h + chunk_size - SPRITE_U32_ONE) / chunk_size;
    comp->chunks_x = cx;
    comp->chunks_y = cy;
    comp->chunk_count = cx * cy;

    size_t total_tiles = (size_t)map_w * (size_t)map_h * (size_t)layers;
    size_t tile_bytes = total_tiles * sizeof(uint32_t);
    EngineResult res = allocator_alloc(allocator, tile_bytes, TILEMAP_TILE_ALIGN, (void **)&comp->tiles);
    if (engine_result_is_error(res)) {
        return res;
    }
    memset(comp->tiles, (int)SPRITE_U32_ZERO, tile_bytes);

    size_t dirty_bytes = (size_t)comp->chunk_count * sizeof(bool);
    res = allocator_alloc(allocator, dirty_bytes, TILEMAP_CHUNK_ALIGN, (void **)&comp->dirty_chunks);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, comp->tiles, tile_bytes));
        return res;
    }
    for (uint32_t i = SPRITE_U32_ZERO; i < comp->chunk_count; ++i) {
        comp->dirty_chunks[i] = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult tilemap_component_cleanup(TilemapComponent *comp)
{
    if (comp == NULL || comp->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t total_tiles = (size_t)comp->map_width * (size_t)comp->map_height * (size_t)comp->layer_count;
    size_t tile_bytes = total_tiles * sizeof(uint32_t);
    size_t dirty_bytes = (size_t)comp->chunk_count * sizeof(bool);

    if (comp->tiles != NULL) {
        engine_result_ignore(allocator_free(comp->allocator, comp->tiles, tile_bytes));
    }
    if (comp->dirty_chunks != NULL) {
        engine_result_ignore(allocator_free(comp->allocator, comp->dirty_chunks, dirty_bytes));
    }
    memset(comp, (int)SPRITE_U32_ZERO, sizeof(TilemapComponent));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_component_set_tile(
    TilemapComponent *comp,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t tile_id)
{
    if (comp == NULL || comp->tiles == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (layer >= comp->layer_count || x >= comp->map_width || y >= comp->map_height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = ((size_t)layer * (size_t)comp->map_width * (size_t)comp->map_height) +
                 ((size_t)y * (size_t)comp->map_width) + (size_t)x;
    comp->tiles[idx] = tile_id;

    uint32_t chunk_x = x / comp->chunk_size;
    uint32_t chunk_y = y / comp->chunk_size;
    uint32_t chunk_idx = chunk_y * comp->chunks_x + chunk_x;
    if (chunk_idx < comp->chunk_count) {
        comp->dirty_chunks[chunk_idx] = true;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_component_get_tile(
    const TilemapComponent *comp,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t *out_tile_id)
{
    if (comp == NULL || comp->tiles == NULL || out_tile_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (layer >= comp->layer_count || x >= comp->map_width || y >= comp->map_height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = ((size_t)layer * (size_t)comp->map_width * (size_t)comp->map_height) +
                 ((size_t)y * (size_t)comp->map_width) + (size_t)x;
    *out_tile_id = comp->tiles[idx];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_component_get_chunk_bounds(
    const TilemapComponent *comp,
    const Transform3D *transform,
    uint32_t chunk_x,
    uint32_t chunk_y,
    AABB3 *out_bounds)
{
    if (comp == NULL || transform == NULL || out_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (chunk_x >= comp->chunks_x || chunk_y >= comp->chunks_y) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float min_x = (float)(chunk_x * comp->chunk_size) * comp->tile_width;
    float min_y = (float)(chunk_y * comp->chunk_size) * comp->tile_height;
    float max_x = min_x + ((float)comp->chunk_size * comp->tile_width);
    float max_y = min_y + ((float)comp->chunk_size * comp->tile_height);

    Vec3 c0 = vec3_create(min_x, min_y, SPRITE_FLOAT_ZERO);
    Vec3 c1 = vec3_create(max_x, min_y, SPRITE_FLOAT_ZERO);
    Vec3 c2 = vec3_create(max_x, max_y, SPRITE_FLOAT_ZERO);
    Vec3 c3 = vec3_create(min_x, max_y, SPRITE_FLOAT_ZERO);

    Vec3 p0 = transform3d_transform_point(transform, c0);
    Vec3 p1 = transform3d_transform_point(transform, c1);
    Vec3 p2 = transform3d_transform_point(transform, c2);
    Vec3 p3 = transform3d_transform_point(transform, c3);

    AABB3 box = aabb3_create(p0, p0);
    box = aabb3_expand_point(box, p1);
    box = aabb3_expand_point(box, p2);
    box = aabb3_expand_point(box, p3);

    *out_bounds = box;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_component_is_chunk_dirty(
    const TilemapComponent *comp,
    uint32_t chunk_idx,
    bool *out_dirty)
{
    if (comp == NULL || comp->dirty_chunks == NULL || out_dirty == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (chunk_idx >= comp->chunk_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_dirty = comp->dirty_chunks[chunk_idx];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult tilemap_component_clear_chunk_dirty(
    TilemapComponent *comp,
    uint32_t chunk_idx)
{
    if (comp == NULL || comp->dirty_chunks == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (chunk_idx >= comp->chunk_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->dirty_chunks[chunk_idx] = false;
    return ENGINE_RESULT_OK;
}
