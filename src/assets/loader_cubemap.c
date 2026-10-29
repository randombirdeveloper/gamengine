#include "assets/loader_cubemap.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_cubemap_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_CUBEMAP;
    out_vtable->load_from_bytes = loader_cubemap_load;
    out_vtable->unload_resource = loader_cubemap_unload;
    out_vtable->can_hot_reload = loader_cubemap_can_hot_reload;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_cubemap_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < sizeof(CubemapHeaderDisk)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    const CubemapHeaderDisk *hdr = (const CubemapHeaderDisk *)bytes;
    if (memcmp(hdr->magic, CUBEMAP_MAGIC, CUBEMAP_MAGIC_LEN) != (int)MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->version != CUBEMAP_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->face_resolution == MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    AssetCubemap *cube = NULL;
    EngineResult res = allocator_alloc(allocator, sizeof(AssetCubemap), _Alignof(AssetCubemap), (void **)&cube);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    res = cubemap_init(cube, hdr->face_resolution);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, cube, sizeof(AssetCubemap)));
        return res;
    }

    cube->mip_levels = hdr->mip_levels;
    cube->format = hdr->format;

    *out_asset_data = cube;
    return ENGINE_RESULT_OK;
}

EngineResult loader_cubemap_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(allocator, asset_data, sizeof(AssetCubemap));
}

bool loader_cubemap_can_hot_reload(void)
{
    return true;
}
