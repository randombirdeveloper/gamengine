#ifndef RENDERER_CORE_FRAMEBUFFER_PRESENT_PASS_H
#define RENDERER_CORE_FRAMEBUFFER_PRESENT_PASS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "renderer/core/framebuffer_present_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct FramebufferPresentPassConfig {
    uint32_t width;
    uint32_t height;
    bool use_linear_filter;
} FramebufferPresentPassConfig;

typedef struct FramebufferPresentPass {
    Allocator *allocator;
    RhiDevice *rhi;
    RhiTextureHandle texture;
    RhiSamplerHandle sampler;
    RhiPipelineHandle pipeline;
    uint32_t current_width;
    uint32_t current_height;
    bool use_linear_filter;
    bool is_initialized;
} FramebufferPresentPass;

ENGINE_NODISCARD EngineResult framebuffer_present_pass_init(
    FramebufferPresentPass *pass,
    Allocator *allocator,
    RhiDevice *rhi,
    const FramebufferPresentPassConfig *config);

EngineResult framebuffer_present_pass_cleanup(
    FramebufferPresentPass *pass);

ENGINE_NODISCARD EngineResult framebuffer_present_pass_set_filter(
    FramebufferPresentPass *pass,
    bool use_linear_filter);

ENGINE_NODISCARD EngineResult framebuffer_present_pass_update_pixels(
    FramebufferPresentPass *pass,
    const uint32_t *pixels,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD EngineResult framebuffer_present_pass_render(
    FramebufferPresentPass *pass,
    RhiCmdList *cmd_list,
    RhiTextureHandle target_texture,
    uint32_t target_width,
    uint32_t target_height);

#endif