#ifndef RENDERER_RHI_RHI_DEVICE_H
#define RENDERER_RHI_RHI_DEVICE_H

#include "renderer/rhi/rhi_cmd_list.h"

typedef struct RhiDeviceVTable {
    EngineResult (*create_buffer)(void *state, const RhiBufferDesc *desc, RhiBufferHandle *out_handle);
    EngineResult (*destroy_buffer)(void *state, RhiBufferHandle handle);
    EngineResult (*update_buffer)(void *state, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes);
    EngineResult (*create_texture)(void *state, const RhiTextureDesc *desc, RhiTextureHandle *out_handle);
    EngineResult (*destroy_texture)(void *state, RhiTextureHandle handle);
    EngineResult (*update_texture)(void *state, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer, uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes);
    EngineResult (*create_sampler)(void *state, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle);
    EngineResult (*destroy_sampler)(void *state, RhiSamplerHandle handle);
    EngineResult (*create_shader)(void *state, const RhiShaderDesc *desc, RhiShaderHandle *out_handle);
    EngineResult (*destroy_shader)(void *state, RhiShaderHandle handle);
    EngineResult (*create_pipeline)(void *state, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle);
    EngineResult (*destroy_pipeline)(void *state, RhiPipelineHandle handle);
    EngineResult (*acquire_swapchain_texture)(void *state, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height);
    EngineResult (*begin_frame)(void *state, RhiFrameInfo *out_info);
    EngineResult (*get_frame_info)(void *state, RhiFrameInfo *out_info);
    EngineResult (*submit_command_list)(void *state, const RhiCmdList *cmd_list);
    EngineResult (*end_frame)(void *state);
    EngineResult (*wait_idle)(void *state);
    EngineResult (*get_supported_shader_formats)(void *state, uint32_t *out_formats);
    EngineResult (*destroy_device)(void *state);
    EngineResult (*read_texture)(void *state, RhiTextureHandle handle, void *out_pixels, size_t capacity_bytes);
} RhiDeviceVTable;

typedef struct RhiDevice {
    const RhiDeviceVTable *vtable;
    void *state;
} RhiDevice;

ENGINE_NODISCARD EngineResult rhi_device_create_buffer(RhiDevice *device, const RhiBufferDesc *desc, RhiBufferHandle *out_handle);
ENGINE_NODISCARD EngineResult rhi_device_destroy_buffer(RhiDevice *device, RhiBufferHandle handle);
ENGINE_NODISCARD EngineResult rhi_device_update_buffer(RhiDevice *device, RhiBufferHandle handle, size_t offset_bytes, const void *data, size_t size_bytes);

ENGINE_NODISCARD EngineResult rhi_device_create_texture(RhiDevice *device, const RhiTextureDesc *desc, RhiTextureHandle *out_handle);
ENGINE_NODISCARD EngineResult rhi_device_destroy_texture(RhiDevice *device, RhiTextureHandle handle);
ENGINE_NODISCARD EngineResult rhi_device_update_texture(RhiDevice *device, RhiTextureHandle handle, uint32_t mip_level, uint32_t layer, uint32_t x, uint32_t y, uint32_t width, uint32_t height, const void *pixels, size_t pitch_bytes);

ENGINE_NODISCARD EngineResult rhi_device_create_sampler(RhiDevice *device, const RhiSamplerDesc *desc, RhiSamplerHandle *out_handle);
ENGINE_NODISCARD EngineResult rhi_device_destroy_sampler(RhiDevice *device, RhiSamplerHandle handle);

ENGINE_NODISCARD EngineResult rhi_device_create_shader(RhiDevice *device, const RhiShaderDesc *desc, RhiShaderHandle *out_handle);
ENGINE_NODISCARD EngineResult rhi_device_destroy_shader(RhiDevice *device, RhiShaderHandle handle);

ENGINE_NODISCARD EngineResult rhi_device_create_pipeline(RhiDevice *device, const RhiGraphicsPipelineDesc *desc, RhiPipelineHandle *out_handle);
ENGINE_NODISCARD EngineResult rhi_device_destroy_pipeline(RhiDevice *device, RhiPipelineHandle handle);

ENGINE_NODISCARD EngineResult rhi_device_acquire_swapchain_texture(RhiDevice *device, RhiTextureHandle *out_handle, uint32_t *out_width, uint32_t *out_height);
ENGINE_NODISCARD EngineResult rhi_device_begin_frame(RhiDevice *device, RhiFrameInfo *out_info);
ENGINE_NODISCARD EngineResult rhi_device_get_frame_info(RhiDevice *device, RhiFrameInfo *out_info);
ENGINE_NODISCARD EngineResult rhi_device_submit_command_list(RhiDevice *device, const RhiCmdList *cmd_list);
ENGINE_NODISCARD EngineResult rhi_device_end_frame(RhiDevice *device);
ENGINE_NODISCARD EngineResult rhi_device_wait_idle(RhiDevice *device);
ENGINE_NODISCARD EngineResult rhi_device_get_supported_shader_formats(RhiDevice *device, uint32_t *out_formats);
ENGINE_NODISCARD EngineResult rhi_device_destroy(RhiDevice *device);

#endif
