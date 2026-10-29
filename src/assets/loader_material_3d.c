#include "assets/loader_material_3d.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_material_3d_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_MATERIAL_3D;
    out_vtable->load_from_bytes = loader_material_3d_load;
    out_vtable->unload_resource = loader_material_3d_unload;
    out_vtable->can_hot_reload = loader_material_3d_can_hot_reload;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_material_3d_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < sizeof(Material3DHeaderDisk)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    const Material3DHeaderDisk *hdr = (const Material3DHeaderDisk *)bytes;
    if (memcmp(hdr->magic, MATERIAL_3D_MAGIC, MATERIAL_3D_MAGIC_LEN) != (int)MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->version != MATERIAL_3D_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    AssetMaterial3D *mat = NULL;
    EngineResult res = allocator_alloc(allocator, sizeof(AssetMaterial3D), _Alignof(AssetMaterial3D), (void **)&mat);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    res = material_3d_init(mat);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, mat, sizeof(AssetMaterial3D)));
        return res;
    }

    mat->albedo_factor = hdr->albedo_factor;
    mat->metallic_factor = hdr->metallic_factor;
    mat->roughness_factor = hdr->roughness_factor;
    mat->emissive_factor = hdr->emissive_factor;
    mat->alpha_cutout = (hdr->alpha_cutout != MESH_3D_U32_ZERO);
    mat->alpha_cutoff = hdr->alpha_cutoff;

    *out_asset_data = mat;
    return ENGINE_RESULT_OK;
}

EngineResult loader_material_3d_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(allocator, asset_data, sizeof(AssetMaterial3D));
}

bool loader_material_3d_can_hot_reload(void)
{
    return true;
}
