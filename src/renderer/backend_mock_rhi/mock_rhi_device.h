#ifndef RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_DEVICE_H
#define RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_DEVICE_H

#include "core/compiler_attributes.h"
#include "renderer/backend_mock_rhi/mock_rhi_recorder.h"
#include "renderer/backend_mock_rhi/mock_rhi_resources.h"
#include "renderer/rhi/rhi_device.h"

typedef struct MockRhiDevice {
    Allocator *allocator;
    MockRhiRecorder recorder;
    MockResourcePool pool;
    uint32_t swapchain_width;
    uint32_t swapchain_height;
    RhiTextureHandle swapchain_texture;
    uint64_t current_frame_index;
    RhiFrameInfo current_frame_info;
    bool is_frame_active;
    bool fail_buffer_alloc;
    bool fail_texture_alloc;
    bool fail_shader_alloc;
    bool fail_pipeline_alloc;
    bool fail_acquire;
    bool simulate_minimized;
    bool fail_submit;
} MockRhiDevice;

ENGINE_NODISCARD EngineResult mock_rhi_device_init(MockRhiDevice *mock_dev, Allocator *allocator);
EngineResult mock_rhi_device_cleanup(MockRhiDevice *mock_dev);

void mock_rhi_device_get_rhi_device(MockRhiDevice *mock_dev, RhiDevice *out_device);
ENGINE_NODISCARD EngineResult mock_rhi_device_get_recorder(MockRhiDevice *mock_dev, MockRhiRecorder **out_recorder);
uint32_t mock_rhi_device_get_total_active_resources(const MockRhiDevice *mock_dev);

#endif
