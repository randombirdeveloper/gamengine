#ifndef ECS_ECS_COMMAND_BUFFER_H
#define ECS_ECS_COMMAND_BUFFER_H

#include "ecs/ecs_defs.h"
#include "ecs/ecs_world.h"

typedef struct EcsCommandHeader {
    uint8_t kind;
    uint8_t reserved;
    uint16_t data_size;
    EntityId entity;
    ComponentTypeId type_id;
    EntityId *target_out;
} EcsCommandHeader;

typedef struct EcsCommandBuffer {
    uint8_t *buffer;
    size_t capacity;
    size_t size;
    size_t command_count;
    Allocator *allocator;
} EcsCommandBuffer;

ENGINE_NODISCARD EngineResult ecs_command_buffer_init(
    EcsCommandBuffer *cmd,
    Allocator *allocator,
    size_t initial_capacity);

void ecs_command_buffer_cleanup(EcsCommandBuffer *cmd);

void ecs_command_buffer_clear(EcsCommandBuffer *cmd);

ENGINE_NODISCARD EngineResult ecs_command_buffer_spawn(
    EcsCommandBuffer *cmd,
    EntityId *out_entity);

ENGINE_NODISCARD EngineResult ecs_command_buffer_despawn(
    EcsCommandBuffer *cmd,
    EntityId entity);

ENGINE_NODISCARD EngineResult ecs_command_buffer_attach(
    EcsCommandBuffer *cmd,
    EntityId entity,
    ComponentTypeId type_id,
    const void *component_data,
    size_t data_size);

ENGINE_NODISCARD EngineResult ecs_command_buffer_detach(
    EcsCommandBuffer *cmd,
    EntityId entity,
    ComponentTypeId type_id);

ENGINE_NODISCARD EngineResult ecs_command_buffer_flush(
    EcsCommandBuffer *cmd,
    EcsWorld *world);

size_t ecs_command_buffer_count(const EcsCommandBuffer *cmd);

#endif
