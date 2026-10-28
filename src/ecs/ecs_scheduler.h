#ifndef ECS_ECS_SCHEDULER_H
#define ECS_ECS_SCHEDULER_H

#include "ecs/ecs_defs.h"
#include "ecs/ecs_world.h"
#include "ecs/ecs_command_buffer.h"

typedef void (*EcsSystemFn)(EcsWorld *world, EcsCommandBuffer *cmd, void *user_data);

typedef struct EcsSystemDesc {
    const char *name;
    EcsSystemFn system_fn;
    void *user_data;
    EcsPhase phase;
    uint32_t order_in_phase;
} EcsSystemDesc;

typedef struct EcsScheduler {
    EcsSystemDesc systems[ECS_MAX_SYSTEMS];
    size_t system_count;
    EcsCommandBuffer cmd_buffer;
    Allocator *allocator;
} EcsScheduler;

ENGINE_NODISCARD EngineResult ecs_scheduler_init(
    EcsScheduler *scheduler,
    Allocator *allocator,
    size_t initial_cmd_capacity);

void ecs_scheduler_cleanup(EcsScheduler *scheduler);

ENGINE_NODISCARD EngineResult ecs_scheduler_register_system(
    EcsScheduler *scheduler,
    const EcsSystemDesc *desc);

ENGINE_NODISCARD EngineResult ecs_scheduler_run_phase(
    EcsScheduler *scheduler,
    EcsWorld *world,
    EcsPhase phase);

size_t ecs_scheduler_system_count(const EcsScheduler *scheduler);

#endif
