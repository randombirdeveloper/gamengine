#ifndef MEMORY_FAILING_ALLOCATOR_H
#define MEMORY_FAILING_ALLOCATOR_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct FailingAllocator {
    Allocator allocator_interface;
    Allocator *backing_allocator;
    uint64_t fail_on_call_index;
    uint64_t current_call_index;
    uint64_t injected_failure_count;
    bool fail_subsequent_calls;
} FailingAllocator;

ENGINE_NODISCARD EngineResult failing_allocator_init(
    FailingAllocator *failer,
    Allocator *backing_allocator,
    uint64_t fail_on_call_index,
    bool fail_subsequent_calls,
    Allocator **out_allocator);

uint64_t failing_allocator_injected_failures(const FailingAllocator *failer);

#endif
