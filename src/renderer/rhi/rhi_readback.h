#ifndef RENDERER_RHI_READBACK_H
#define RENDERER_RHI_READBACK_H
#include "renderer/rhi/rhi_device.h"
ENGINE_NODISCARD EngineResult rhi_device_read_texture(
    RhiDevice *device, RhiTextureHandle texture, void *out_pixels, size_t capacity_bytes);
#endif
