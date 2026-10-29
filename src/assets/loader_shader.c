#include "assets/loader_shader.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_shader_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_SHADER;
    out_vtable->load_from_bytes = loader_shader_load;
    out_vtable->unload_resource = loader_shader_unload;
    out_vtable->can_hot_reload = loader_shader_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static uint32_t loader_shader_read_u32(const uint8_t *p)
{
    return (uint32_t)p[SHADER_INDEX_ZERO] |
           ((uint32_t)p[SHADER_INDEX_ZERO + SHADER_BYTE_OFFSET_1] << SHADER_SHIFT_8) |
           ((uint32_t)p[SHADER_INDEX_ZERO + SHADER_BYTE_OFFSET_2] << SHADER_SHIFT_16) |
           ((uint32_t)p[SHADER_INDEX_ZERO + SHADER_BYTE_OFFSET_3] << SHADER_SHIFT_24);
}

ENGINE_NODISCARD EngineResult loader_shader_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < SHADER_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t magic = loader_shader_read_u32(&bytes[SHADER_OFFSET_MAGIC]);
    if (magic != SHADER_HEADER_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    uint32_t stage = loader_shader_read_u32(&bytes[SHADER_OFFSET_STAGE]);
    uint32_t format = loader_shader_read_u32(&bytes[SHADER_OFFSET_FORMAT]);

    size_t bytecode_size = byte_count - SHADER_HEADER_SIZE;
    size_t header_struct_size = sizeof(AssetShader);
    if (bytecode_size > (SIZE_MAX - header_struct_size)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    size_t total_alloc = header_struct_size + bytecode_size;

    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, SHADER_ALIGN_DEFAULT, &mem);
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    AssetShader *shader = (AssetShader *)mem;
    shader->stage = stage;
    shader->format = format;
    shader->bytecode_size = bytecode_size;

    memcpy(shader->entry_point, &bytes[SHADER_OFFSET_ENTRY], SHADER_ENTRY_MAX_LEN);
    shader->entry_point[SHADER_ENTRY_MAX_LEN - SHADER_SIZE_ONE] = (char)SHADER_INDEX_ZERO;

    if (bytecode_size > SHADER_SIZE_ZERO) {
        shader->bytecode = (uint8_t *)(shader + SHADER_SIZE_ONE);
        memcpy(shader->bytecode, &bytes[SHADER_HEADER_SIZE], bytecode_size);
    } else {
        shader->bytecode = NULL;
    }

    *out_asset_data = shader;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_shader_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    AssetShader *shader = (AssetShader *)asset_data;
    size_t total_alloc = sizeof(AssetShader) + shader->bytecode_size;
    return allocator_free(allocator, asset_data, total_alloc);
}

bool loader_shader_can_hot_reload(void)
{
    return true;
}
