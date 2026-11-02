#include "renderer/rhi/rhi_readback.h"
#include "core/core_defs.h"

EngineResult rhi_device_read_texture(RhiDevice *device, RhiTextureHandle texture, void *out_pixels, size_t capacity_bytes)
{
    if (device == NULL || device->vtable == NULL || device->vtable->read_texture == NULL ||
        !rhi_texture_handle_is_valid(texture) || out_pixels == NULL || capacity_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return device->vtable->read_texture(device->state, texture, out_pixels, capacity_bytes);
}
