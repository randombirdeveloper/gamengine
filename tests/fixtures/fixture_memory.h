#ifndef TESTS_FIXTURES_FIXTURE_MEMORY_H
#define TESTS_FIXTURES_FIXTURE_MEMORY_H

#include <stdint.h>
#include "core/engine_result.h"
#include "framework/test_runner.h"
#include "memory/allocator.h"

typedef EngineResult (*FixtureOomOperationFn)(Allocator *allocator, void *user_data);

void fixture_memory_run_oom_sweep(
    TestCaseContext *ctx,
    FixtureOomOperationFn operation_fn,
    void *user_data,
    uint64_t max_call_sweep_limit);

#endif
