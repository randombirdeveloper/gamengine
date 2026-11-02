#include "renderer/backend_sdl_gpu/sdl_gpu_readback.h"
#include <string.h>
#include "core/core_defs.h"

static EngineResult download_texture(SdlGpuDevice *device, SDL_GPUTexture *texture, uint32_t width, uint32_t height,
    void *out_pixels, uint32_t bytes)
{
    SDL_GPUTransferBufferCreateInfo desc = {0};
    desc.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    desc.size = bytes;
    SDL_GPUTransferBuffer *transfer = SDL_CreateGPUTransferBuffer(device->device, &desc);
    if (transfer == NULL) { return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE; }
    SDL_GPUCommandBuffer *command = SDL_AcquireGPUCommandBuffer(device->device);
    SDL_GPUFence *fence = NULL;
    EngineResult status = ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    if (command != NULL) {
        SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(command);
        if (pass != NULL) {
            SDL_GPUTextureRegion region = {0};
            region.texture = texture;
            region.w = width;
            region.h = height;
            region.d = U32_ONE;
            SDL_GPUTextureTransferInfo destination = {0};
            destination.transfer_buffer = transfer;
            destination.pixels_per_row = width;
            destination.rows_per_layer = height;
            SDL_DownloadFromGPUTexture(pass, &region, &destination);
            SDL_EndGPUCopyPass(pass);
            fence = SDL_SubmitGPUCommandBufferAndAcquireFence(command);
        } else {
            SDL_CancelGPUCommandBuffer(command);
        }
    }
    if (fence != NULL && SDL_WaitForGPUFences(device->device, true, &fence, U32_ONE)) {
        void *mapped = SDL_MapGPUTransferBuffer(device->device, transfer, false);
        if (mapped != NULL) {
            memcpy(out_pixels, mapped, bytes);
            SDL_UnmapGPUTransferBuffer(device->device, transfer);
            status = ENGINE_RESULT_OK;
        }
    }
    if (fence != NULL) { SDL_ReleaseGPUFence(device->device, fence); }
    SDL_ReleaseGPUTransferBuffer(device->device, transfer);
    return status;
}

EngineResult sdl_gpu_read_texture(void *state, RhiTextureHandle handle, void *out_pixels, size_t capacity_bytes)
{
    SdlGpuDevice *device = state;
    if (device == NULL || out_pixels == NULL || handle.slot_index >= SDL_GPU_BACKEND_MAX_TEXTURES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuTextureSlot *slot = &device->resources.textures[handle.slot_index];
    if (!slot->is_active || slot->generation != handle.generation) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    if (device->lifecycle.is_frame_active) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    if (slot->desc.format != RHI_TEXTURE_FORMAT_BGRA8_UNORM && slot->desc.format != RHI_TEXTURE_FORMAT_RGBA8_UNORM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(slot->desc.width, slot->desc.height, &bytes);
    if (status == ENGINE_RESULT_OK) { status = memory_multiply_size_checked(bytes, sizeof(uint32_t), &bytes); }
    if (status != ENGINE_RESULT_OK) { return status; }
    if (bytes == SIZE_ZERO || bytes > UINT32_MAX || bytes > capacity_bytes) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    if (device->device == NULL) { memset(out_pixels, BYTE_ZERO, bytes); return ENGINE_RESULT_OK; }
    return download_texture(device, slot->texture, slot->desc.width, slot->desc.height, out_pixels, (uint32_t)bytes);
}
