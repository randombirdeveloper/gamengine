#ifndef RENDERER_RHI_UNIFORMS_H
#define RENDERER_RHI_UNIFORMS_H
#include "renderer/rhi/rhi_cmd_list.h"
ENGINE_NODISCARD EngineResult rhi_cmd_push_uniforms(
    RhiCmdList *commands, RhiShaderStage stage, uint32_t slot, const void *data, size_t size_bytes);
#endif
