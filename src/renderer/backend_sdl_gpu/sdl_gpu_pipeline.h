#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_PIPELINE_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_PIPELINE_H

#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_defs.h"
#include "renderer/rhi/rhi_types.h"

ENGINE_NODISCARD EngineResult sdl_gpu_pipeline_create(
    SDL_GPUDevice *device,
    const RhiGraphicsPipelineDesc *desc,
    SDL_GPUShader *vertex_shader,
    SDL_GPUShader *fragment_shader,
    SDL_GPUTextureFormat default_color_format,
    SDL_GPUGraphicsPipeline **out_pipeline);

void sdl_gpu_pipeline_destroy(SDL_GPUDevice *device, SDL_GPUGraphicsPipeline *pipeline);

#endif
