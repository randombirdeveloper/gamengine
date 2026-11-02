#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ops.h"
EngineResult sdl_gpu_update_buffer(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || !rhi_buffer_handle_is_valid(handle) || data == NULL || size_bytes == SDL_GPU_INDEX_ZERO || handle.slot_index >= SDL_GPU_BACKEND_MAX_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuBufferSlot *slot = &dev->resources.buffers[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (offset_bytes > slot->desc.size_bytes || size_bytes > slot->desc.size_bytes - offset_bytes) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->device == NULL) {
        return ENGINE_RESULT_OK;
    }
    return sdl_gpu_upload_ring_buffer(
        &dev->upload_ring, dev->device, dev->lifecycle.active_cmd_buf,
        &dev->retirement, slot->buffer, offset_bytes, data, size_bytes);
}

EngineResult sdl_gpu_update_texture(
    void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes)
{
    SdlGpuDevice *dev = (SdlGpuDevice *)state;
    if (dev == NULL || !rhi_texture_handle_is_valid(handle) || pixels == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuTextureSlot *slot = &dev->resources.textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) {
        return ENGINE_RESULT_ERR_STALE_HANDLE;
    }
    if (mip_level >= slot->desc.mip_levels || layer >= slot->desc.layer_count ||
        width == SDL_GPU_INDEX_ZERO || height == SDL_GPU_INDEX_ZERO ||
        x > slot->desc.width || width > slot->desc.width - x ||
        y > slot->desc.height || height > slot->desc.height - y ||
        pitch_bytes < (size_t)width * SDL_GPU_BYTES_PER_PIXEL_RGBA8 ||
        pitch_bytes > SIZE_MAX / height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dev->device == NULL) {
        return ENGINE_RESULT_OK;
    }
    return sdl_gpu_upload_ring_texture(
        &dev->upload_ring, dev->device, dev->lifecycle.active_cmd_buf,
        &dev->retirement, slot->texture, mip_level, layer, x, y, width, height, pixels, pitch_bytes);
}
