#include "assets/loader_texture.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_texture_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_TEXTURE;
    out_vtable->load_from_bytes = loader_texture_load;
    out_vtable->unload_resource = loader_texture_unload;
    out_vtable->can_hot_reload = loader_texture_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t loader_texture_read_u32(const uint8_t *p)
{
    return (uint32_t)p[TEXTURE_INDEX_ZERO] |
           ((uint32_t)p[TEXTURE_INDEX_ZERO + TEXTURE_BYTE_OFFSET_1] << TEXTURE_SHIFT_8) |
           ((uint32_t)p[TEXTURE_INDEX_ZERO + TEXTURE_BYTE_OFFSET_2] << TEXTURE_SHIFT_16) |
           ((uint32_t)p[TEXTURE_INDEX_ZERO + TEXTURE_BYTE_OFFSET_3] << TEXTURE_SHIFT_24);
}

ENGINE_NODISCARD EngineResult loader_texture_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < TEXTURE_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = loader_texture_read_u32(&bytes[TEXTURE_OFFSET_MAGIC]);
    if (magic != TEXTURE_HEADER_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t width = loader_texture_read_u32(&bytes[TEXTURE_OFFSET_WIDTH]);
    uint32_t height = loader_texture_read_u32(&bytes[TEXTURE_OFFSET_HEIGHT]);
    uint32_t channels = loader_texture_read_u32(&bytes[TEXTURE_OFFSET_CHANNELS]);

    if (width < TEXTURE_MIN_DIMENSION || width > TEXTURE_MAX_DIMENSION ||
        height < TEXTURE_MIN_DIMENSION || height > TEXTURE_MAX_DIMENSION ||
        channels < TEXTURE_MIN_DIMENSION || channels > TEXTURE_MAX_CHANNELS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if ((size_t)width > (SIZE_MAX / (size_t)height)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    size_t pixel_count = (size_t)width * (size_t)height;
    if (pixel_count > (SIZE_MAX / (size_t)channels)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    size_t pixel_bytes = pixel_count * (size_t)channels;

    if (byte_count < TEXTURE_HEADER_SIZE + pixel_bytes) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    size_t header_struct_size = sizeof(AssetTexture);
    if (pixel_bytes > (SIZE_MAX - header_struct_size)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    size_t total_alloc = header_struct_size + pixel_bytes;

    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, TEXTURE_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetTexture *tex = (AssetTexture *)mem;
    tex->width = width;
    tex->height = height;
    tex->channels = channels;
    tex->format = TEXTURE_FORMAT_RGBA8;
    tex->pixel_bytes = pixel_bytes;
    tex->pixels = (uint8_t *)(tex + TEXTURE_SIZE_ONE);

    memcpy(tex->pixels, &bytes[TEXTURE_HEADER_SIZE], pixel_bytes);

    *out_asset_data = tex;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_texture_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    AssetTexture *tex = (AssetTexture *)asset_data;
    size_t total_alloc = sizeof(AssetTexture) + tex->pixel_bytes;
    return allocator_free(allocator, asset_data, total_alloc);
}

bool loader_texture_can_hot_reload(void)
{
    return true;
}
