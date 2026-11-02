#include "renderer/backend_sdl_gpu/sdl_gpu_upload_ring.h"
#include <string.h>

static uint32_t align_up_u32(uint32_t offset, uint32_t alignment)
{
    return (offset + alignment - SDL_GPU_UPLOAD_ALIGN_MASK_SUB) & ~(alignment - SDL_GPU_UPLOAD_ALIGN_MASK_SUB);
}

void sdl_gpu_upload_ring_init(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    uint32_t segment_capacity_bytes)
{
    if (ring == NULL) {
        return;
    }
    ring->active_slot = SDL_GPU_UPLOAD_RING_INDEX_ZERO;
    ring->is_initialized = true;
    for (uint32_t i = SDL_GPU_UPLOAD_RING_INDEX_ZERO; i < SDL_GPU_UPLOAD_RING_SEGMENTS; i += SDL_GPU_UPLOAD_RING_INDEX_STEP) {
        ring->segments[i].transfer_buffer = NULL;
        ring->segments[i].capacity_bytes = segment_capacity_bytes;
        ring->segments[i].write_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
        if (device != NULL && segment_capacity_bytes > SDL_GPU_UPLOAD_RING_OFFSET_ZERO) {
            SDL_GPUTransferBufferCreateInfo info = {0};
            info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
            info.size = segment_capacity_bytes;
            ring->segments[i].transfer_buffer = SDL_CreateGPUTransferBuffer(device, &info);
        }
    }
}

void sdl_gpu_upload_ring_cleanup(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device)
{
    if (ring == NULL) {
        return;
    }
    for (uint32_t i = SDL_GPU_UPLOAD_RING_INDEX_ZERO; i < SDL_GPU_UPLOAD_RING_SEGMENTS; i += SDL_GPU_UPLOAD_RING_INDEX_STEP) {
        if (device != NULL && ring->segments[i].transfer_buffer != NULL) {
            SDL_ReleaseGPUTransferBuffer(device, ring->segments[i].transfer_buffer);
        }
        ring->segments[i].transfer_buffer = NULL;
        ring->segments[i].capacity_bytes = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
        ring->segments[i].write_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
    }
    ring->is_initialized = false;
}

void sdl_gpu_upload_ring_begin_frame(
    SdlGpuUploadRing *ring,
    uint32_t frame_slot)
{
    if (ring == NULL) {
        return;
    }
    ring->active_slot = frame_slot % SDL_GPU_UPLOAD_RING_SEGMENTS;
    ring->segments[ring->active_slot].write_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
}

static EngineResult acquire_upload_staging(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    size_t size_bytes,
    SDL_GPUTransferBuffer **out_tb,
    uint32_t *out_offset,
    bool *out_is_fallback)
{
    if (size_bytes > UINT32_MAX) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    SdlGpuUploadSegment *seg = &ring->segments[ring->active_slot];
    if (size_bytes > seg->capacity_bytes && seg->write_offset == SDL_GPU_UPLOAD_RING_OFFSET_ZERO) {
        SDL_GPUTransferBufferCreateInfo replacement_info = {0};
        replacement_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        replacement_info.size = (uint32_t)size_bytes;
        SDL_GPUTransferBuffer *replacement = SDL_CreateGPUTransferBuffer(device, &replacement_info);
        if (replacement == NULL) { return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE; }
        if (seg->transfer_buffer != NULL) { SDL_ReleaseGPUTransferBuffer(device, seg->transfer_buffer); }
        seg->transfer_buffer = replacement;
        seg->capacity_bytes = (uint32_t)size_bytes;
    }
    if (seg->write_offset > UINT32_MAX - SDL_GPU_UPLOAD_RING_ALIGNMENT) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    uint32_t aligned_offset = align_up_u32(seg->write_offset, SDL_GPU_UPLOAD_RING_ALIGNMENT);
    if (seg->transfer_buffer != NULL && aligned_offset <= seg->capacity_bytes && size_bytes <= seg->capacity_bytes - aligned_offset) {
        *out_tb = seg->transfer_buffer;
        *out_offset = aligned_offset;
        *out_is_fallback = false;
        seg->write_offset = aligned_offset + (uint32_t)size_bytes;
        return ENGINE_RESULT_OK;
    }
    SDL_GPUTransferBufferCreateInfo info = {0};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size = (Uint32)size_bytes;
    SDL_GPUTransferBuffer *fallback_tb = SDL_CreateGPUTransferBuffer(device, &info);
    if (fallback_tb == NULL) {
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    *out_tb = fallback_tb;
    *out_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
    *out_is_fallback = true;
    return ENGINE_RESULT_OK;
}

static EngineResult finalize_staging(
    bool submit_temporary,
    SDL_GPUCommandBuffer *target_cmd,
    bool is_fallback,
    SDL_GPUDevice *device,
    SDL_GPUTransferBuffer *tb,
    SdlGpuRetirementQueue *retirement)
{
    if (submit_temporary) {
        bool ok = SDL_SubmitGPUCommandBuffer(target_cmd);
        if (is_fallback) {
            SDL_ReleaseGPUTransferBuffer(device, tb);
        }
        return ok ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    if (is_fallback && retirement != NULL) {
        EngineResult status = sdl_gpu_retirement_push(retirement, SDL_GPU_RETIRE_TRANSFER_BUFFER, tb, NULL);
        if (status != ENGINE_RESULT_OK) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return status;
    }
    if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_upload_ring_buffer(
    SdlGpuUploadRing *ring,
    SDL_GPUDevice *device,
    SDL_GPUCommandBuffer *cmd_buf,
    SdlGpuRetirementQueue *retirement,
    SDL_GPUBuffer *dst_buffer,
    size_t dst_offset_bytes,
    const void *data,
    size_t size_bytes)
{
    if (dst_buffer == NULL || data == NULL || size_bytes == SDL_GPU_UPLOAD_RING_OFFSET_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (device == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (ring == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SDL_GPUTransferBuffer *tb = NULL;
    uint32_t src_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
    bool is_fallback = false;
    EngineResult res = acquire_upload_staging(ring, device, size_bytes, &tb, &src_offset, &is_fallback);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    void *mapped = SDL_MapGPUTransferBuffer(device, tb, false);
    if (mapped == NULL) {
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    memcpy((uint8_t *)mapped + src_offset, data, size_bytes);
    SDL_UnmapGPUTransferBuffer(device, tb);

    bool submit_temporary = (cmd_buf == NULL);
    SDL_GPUCommandBuffer *target_cmd = cmd_buf ? cmd_buf : SDL_AcquireGPUCommandBuffer(device);
    if (target_cmd == NULL) {
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(target_cmd);
    if (copy_pass == NULL) {
        if (submit_temporary) { SDL_CancelGPUCommandBuffer(target_cmd); }
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUTransferBufferLocation src_loc = {.transfer_buffer = tb, .offset = src_offset};
    SDL_GPUBufferRegion dst_reg = {.buffer = dst_buffer, .offset = (Uint32)dst_offset_bytes, .size = (Uint32)size_bytes};
    SDL_UploadToGPUBuffer(copy_pass, &src_loc, &dst_reg, false);
    SDL_EndGPUCopyPass(copy_pass);
    return finalize_staging(submit_temporary, target_cmd, is_fallback, device, tb, retirement);
}

EngineResult sdl_gpu_upload_ring_texture(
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
    size_t pitch_bytes)
{
    if (dst_texture == NULL || pixels == NULL || width == SDL_GPU_UPLOAD_RING_COUNT_ZERO || height == SDL_GPU_UPLOAD_RING_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (pitch_bytes < ((size_t)width * SDL_GPU_BYTES_PER_PIXEL_RGBA8) ||
        pitch_bytes % SDL_GPU_BYTES_PER_PIXEL_RGBA8 != SDL_GPU_UPLOAD_RING_OFFSET_ZERO ||
        pitch_bytes > UINT32_MAX / height) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (device == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (ring == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t total_bytes = pitch_bytes * (size_t)height;
    SDL_GPUTransferBuffer *tb = NULL;
    uint32_t src_offset = SDL_GPU_UPLOAD_RING_OFFSET_ZERO;
    bool is_fallback = false;
    EngineResult res = acquire_upload_staging(ring, device, total_bytes, &tb, &src_offset, &is_fallback);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    void *mapped = SDL_MapGPUTransferBuffer(device, tb, false);
    if (mapped == NULL) {
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    memcpy((uint8_t *)mapped + src_offset, pixels, total_bytes);
    SDL_UnmapGPUTransferBuffer(device, tb);

    bool submit_temporary = (cmd_buf == NULL);
    SDL_GPUCommandBuffer *target_cmd = cmd_buf ? cmd_buf : SDL_AcquireGPUCommandBuffer(device);
    if (target_cmd == NULL) {
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUCopyPass *copy_pass = SDL_BeginGPUCopyPass(target_cmd);
    if (copy_pass == NULL) {
        if (submit_temporary) { SDL_CancelGPUCommandBuffer(target_cmd); }
        if (is_fallback) { SDL_ReleaseGPUTransferBuffer(device, tb); }
        return ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE;
    }
    SDL_GPUTextureTransferInfo src_info = {.transfer_buffer = tb, .offset = src_offset,
        .pixels_per_row = (uint32_t)(pitch_bytes / SDL_GPU_BYTES_PER_PIXEL_RGBA8), .rows_per_layer = height};
    SDL_GPUTextureRegion dst_reg = {.texture = dst_texture, .mip_level = mip_level, .layer = layer, .x = x, .y = y, .w = width, .h = height, .d = SDL_GPU_UPLOAD_RING_COUNT_ONE};
    SDL_UploadToGPUTexture(copy_pass, &src_info, &dst_reg, false);
    SDL_EndGPUCopyPass(copy_pass);
    return finalize_staging(submit_temporary, target_cmd, is_fallback, device, tb, retirement);
}
