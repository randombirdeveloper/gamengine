#include "assets/loader_tilemap.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult loader_tilemap_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_TILEMAP;
    out_vtable->load_from_bytes = loader_tilemap_load;
    out_vtable->unload_resource = loader_tilemap_unload;
    out_vtable->can_hot_reload = loader_tilemap_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t loader_tilemap_read_u32(const uint8_t *p)
{
    return (uint32_t)p[TILEMAP_INDEX_ZERO] |
           ((uint32_t)p[TILEMAP_INDEX_ZERO + TILEMAP_BYTE_OFFSET_1] << TILEMAP_SHIFT_8) |
           ((uint32_t)p[TILEMAP_INDEX_ZERO + TILEMAP_BYTE_OFFSET_2] << TILEMAP_SHIFT_16) |
           ((uint32_t)p[TILEMAP_INDEX_ZERO + TILEMAP_BYTE_OFFSET_3] << TILEMAP_SHIFT_24);
}

static float loader_tilemap_read_f32(const uint8_t *p)
{
    uint32_t u = loader_tilemap_read_u32(p);
    float f = TILEMAP_FLOAT_ZERO;
    memcpy(&f, &u, sizeof(float));
    return f;
}

ENGINE_NODISCARD EngineResult loader_tilemap_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < TILEMAP_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = loader_tilemap_read_u32(&bytes[TILEMAP_OFFSET_MAGIC]);
    if (magic != TILEMAP_HEADER_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t map_w = loader_tilemap_read_u32(&bytes[TILEMAP_OFFSET_WIDTH]);
    uint32_t map_h = loader_tilemap_read_u32(&bytes[TILEMAP_OFFSET_HEIGHT]);
    float tile_w = loader_tilemap_read_f32(&bytes[TILEMAP_OFFSET_TILE_W]);
    float tile_h = loader_tilemap_read_f32(&bytes[TILEMAP_OFFSET_TILE_H]);
    uint32_t layers = loader_tilemap_read_u32(&bytes[TILEMAP_OFFSET_LAYERS]);
    uint32_t name_len = loader_tilemap_read_u32(&bytes[TILEMAP_OFFSET_NAME_LEN]);

    if (map_w > TILEMAP_MAX_DIMENSION || map_h > TILEMAP_MAX_DIMENSION ||
        layers > TILEMAP_MAX_LAYERS || name_len >= ASSET_MAX_NAME_BYTES ||
        tile_w <= TILEMAP_FLOAT_ZERO || tile_h <= TILEMAP_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t total_tiles = (size_t)map_w * (size_t)map_h * (size_t)layers;
    size_t tiles_bytes = total_tiles * sizeof(uint32_t);
    size_t expected_size = TILEMAP_HEADER_SIZE + tiles_bytes;
    if (byte_count < expected_size) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    size_t total_alloc = sizeof(AssetTilemap) + tiles_bytes;
    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, TILEMAP_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetTilemap *map = (AssetTilemap *)mem;
    map->map_width = map_w;
    map->map_height = map_h;
    map->tile_width = tile_w;
    map->tile_height = tile_h;
    map->layer_count = layers;

    memcpy(map->tileset_name, &bytes[TILEMAP_OFFSET_TILESET_NAME], (size_t)name_len);
    map->tileset_name[name_len] = ASSET_CHAR_NULL_TERMINATOR;
    map->tileset_name_hash = hash_fnv1a64_string_view(string_view_from_parts(map->tileset_name, (size_t)name_len));

    if (total_tiles > TILEMAP_SIZE_ZERO) {
        map->tile_data = (uint32_t *)((uint8_t *)mem + sizeof(AssetTilemap));
        memcpy(map->tile_data, &bytes[TILEMAP_HEADER_SIZE], tiles_bytes);
    } else {
        map->tile_data = NULL;
    }

    *out_asset_data = map;
    return ENGINE_RESULT_OK;
}

EngineResult loader_tilemap_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetTilemap *map = (AssetTilemap *)asset_data;
    size_t total_tiles = (size_t)map->map_width * (size_t)map->map_height * (size_t)map->layer_count;
    size_t total_alloc = sizeof(AssetTilemap) + (total_tiles * sizeof(uint32_t));
    return allocator_free(allocator, asset_data, total_alloc);
}

bool loader_tilemap_can_hot_reload(void)
{
    return true;
}

ENGINE_NODISCARD EngineResult loader_tilemap_get_tile(
    const AssetTilemap *map,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t *out_tile_id)
{
    if (map == NULL || out_tile_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (layer >= map->layer_count || x >= map->map_width || y >= map->map_height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t idx = ((size_t)layer * (size_t)map->map_width * (size_t)map->map_height) +
                 ((size_t)y * (size_t)map->map_width) + (size_t)x;
    *out_tile_id = map->tile_data[idx];
    return ENGINE_RESULT_OK;
}
