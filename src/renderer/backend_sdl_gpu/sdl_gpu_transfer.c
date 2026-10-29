#include "renderer/backend_sdl_gpu/sdl_gpu_transfer.h"
#include <string.h>

ENGINE_NODISCARD EngineResult sdl_gpu_transfer_buffer_upload(
    SDL_GPUDevice *device,
    SDL_GPUBuffer *dst_buffer,
    size_t dst_offset_bytes,
    const void *data,
    size_t size_bytes)
{
    if (dst_buffer == NULL || data == NULL || size_bytes == SDL_GPU_TRANSFER_OFFSET_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (device == NULL) {
        return ENGINE_RESULT_OK;
    }
    SDL_GPUTransferBufferCreateInfo tb_info;
    memset(&tb_info, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(tb_info));
    tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb_info.size = (Uint32)size_bytes;

    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(device, &tb_info);
    if (tb == NULL) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    void *mapped = SDL_MapGPUTransferBuffer(device, tb, false);
    if (mapped == NULL) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    memcpy(mapped, data, size_bytes);
    SDL_UnmapGPUTransferBuffer(device, tb);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (cmd == NULL) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(cmd);
    if (copy_pass == NULL) {
        SDL_CancelGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUTransferBufferLocation src_loc;
    memset(&src_loc, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(src_loc));
    src_loc.transfer_buffer = tb;
    src_loc.offset = (Uint32)SDL_GPU_TRANSFER_OFFSET_ZERO;

    SDL_GPUBufferRegion dst_reg;
    memset(&dst_reg, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(dst_reg));
    dst_reg.buffer = dst_buffer;
    dst_reg.offset = (Uint32)dst_offset_bytes;
    dst_reg.size = (Uint32)size_bytes;

    SDL_UploadToGPUBuffer(copy_pass, &src_loc, &dst_reg, false);
    SDL_EndGPUCopyPass(copy_pass);
    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_ReleaseGPUTransferBuffer(device, tb);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult sdl_gpu_transfer_texture_upload(
    SDL_GPUDevice *device,
    SDL_GPUTexture *dst_texture,
    uint32_t mip_level,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    const void *pixels,
    size_t pitch_bytes)
{
    if (dst_texture == NULL || pixels == NULL || width == SDL_GPU_TRANSFER_COUNT_ZERO || height == SDL_GPU_TRANSFER_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (device == NULL) {
        return ENGINE_RESULT_OK;
    }
    size_t total_bytes = pitch_bytes * height;
    if (total_bytes == SDL_GPU_TRANSFER_OFFSET_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SDL_GPUTransferBufferCreateInfo tb_info;
    memset(&tb_info, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(tb_info));
    tb_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tb_info.size = (Uint32)total_bytes;

    SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(device, &tb_info);
    if (tb == NULL) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    void *mapped = SDL_MapGPUTransferBuffer(device, tb, false);
    if (mapped == NULL) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    memcpy(mapped, pixels, total_bytes);
    SDL_UnmapGPUTransferBuffer(device, tb);

    SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(device);
    if (cmd == NULL) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(cmd);
    if (copy_pass == NULL) {
        SDL_CancelGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUTextureTransferInfo src_info;
    memset(&src_info, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(src_info));
    src_info.transfer_buffer = tb;
    src_info.offset = (Uint32)SDL_GPU_TRANSFER_OFFSET_ZERO;
    src_info.pixels_per_row = (Uint32)width;
    src_info.rows_per_layer = (Uint32)height;

    SDL_GPUTextureRegion dst_reg;
    memset(&dst_reg, SDL_GPU_TRANSFER_COUNT_ZERO, sizeof(dst_reg));
    dst_reg.texture = dst_texture;
    dst_reg.mip_level = mip_level;
    dst_reg.layer = layer;
    dst_reg.x = x;
    dst_reg.y = y;
    dst_reg.z = SDL_GPU_TRANSFER_COUNT_ZERO;
    dst_reg.w = width;
    dst_reg.h = height;
    dst_reg.d = SDL_GPU_TRANSFER_COUNT_ONE;

    SDL_UploadToGPUTexture(copy_pass, &src_info, &dst_reg, false);
    SDL_EndGPUCopyPass(copy_pass);
    if (!SDL_SubmitGPUCommandBuffer(cmd)) {
        SDL_ReleaseGPUTransferBuffer(device, tb);
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_ReleaseGPUTransferBuffer(device, tb);
    return ENGINE_RESULT_OK;
}
