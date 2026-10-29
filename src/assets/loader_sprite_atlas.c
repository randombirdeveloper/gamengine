#include "assets/loader_sprite_atlas.h"
#include <string.h>
#include "core/hash_fnv1a.h"

ENGINE_NODISCARD EngineResult loader_sprite_atlas_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_SPRITE_ATLAS;
    out_vtable->load_from_bytes = loader_sprite_atlas_load;
    out_vtable->unload_resource = loader_sprite_atlas_unload;
    out_vtable->can_hot_reload = loader_sprite_atlas_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t loader_sprite_read_u32(const uint8_t *p)
{
    return (uint32_t)p[SPRITE_ATLAS_INDEX_ZERO] |
           ((uint32_t)p[SPRITE_ATLAS_INDEX_ZERO + SPRITE_ATLAS_BYTE_OFFSET_1] << SPRITE_ATLAS_SHIFT_8) |
           ((uint32_t)p[SPRITE_ATLAS_INDEX_ZERO + SPRITE_ATLAS_BYTE_OFFSET_2] << SPRITE_ATLAS_SHIFT_16) |
           ((uint32_t)p[SPRITE_ATLAS_INDEX_ZERO + SPRITE_ATLAS_BYTE_OFFSET_3] << SPRITE_ATLAS_SHIFT_24);
}

ENGINE_NODISCARD EngineResult loader_sprite_atlas_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < SPRITE_ATLAS_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = loader_sprite_read_u32(&bytes[SPRITE_ATLAS_OFFSET_MAGIC]);
    if (magic != SPRITE_ATLAS_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t width = loader_sprite_read_u32(&bytes[SPRITE_ATLAS_OFFSET_WIDTH]);
    uint32_t height = loader_sprite_read_u32(&bytes[SPRITE_ATLAS_OFFSET_HEIGHT]);
    uint32_t name_len = loader_sprite_read_u32(&bytes[SPRITE_ATLAS_OFFSET_NAME_LEN]);
    uint32_t region_count = loader_sprite_read_u32(&bytes[SPRITE_ATLAS_OFFSET_COUNT]);

    if (width > SPRITE_ATLAS_MAX_DIMENSION || height > SPRITE_ATLAS_MAX_DIMENSION ||
        region_count > SPRITE_ATLAS_MAX_REGIONS || name_len >= ASSET_MAX_NAME_BYTES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t regions_bytes = (size_t)region_count * sizeof(SpriteAtlasRegion);
    size_t expected_size = SPRITE_ATLAS_HEADER_SIZE + regions_bytes;
    if (byte_count < expected_size) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    size_t total_alloc = sizeof(AssetSpriteAtlas) + regions_bytes;
    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, SPRITE_ATLAS_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetSpriteAtlas *atlas = (AssetSpriteAtlas *)mem;
    atlas->atlas_width = width;
    atlas->atlas_height = height;
    atlas->region_count = region_count;

    memcpy(atlas->texture_name, &bytes[SPRITE_ATLAS_OFFSET_TEXTURE_NAME], (size_t)name_len);
    atlas->texture_name[name_len] = ASSET_CHAR_NULL_TERMINATOR;
    atlas->texture_name_hash = hash_fnv1a64_string_view(string_view_from_parts(atlas->texture_name, (size_t)name_len));

    if (region_count > SPRITE_ATLAS_SIZE_ZERO) {
        atlas->regions = (SpriteAtlasRegion *)((uint8_t *)mem + sizeof(AssetSpriteAtlas));
        memcpy(atlas->regions, &bytes[SPRITE_ATLAS_HEADER_SIZE], regions_bytes);
    } else {
        atlas->regions = NULL;
    }

    *out_asset_data = atlas;
    return ENGINE_RESULT_OK;
}

EngineResult loader_sprite_atlas_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetSpriteAtlas *atlas = (AssetSpriteAtlas *)asset_data;
    size_t total_alloc = sizeof(AssetSpriteAtlas) + ((size_t)atlas->region_count * sizeof(SpriteAtlasRegion));
    return allocator_free(allocator, asset_data, total_alloc);
}

bool loader_sprite_atlas_can_hot_reload(void)
{
    return true;
}

ENGINE_NODISCARD EngineResult loader_sprite_atlas_find_region(
    const AssetSpriteAtlas *atlas,
    StringView name,
    const SpriteAtlasRegion **out_region)
{
    if (atlas == NULL || string_view_is_empty(name) || out_region == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint64_t hash = hash_fnv1a64_string_view(name);
    return loader_sprite_atlas_find_region_by_hash(atlas, hash, out_region);
}

ENGINE_NODISCARD EngineResult loader_sprite_atlas_find_region_by_hash(
    const AssetSpriteAtlas *atlas,
    uint64_t name_hash,
    const SpriteAtlasRegion **out_region)
{
    if (atlas == NULL || out_region == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = SPRITE_ATLAS_INDEX_ZERO; i < atlas->region_count; ++i) {
        if (atlas->regions[i].name_hash == name_hash) {
            *out_region = &atlas->regions[i];
            return ENGINE_RESULT_OK;
        }
    }
    *out_region = NULL;
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
