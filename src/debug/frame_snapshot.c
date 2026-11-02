#include "debug/frame_snapshot.h"
#include <string.h>
#include "core/core_defs.h"
#include "debug/frame_snapshot_defs.h"

static void store_u32(uint8_t *bytes, uint32_t value)
{
    for (size_t index = INDEX_FIRST; index < sizeof(value); index += INDEX_STEP) {
        bytes[index] = (uint8_t)(value >> (index * FRAME_SNAPSHOT_BYTE_BITS));
    }
}

EngineResult frame_snapshot_save_bgra(Allocator *allocator, VfsContext *vfs, StringView uri,
    uint32_t width, uint32_t height, const void *pixels, size_t capacity_bytes)
{
    if (allocator == NULL || vfs == NULL || pixels == NULL || string_view_is_empty(uri) ||
        width == U32_ZERO || height == U32_ZERO || width > INT32_MAX || height > INT32_MAX) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t pixel_bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(width, height, &pixel_bytes);
    if (status == ENGINE_RESULT_OK) { status = memory_multiply_size_checked(pixel_bytes, sizeof(uint32_t), &pixel_bytes); }
    if (status != ENGINE_RESULT_OK) { return status; }
    if (pixel_bytes > capacity_bytes || pixel_bytes > UINT32_MAX - FRAME_SNAPSHOT_HEADER_BYTES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    size_t total_bytes = FRAME_SNAPSHOT_HEADER_BYTES + pixel_bytes;
    uint8_t *bytes = NULL;
    status = allocator_alloc_zeroed(allocator, total_bytes, _Alignof(uint32_t), (void **)&bytes);
    if (status != ENGINE_RESULT_OK) { return status; }
    bytes[INDEX_FIRST] = FRAME_SNAPSHOT_SIGNATURE_B;
    bytes[INDEX_STEP] = FRAME_SNAPSHOT_SIGNATURE_M;
    store_u32(bytes + FRAME_SNAPSHOT_SIZE_OFFSET, (uint32_t)total_bytes);
    store_u32(bytes + FRAME_SNAPSHOT_PIXELS_OFFSET, FRAME_SNAPSHOT_HEADER_BYTES);
    store_u32(bytes + FRAME_SNAPSHOT_DIB_OFFSET, FRAME_SNAPSHOT_DIB_BYTES);
    store_u32(bytes + FRAME_SNAPSHOT_WIDTH_OFFSET, width);
    store_u32(bytes + FRAME_SNAPSHOT_HEIGHT_OFFSET, (uint32_t)(-(int32_t)height));
    bytes[FRAME_SNAPSHOT_PLANES_OFFSET] = BYTE_ONE;
    bytes[FRAME_SNAPSHOT_BITS_OFFSET] = FRAME_SNAPSHOT_BITS_PER_PIXEL;
    store_u32(bytes + FRAME_SNAPSHOT_IMAGE_SIZE_OFFSET, (uint32_t)pixel_bytes);
    memcpy(bytes + FRAME_SNAPSHOT_HEADER_BYTES, pixels, pixel_bytes);
    status = vfs_context_write_atomic(vfs, uri, (ByteSpan){bytes, total_bytes});
    engine_result_ignore(allocator_free(allocator, bytes, total_bytes));
    return status;
}
