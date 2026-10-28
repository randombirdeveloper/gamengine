#ifndef MEMORY_OS_MEMORY_BACKEND_H
#define MEMORY_OS_MEMORY_BACKEND_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct OsMemoryBackend {
    Allocator allocator_interface;
    uint64_t active_block_count;
    size_t active_allocated_bytes;
    uint64_t total_os_alloc_calls;
    uint64_t total_os_free_calls;
} OsMemoryBackend;

ENGINE_NODISCARD EngineResult os_memory_backend_init(
    OsMemoryBackend *backend,
    Allocator **out_allocator);

size_t os_memory_backend_active_bytes(const OsMemoryBackend *backend);

uint64_t os_memory_backend_active_blocks(const OsMemoryBackend *backend);

#endif
