#ifndef CORE_JOB_SYSTEM_H
#define CORE_JOB_SYSTEM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/job_system_defs.h"
#include "memory/allocator.h"

typedef struct JobSystem JobSystem;

typedef void (*JobFn)(void *user_data);

typedef void (*JobDispatchFn)(
    uint32_t start_index,
    uint32_t count,
    void *user_data,
    uint32_t worker_index);

typedef struct JobHandle {
    uint64_t id;
    uint32_t group_count;
} JobHandle;

typedef struct JobSystemConfig {
    uint32_t worker_count;
    size_t queue_capacity;
} JobSystemConfig;

ENGINE_NODISCARD EngineResult job_system_create(
    Allocator *allocator,
    const JobSystemConfig *config,
    JobSystem **out_system);

void job_system_destroy(JobSystem **system);

ENGINE_NODISCARD EngineResult job_system_submit(
    JobSystem *system,
    JobFn fn,
    void *user_data,
    JobHandle *out_handle);

ENGINE_NODISCARD EngineResult job_system_dispatch(
    JobSystem *system,
    uint32_t job_count,
    uint32_t group_size,
    JobDispatchFn fn,
    void *user_data,
    JobHandle *out_handle);

ENGINE_NODISCARD EngineResult job_system_step_worker(
    JobSystem *system,
    uint32_t worker_index,
    bool *out_did_work);

ENGINE_NODISCARD EngineResult job_system_wait_idle(JobSystem *system);

bool job_system_is_complete(const JobSystem *system, JobHandle handle);

size_t job_system_get_pending_count(const JobSystem *system);

uint64_t job_system_get_completed_count(const JobSystem *system);

uint32_t job_system_get_worker_count(const JobSystem *system);

uint64_t job_system_get_worker_executed_count(
    const JobSystem *system,
    uint32_t worker_index);

#endif
