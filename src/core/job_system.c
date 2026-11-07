#include "core/job_system.h"
#include <string.h>

typedef struct JobEntry {
    JobFn single_fn;
    JobDispatchFn dispatch_fn;
    void *user_data;
    uint64_t job_id;
    uint32_t start_index;
    uint32_t count;
    bool is_dispatch;
} JobEntry;

typedef struct JobWorkerState {
    uint32_t worker_index;
    uint64_t executed_count;
} JobWorkerState;

struct JobSystem {
    Allocator *allocator;
    JobEntry *entries;
    JobWorkerState *workers;
    size_t queue_capacity;
    size_t head;
    size_t tail;
    size_t pending_count;
    uint32_t worker_count;
    uint32_t next_worker_cursor;
    uint64_t next_job_id;
    uint64_t completed_job_id;
    uint64_t completed_count;
};

ENGINE_NODISCARD EngineResult job_system_create(
    Allocator *allocator,
    const JobSystemConfig *config,
    JobSystem **out_system)
{
    if (allocator == NULL || out_system == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_system = NULL;

    uint32_t worker_count = JOB_SYSTEM_DEFAULT_WORKER_COUNT;
    size_t queue_capacity = JOB_SYSTEM_DEFAULT_QUEUE_CAPACITY;
    if (config != NULL) {
        if (config->worker_count == U32_ZERO ||
            config->worker_count > JOB_SYSTEM_MAX_WORKER_COUNT ||
            config->queue_capacity == SIZE_ZERO ||
            config->queue_capacity > JOB_SYSTEM_MAX_QUEUE_CAPACITY) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        worker_count = config->worker_count;
        queue_capacity = config->queue_capacity;
    }

    JobSystem *sys = NULL;
    EngineResult res = allocator_alloc_zeroed(
        allocator, sizeof(JobSystem), JOB_SYSTEM_ALIGN_BYTES, (void **)&sys);
    if (engine_result_is_error(res)) {
        return res;
    }
    sys->allocator = allocator;
    sys->worker_count = worker_count;
    sys->queue_capacity = queue_capacity;
    sys->next_job_id = U64_ONE;

    res = allocator_alloc_array_zeroed(
        allocator,
        queue_capacity,
        sizeof(JobEntry),
        JOB_SYSTEM_ALIGN_BYTES,
        (void **)&sys->entries);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, sys, sizeof(JobSystem)));
        return res;
    }

    res = allocator_alloc_array_zeroed(
        allocator,
        (size_t)worker_count,
        sizeof(JobWorkerState),
        JOB_SYSTEM_ALIGN_BYTES,
        (void **)&sys->workers);
    if (engine_result_is_error(res)) {
        engine_result_ignore(
            allocator_free(allocator, sys->entries, queue_capacity * sizeof(JobEntry)));
        engine_result_ignore(allocator_free(allocator, sys, sizeof(JobSystem)));
        return res;
    }
    for (uint32_t i = U32_ZERO; i < worker_count; ++i) {
        sys->workers[i].worker_index = i;
    }

    *out_system = sys;
    return ENGINE_RESULT_OK;
}

void job_system_destroy(JobSystem **system)
{
    if (system == NULL || *system == NULL) {
        return;
    }
    JobSystem *sys = *system;
    Allocator *alloc = sys->allocator;
    if (sys->workers != NULL) {
        engine_result_ignore(allocator_free(
            alloc,
            sys->workers,
            (size_t)sys->worker_count * sizeof(JobWorkerState)));
    }
    if (sys->entries != NULL) {
        engine_result_ignore(allocator_free(
            alloc,
            sys->entries,
            sys->queue_capacity * sizeof(JobEntry)));
    }
    engine_result_ignore(allocator_free(alloc, sys, sizeof(JobSystem)));
    *system = NULL;
}

ENGINE_NODISCARD EngineResult job_system_submit(
    JobSystem *system,
    JobFn fn,
    void *user_data,
    JobHandle *out_handle)
{
    if (system == NULL || fn == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (system->pending_count >= system->queue_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint64_t job_id = system->next_job_id;
    system->next_job_id += U64_ONE;

    JobEntry *entry = &system->entries[system->tail];
    entry->single_fn = fn;
    entry->dispatch_fn = NULL;
    entry->user_data = user_data;
    entry->job_id = job_id;
    entry->start_index = U32_ZERO;
    entry->count = U32_ONE;
    entry->is_dispatch = false;

    system->tail = (system->tail + SIZE_ONE) % system->queue_capacity;
    system->pending_count += SIZE_ONE;

    if (out_handle != NULL) {
        out_handle->id = job_id;
        out_handle->group_count = U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult job_system_dispatch(
    JobSystem *system,
    uint32_t job_count,
    uint32_t group_size,
    JobDispatchFn fn,
    void *user_data,
    JobHandle *out_handle)
{
    if (system == NULL || fn == NULL || job_count == U32_ZERO || group_size == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    uint32_t group_count = (job_count + group_size - U32_ONE) / group_size;
    if ((size_t)group_count > (system->queue_capacity - system->pending_count)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    uint64_t last_job_id = JOB_HANDLE_INVALID_ID;
    for (uint32_t group = U32_ZERO; group < group_count; ++group) {
        uint32_t start_index = group * group_size;
        uint32_t remaining = job_count - start_index;
        uint32_t batch_count = remaining < group_size ? remaining : group_size;
        uint64_t job_id = system->next_job_id;
        system->next_job_id += U64_ONE;
        last_job_id = job_id;

        JobEntry *entry = &system->entries[system->tail];
        entry->single_fn = NULL;
        entry->dispatch_fn = fn;
        entry->user_data = user_data;
        entry->job_id = job_id;
        entry->start_index = start_index;
        entry->count = batch_count;
        entry->is_dispatch = true;

        system->tail = (system->tail + SIZE_ONE) % system->queue_capacity;
        system->pending_count += SIZE_ONE;
    }

    if (out_handle != NULL) {
        out_handle->id = last_job_id;
        out_handle->group_count = group_count;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult job_system_step_worker(
    JobSystem *system,
    uint32_t worker_index,
    bool *out_did_work)
{
    if (out_did_work != NULL) {
        *out_did_work = false;
    }
    if (system == NULL || worker_index >= system->worker_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (system->pending_count == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }

    JobEntry entry = system->entries[system->head];
    memset(&system->entries[system->head], I32_ZERO, sizeof(JobEntry));
    system->head = (system->head + SIZE_ONE) % system->queue_capacity;
    system->pending_count -= SIZE_ONE;

    if (entry.is_dispatch && entry.dispatch_fn != NULL) {
        entry.dispatch_fn(entry.start_index, entry.count, entry.user_data, worker_index);
    } else if (entry.single_fn != NULL) {
        entry.single_fn(entry.user_data);
    }

    system->workers[worker_index].executed_count += U64_ONE;
    system->completed_count += U64_ONE;
    if (entry.job_id > system->completed_job_id) {
        system->completed_job_id = entry.job_id;
    }
    if (out_did_work != NULL) {
        *out_did_work = true;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult job_system_wait_idle(JobSystem *system)
{
    if (system == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    while (system->pending_count > SIZE_ZERO) {
        uint32_t worker = system->next_worker_cursor % system->worker_count;
        system->next_worker_cursor = (system->next_worker_cursor + U32_ONE) % system->worker_count;
        bool did_work = false;
        EngineResult res = job_system_step_worker(system, worker, &did_work);
        if (engine_result_is_error(res)) {
            return res;
        }
    }
    return ENGINE_RESULT_OK;
}

bool job_system_is_complete(const JobSystem *system, JobHandle handle)
{
    if (system == NULL || handle.id == JOB_HANDLE_INVALID_ID) {
        return false;
    }
    return system->completed_job_id >= handle.id;
}

size_t job_system_get_pending_count(const JobSystem *system)
{
    return system != NULL ? system->pending_count : SIZE_ZERO;
}

uint64_t job_system_get_completed_count(const JobSystem *system)
{
    return system != NULL ? system->completed_count : U64_ZERO;
}

uint32_t job_system_get_worker_count(const JobSystem *system)
{
    return system != NULL ? system->worker_count : U32_ZERO;
}

uint64_t job_system_get_worker_executed_count(
    const JobSystem *system,
    uint32_t worker_index)
{
    if (system == NULL || worker_index >= system->worker_count) {
        return U64_ZERO;
    }
    return system->workers[worker_index].executed_count;
}
