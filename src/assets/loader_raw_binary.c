#include "assets/loader_raw_binary.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_raw_binary_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_RAW_BINARY;
    out_vtable->load_from_bytes = loader_raw_binary_load;
    out_vtable->unload_resource = loader_raw_binary_unload;
    out_vtable->can_hot_reload = loader_raw_binary_can_hot_reload;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_raw_binary_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count > ASSET_COUNT_ZERO && bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t header_size = sizeof(AssetRawBinary);
    if (byte_count > (SIZE_MAX - header_size)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    size_t total_size = header_size + byte_count;
    void *mem = NULL;
    EngineResult res = allocator_alloc(allocator, total_size, ASSET_ALIGN_RAW, &mem);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    AssetRawBinary *raw = (AssetRawBinary *)mem;
    raw->byte_count = byte_count;
    if (byte_count > ASSET_COUNT_ZERO) {
        raw->bytes = (uint8_t *)(raw + ASSET_INDEX_STEP);
        memcpy(raw->bytes, bytes, byte_count);
    } else {
        raw->bytes = NULL;
    }
    *out_asset_data = raw;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_raw_binary_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetRawBinary *raw = (AssetRawBinary *)asset_data;
    size_t total_size = sizeof(AssetRawBinary) + raw->byte_count;
    engine_result_ignore(allocator_free(allocator, raw, total_size));
    return ENGINE_RESULT_OK;
}

bool loader_raw_binary_can_hot_reload(void)
{
    return true;
}
