#include "renderer/backend_mock_rhi/mock_rhi_texture_io.h"
#include <string.h>
#include "core/core_defs.h"

EngineResult mock_rhi_read_texture(void *state, RhiTextureHandle handle, void *out_pixels, size_t capacity_bytes)
{
    MockRhiDevice *device = state;
    if (device == NULL || out_pixels == NULL || handle.slot_index >= MOCK_RHI_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    MockTextureSlot *slot = &device->pool.textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    if (device->is_frame_active) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    if (slot->desc.format != RHI_TEXTURE_FORMAT_BGRA8_UNORM && slot->desc.format != RHI_TEXTURE_FORMAT_RGBA8_UNORM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(slot->desc.width, slot->desc.height, &bytes);
    if (status == ENGINE_RESULT_OK) { status = memory_multiply_size_checked(bytes, sizeof(uint32_t), &bytes); }
    if (status != ENGINE_RESULT_OK) { return status; }
    if (bytes == SIZE_ZERO || bytes > UINT32_MAX || bytes > capacity_bytes) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    if (slot->pixels != NULL && slot->pixel_size >= bytes) { memcpy(out_pixels, slot->pixels, bytes); }
    else { memset(out_pixels, BYTE_ZERO, bytes); }
    return ENGINE_RESULT_OK;
}

EngineResult mock_rhi_update_texture(
    void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes)
{
    (void)mip_level; (void)layer; (void)x; (void)y; (void)width; (void)height; (void)pitch_bytes;
    MockRhiDevice *device = state;
    if (device == NULL || pixels == NULL || handle.slot_index >= MOCK_RHI_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!device->pool.textures[handle.slot_index].is_active ||
        device->pool.textures[handle.slot_index].generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    return ENGINE_RESULT_OK;
}
