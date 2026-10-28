#include "memory/failing_allocator.h"
#include "core/core_defs.h"

static bool should_inject_oom_now(FailingAllocator *failer)
{
    uint64_t nth_call = U64_ZERO;

    failer->current_call_index += U64_ONE;
    if (failer->fail_on_call_index == U64_ZERO) {
        return false;
    }
    nth_call = failer->current_call_index;

    if (nth_call == failer->fail_on_call_index ||
        (failer->fail_subsequent_calls && nth_call > failer->fail_on_call_index)) {
        failer->injected_failure_count += U64_ONE;
        return true;
    }
    return false;
}

static EngineResult failing_allocate_aligned(
    void *allocator_state,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    FailingAllocator *failer = (FailingAllocator *)allocator_state;

    if (failer == NULL || failer->backing_allocator == NULL || out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;
    if (should_inject_oom_now(failer)) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    return allocator_alloc(failer->backing_allocator, size_bytes, alignment_bytes, out_memory);
}

static EngineResult failing_reallocate_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t old_size_bytes,
    size_t new_size_bytes,
    size_t alignment_bytes,
    void **out_memory)
{
    FailingAllocator *failer = (FailingAllocator *)allocator_state;

    if (failer == NULL || failer->backing_allocator == NULL || out_memory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_memory = NULL;
    if (should_inject_oom_now(failer)) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    return allocator_realloc(
        failer->backing_allocator,
        existing_memory,
        old_size_bytes,
        new_size_bytes,
        alignment_bytes,
        out_memory);
}

static EngineResult failing_free_aligned(
    void *allocator_state,
    void *existing_memory,
    size_t size_bytes)
{
    FailingAllocator *failer = (FailingAllocator *)allocator_state;

    if (failer == NULL || failer->backing_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(failer->backing_allocator, existing_memory, size_bytes);
}

static EngineResult failing_reset_all(void *allocator_state)
{
    FailingAllocator *failer = (FailingAllocator *)allocator_state;

    if (failer == NULL || failer->backing_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_reset(failer->backing_allocator);
}

static const AllocatorVTable k_failing_vtable = {
    failing_allocate_aligned,
    failing_reallocate_aligned,
    failing_free_aligned,
    failing_reset_all
};

EngineResult failing_allocator_init(
    FailingAllocator *failer,
    Allocator *backing_allocator,
    uint64_t fail_on_call_index,
    bool fail_subsequent_calls,
    Allocator **out_allocator)
{
    if (failer == NULL || backing_allocator == NULL || out_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    *failer = (FailingAllocator)CORE_ZERO_INIT;
    failer->backing_allocator = backing_allocator;
    failer->fail_on_call_index = fail_on_call_index;
    failer->fail_subsequent_calls = fail_subsequent_calls;
    failer->allocator_interface.vtable = &k_failing_vtable;
    failer->allocator_interface.allocator_state = failer;
    *out_allocator = &failer->allocator_interface;
    return ENGINE_RESULT_OK;
}

uint64_t failing_allocator_injected_failures(const FailingAllocator *failer)
{
    return (failer != NULL) ? failer->injected_failure_count : U64_ZERO;
}
