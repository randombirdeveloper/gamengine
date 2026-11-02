#ifndef DEBUG_FRAME_SNAPSHOT_H
#define DEBUG_FRAME_SNAPSHOT_H
#include "vfs/vfs_context.h"
ENGINE_NODISCARD EngineResult frame_snapshot_save_bgra(
    Allocator *allocator, VfsContext *vfs, StringView uri, uint32_t width, uint32_t height, const void *pixels, size_t capacity_bytes);
#endif
