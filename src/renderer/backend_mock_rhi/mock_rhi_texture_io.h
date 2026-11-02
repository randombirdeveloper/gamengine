#ifndef RENDERER_MOCK_RHI_TEXTURE_IO_H
#define RENDERER_MOCK_RHI_TEXTURE_IO_H
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
ENGINE_NODISCARD EngineResult mock_rhi_read_texture(void *state, RhiTextureHandle texture, void *out_pixels, size_t capacity_bytes);
ENGINE_NODISCARD EngineResult mock_rhi_update_texture(void *state, RhiTextureHandle texture, uint32_t mip, uint32_t layer,
    uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes);
#endif
