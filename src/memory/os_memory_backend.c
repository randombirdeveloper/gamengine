#include "memory/os_memory_backend.h"
#include <stdlib.h>
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

typedef struct OsBlockHeader {
    void *raw_malloc_base;
    size_t requested_size_bytes;
    uint64_t guard_canary;
} OsBlockHeader;

static size_t normalize_os_alignment(size_t alignment_bytes)
{
    if (alignment_bytes < MEMORY_PTR_ALIGNMENT_BYTES) {
        return MEMORY_PTR_ALIGNMENT_BYTES;
    }
    return alignment_bytes;
}

static EngineResult os_backend_allocate_aligned(
    void *allocator_state,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    OsMemoryBackend *backend = (OsMemoryBackend *)allocator_state;
    size_t effective_align = SIZE_ZERO;
    size_t overhead_bytes = SIZE_ZERO;
    size_t total_raw_bytes = SIZE_ZERO;
    void *raw_base = NULL;
    uintptr_t min_user_address = (uintptr_t)SIZE_ZERO;
    uintptr_t mask = (uintptr_t)SIZE_ZERO;
    uintptr_t aligned_user_address = (uintptr_t)SIZE_ZERO;
    uint8_t *header_dest = NULL;
    OsBlockHeader header = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (backend == NULL || out_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    if (!memory_is_valid_alignment(alignment_bytes)) {
        return ENGINE_RESULT_ERR_INVALID_ALIGNMENT;
    }

    effective_align = normalize_os_alignment(alignment_bytes);
    status = memory_add_size_checked(sizeof(OsBlockHeader), effective_align, &overhead_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = memory_add_size_checked(overhead_bytes, size_bytes, &total_raw_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    raw_base = malloc(total_raw_bytes);
    if (raw_base == NULL) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    min_user_address = (uintptr_t)raw_base + (uintptr_t)sizeof(OsBlockHeader);
    mask = (uintptr_t)(effective_align - SIZE_ONE);
    aligned_user_address = (min_user_address + mask) & (~mask);

    header.raw_malloc_base = raw_base;
    header.requested_size_bytes = size_bytes;
    header.guard_canary = MEMORY_OS_GUARD_CANARY;

    header_dest = (uint8_t *)aligned_user_address - sizeof(OsBlockHeader);
    memcpy(header_dest, &header, sizeof(OsBlockHeader));

    backend->active_block_count += U64_ONE;
    backend->active_allocated_bytes += size_bytes;
    backend->total_os_alloc_calls += U64_ONE;
    *out_memory = (void *)aligned_user_address;
    return ENGINE_RESULT_OK;
}

static EngineResult os_backend_free_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t size_bytes)
{
    OsMemoryBackend *backend = (OsMemoryBackend *)allocator_state;
    uint8_t *header_src = NULL;
    OsBlockHeader header = {0};

    if (backend == NULL || existing_memory == NULL || size_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    header_src = (uint8_t *)existing_memory - sizeof(OsBlockHeader);
    memcpy(&header, header_src, sizeof(OsBlockHeader));

    if (header.guard_canary != MEMORY_OS_GUARD_CANARY ||
        header.requested_size_bytes != size_bytes ||
        header.raw_malloc_base == NULL ||
        backend->active_block_count == U64_ZERO ||
        backend->active_allocated_bytes < size_bytes) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }

    header.guard_canary = MEMORY_OS_FREED_CANARY;
    memcpy(header_src, &header, sizeof(OsBlockHeader));

    free(header.raw_malloc_base);
    backend->active_block_count -= U64_ONE;
    backend->active_allocated_bytes -= size_bytes;
    backend->total_os_free_calls += U64_ONE;
    return ENGINE_RESULT_OK;
}

static EngineResult os_backend_reallocate_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    void *replacement_block = NULL;
    size_t copy_bytes = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator_state == NULL ||
        existing_memory == NULL ||
        old_size_bytes == SIZE_ZERO ||
        new_size_bytes == SIZE_ZERO ||
        out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;

    status = os_backend_allocate_aligned(
        allocator_state,
        new_size_bytes,
        alignment_bytes,
        &replacement_block);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    copy_bytes = (old_size_bytes < new_size_bytes) ? old_size_bytes : new_size_bytes;
    memcpy(replacement_block, existing_memory, copy_bytes);

    status = os_backend_free_aligned(allocator_state, existing_memory, old_size_bytes);
    if (status != ENGINE_RESULT_OK) {
        (void)os_backend_free_aligned(allocator_state, replacement_block, new_size_bytes);
        return status;
    }

    *out_memory = replacement_block;
    return ENGINE_RESULT_OK;
}

static EngineResult os_backend_reset_unsupported(void *allocator_state)
{
    (void)allocator_state;
    return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static const AllocatorVTable k_os_memory_vtable = {
    os_backend_allocate_aligned,
    os_backend_reallocate_aligned,
    os_backend_free_aligned,
    os_backend_reset_unsupported
};

EngineResult os_memory_backend_init(
    OsMemoryBackend *backend,
    Allocator **out_allocator)
{
    if (backend == NULL || out_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *backend = (OsMemoryBackend)CORE_ZERO_INIT;
    backend->allocator_interface.vtable = &k_os_memory_vtable;
    backend->allocator_interface.allocator_state = backend;
    *out_allocator = &backend->allocator_interface;
    return ENGINE_RESULT_OK;
}

size_t os_memory_backend_active_bytes(const OsMemoryBackend *backend)
{
    if (backend == NULL) {
        return SIZE_ZERO;
    }
    return backend->active_allocated_bytes;
}

uint64_t os_memory_backend_active_blocks(const OsMemoryBackend *backend)
{
    if (backend == NULL) {
        return U64_ZERO;
    }
    return backend->active_block_count;
}
