#include "renderer/backend_sdl_gpu/sdl_gpu_retirement.h"
#include <string.h>

void sdl_gpu_retirement_init(SdlGpuRetirementQueue *queue)
{
    if (queue == NULL) {
        return;
    }
    memset(queue, SDL_GPU_RETIRE_INDEX_ZERO, sizeof(*queue));
}

EngineResult sdl_gpu_retirement_push(
    SdlGpuRetirementQueue *queue,
    SdlGpuRetireType type,
    void *resource,
    SDL_GPUFence *fence)
{
    if (queue == NULL || resource == NULL || type == SDL_GPU_RETIRE_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (queue->count >= SDL_GPU_MAX_RETIRED_ITEMS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    queue->items[queue->count].type = type;
    queue->items[queue->count].resource = resource;
    queue->items[queue->count].fence = fence;
    queue->count += SDL_GPU_RETIRE_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

void sdl_gpu_retirement_attach_fence_to_pending(
    SdlGpuRetirementQueue *queue,
    SDL_GPUFence *fence)
{
    if (queue == NULL || fence == NULL) {
        return;
    }
    for (uint32_t i = SDL_GPU_RETIRE_INDEX_ZERO; i < queue->count; i += SDL_GPU_RETIRE_INDEX_STEP) {
        if (queue->items[i].fence == NULL) {
            queue->items[i].fence = fence;
        }
    }
}

static void release_single_resource(SDL_GPUDevice *device, SdlGpuRetireType type, void *resource)
{
    if (device == NULL || resource == NULL) {
        return;
    }
    if (type == SDL_GPU_RETIRE_BUFFER) {
        SDL_ReleaseGPUBuffer(device, (SDL_GPUBuffer *)resource);
    } else if (type == SDL_GPU_RETIRE_TEXTURE) {
        SDL_ReleaseGPUTexture(device, (SDL_GPUTexture *)resource);
    } else if (type == SDL_GPU_RETIRE_SAMPLER) {
        SDL_ReleaseGPUSampler(device, (SDL_GPUSampler *)resource);
    } else if (type == SDL_GPU_RETIRE_TRANSFER_BUFFER) {
        SDL_ReleaseGPUTransferBuffer(device, (SDL_GPUTransferBuffer *)resource);
    }
}

void sdl_gpu_retirement_poll(
    SdlGpuRetirementQueue *queue,
    SDL_GPUDevice *device)
{
    if (queue == NULL || queue->count == SDL_GPU_RETIRE_COUNT_ZERO) {
        return;
    }
    uint32_t write_idx = SDL_GPU_RETIRE_INDEX_ZERO;
    for (uint32_t i = SDL_GPU_RETIRE_INDEX_ZERO; i < queue->count; i += SDL_GPU_RETIRE_INDEX_STEP) {
        SdlGpuRetireItem *item = &queue->items[i];
        bool is_done = true;
        if (device != NULL && item->fence != NULL) {
            is_done = SDL_QueryGPUFence(device, item->fence);
        }
        if (is_done) {
            release_single_resource(device, item->type, item->resource);
            if (device != NULL && item->fence != NULL) {
                SDL_ReleaseGPUFence(device, item->fence);
            }
            item->type = SDL_GPU_RETIRE_NONE;
            item->resource = NULL;
            item->fence = NULL;
        } else {
            if (write_idx != i) {
                queue->items[write_idx] = *item;
            }
            write_idx += SDL_GPU_RETIRE_COUNT_ONE;
        }
    }
    queue->count = write_idx;
}

void sdl_gpu_retirement_flush_all(
    SdlGpuRetirementQueue *queue,
    SDL_GPUDevice *device)
{
    if (queue == NULL) {
        return;
    }
    for (uint32_t i = SDL_GPU_RETIRE_INDEX_ZERO; i < queue->count; i += SDL_GPU_RETIRE_INDEX_STEP) {
        SdlGpuRetireItem *item = &queue->items[i];
        release_single_resource(device, item->type, item->resource);
        if (device != NULL && item->fence != NULL) {
            SDL_ReleaseGPUFence(device, item->fence);
        }
    }
    queue->count = SDL_GPU_RETIRE_COUNT_ZERO;
}
