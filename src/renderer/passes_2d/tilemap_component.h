#ifndef RENDERER_PASSES_2D_TILEMAP_COMPONENT_H
#define RENDERER_PASSES_2D_TILEMAP_COMPONENT_H

#include "core/compiler_attributes.h"
#include "math/transform3d.h"
#include "memory/allocator.h"
#include "renderer/passes_2d/passes_2d_defs.h"

typedef struct TilemapComponent {
    Allocator *allocator;
    RhiTextureHandle texture;
    uint32_t map_width;
    uint32_t map_height;
    float tile_width;
    float tile_height;
    uint32_t chunk_size;
    uint32_t chunks_x;
    uint32_t chunks_y;
    uint32_t chunk_count;
    uint32_t layer_count;
    uint8_t render_layer;
    bool visible;
    uint32_t *tiles;
    bool *dirty_chunks;
} TilemapComponent;

ENGINE_NODISCARD EngineResult tilemap_component_init(
    TilemapComponent *comp,
    Allocator *allocator,
    uint32_t map_w,
    uint32_t map_h,
    float tile_w,
    float tile_h,
    uint32_t chunk_size,
    uint32_t layers);

EngineResult tilemap_component_cleanup(TilemapComponent *comp);

ENGINE_NODISCARD EngineResult tilemap_component_set_tile(
    TilemapComponent *comp,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t tile_id);

ENGINE_NODISCARD EngineResult tilemap_component_get_tile(
    const TilemapComponent *comp,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t *out_tile_id);

ENGINE_NODISCARD EngineResult tilemap_component_get_chunk_bounds(
    const TilemapComponent *comp,
    const Transform3D *transform,
    uint32_t chunk_x,
    uint32_t chunk_y,
    AABB3 *out_bounds);

ENGINE_NODISCARD EngineResult tilemap_component_is_chunk_dirty(
    const TilemapComponent *comp,
    uint32_t chunk_idx,
    bool *out_dirty);

ENGINE_NODISCARD EngineResult tilemap_component_clear_chunk_dirty(
    TilemapComponent *comp,
    uint32_t chunk_idx);

#endif
