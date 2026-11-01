#ifndef RENDERER_BACKEND_SDL_GPU_SDL_GPU_UPLOAD_RING_H
#define RENDERER_BACKEND_SDL_GPU_SDL_GPU_UPLOAD_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <SDL3/SDL_gpu.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ring_defs.h"

typedef struct SdlGpuUploadSegment {
    SDL_GPUTransferBuffer *transfer_buffer;
    uint32_t capacity_bytes;
    uint32_t write_offset;
} SdlGpuUploadSegment;

typedef struct SdlGpuUploadRing {
    SdlGpuUploadSegment segments[SDL_GPU_UPLOAD_RING_SEGMENTS];
    uint32_t active_slot;
    bool is_initialized;
} SdlGpuUploadRing;

void sdl_gpu_upload_ring_init(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    uint32_t segment_capacity_bytes);

void sdl_gpu_upload_ring_cleanup(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device);

void sdl_gpu_upload_ring_begin_frame(
    SdlGpuUploadRing *ring,
    uint32_t frame_slot);

ENGINE_NODISCARD EngineResult sdl_gpu_upload_ring_buffer(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    SDL_GPUCommandBuffer *cmd_buf,
    SdlGpuRetirementQueue *retirement,
    SDL_GPUBuffer *dst_buffer,
    size_t dst_offset_bytes,
    const void *data,
    size_t size_bytes);

ENGINE_NODISCARD EngineResult sdl_gpu_upload_ring_texture(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    SDL_GPUCommandBuffer *cmd_buf,
    SdlGpuRetirementQueue *retirement,
    SDL_GPUTexture *dst_texture,
    uint32_t mip_level,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    const void *pixels,
    size_t pitch_bytes);

#endif