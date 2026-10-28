#include "ecs/ecs_scheduler.h"
#include <string.h>

EngineResult ecs_scheduler_init(
    EcsScheduler *scheduler,
    Allocator *allocator,
    size_t initial_cmd_capacity)
{
    if (scheduler == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    scheduler->allocator = allocator;
    scheduler->system_count = ECS_COUNT_ZERO;

    return ecs_command_buffer_init(&scheduler->cmd_buffer, allocator, initial_cmd_capacity);
}

void ecs_scheduler_cleanup(EcsScheduler *scheduler)
{
    if (scheduler == NULL) {
        return;
    }
    ecs_command_buffer_cleanup(&scheduler->cmd_buffer);
    scheduler->system_count = ECS_COUNT_ZERO;
    scheduler->allocator = NULL;
}

EngineResult ecs_scheduler_register_system(
    EcsScheduler *scheduler,
    const EcsSystemDesc *desc)
{
    if (scheduler == NULL || desc == NULL || desc->system_fn == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if ((uint32_t)desc->phase >= (uint32_t)ECS_PHASE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (scheduler->system_count >= ECS_MAX_SYSTEMS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    size_t insert_pos = ECS_COUNT_ZERO;
    while (insert_pos < scheduler->system_count) {
        const EcsSystemDesc *existing = &scheduler->systems[insert_pos];
        if (desc->phase < existing->phase) {
            break;
        }
        if (desc->phase == existing->phase && desc->order_in_phase < existing->order_in_phase) {
            break;
        }
        insert_pos += ECS_STEP_ONE;
    }

    for (size_t i = scheduler->system_count; i > insert_pos; i -= ECS_STEP_ONE) {
        scheduler->systems[i] = scheduler->systems[i - ECS_STEP_ONE];
    }

    scheduler->systems[insert_pos] = *desc;
    scheduler->system_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_scheduler_run_phase(
    EcsScheduler *scheduler,
    EcsWorld *world,
    EcsPhase phase)
{
    if (scheduler == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if ((uint32_t)phase >= (uint32_t)ECS_PHASE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (size_t i = ECS_COUNT_ZERO; i < scheduler->system_count; i += ECS_STEP_ONE) {
        if (scheduler->systems[i].phase == phase) {
            scheduler->systems[i].system_fn(world, &scheduler->cmd_buffer, scheduler->systems[i].user_data);
        }
    }

    return ecs_command_buffer_flush(&scheduler->cmd_buffer, world);
}

size_t ecs_scheduler_system_count(const EcsScheduler *scheduler)
{
    if (scheduler == NULL) {
        return ECS_COUNT_ZERO;
    }
    return scheduler->system_count;
}
