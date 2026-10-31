#include "ecs/ecs_command_buffer.h"
#include <string.h>

EngineResult ecs_command_buffer_init(
    EcsCommandBuffer *cmd,
    Allocator *allocator,
    size_t initial_capacity)
{
    if (cmd == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t cap = initial_capacity;
    if (cap == ECS_COUNT_ZERO) {
        cap = ECS_CMD_BUFFER_INITIAL_CAPACITY;
    }

    cmd->allocator = allocator;
    cmd->capacity = cap;
    cmd->size = ECS_COUNT_ZERO;
    cmd->command_count = ECS_COUNT_ZERO;

    void *mem = NULL;
    EngineResult res = allocator_alloc(
        allocator,
        cap,
        ECS_ALIGN_U8,
        &mem);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->buffer = (uint8_t *)mem;

    return ENGINE_RESULT_OK;
}

void ecs_command_buffer_cleanup(EcsCommandBuffer *cmd)
{
    if (cmd == NULL || cmd->allocator == NULL) {
        return;
    }
    if (cmd->buffer != NULL) {
        engine_result_ignore(allocator_free(cmd->allocator, cmd->buffer, cmd->capacity));
        cmd->buffer = NULL;
    }
    cmd->capacity = ECS_COUNT_ZERO;
    cmd->size = ECS_COUNT_ZERO;
    cmd->command_count = ECS_COUNT_ZERO;
    cmd->allocator = NULL;
}

void ecs_command_buffer_clear(EcsCommandBuffer *cmd)
{
    if (cmd != NULL) {
        cmd->size = ECS_COUNT_ZERO;
        cmd->command_count = ECS_COUNT_ZERO;
    }
}

static EngineResult ensure_capacity(EcsCommandBuffer *cmd, size_t needed)
{
    if (needed > (SIZE_MAX - cmd->size)) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    if (cmd->size + needed <= cmd->capacity) {
        return ENGINE_RESULT_OK;
    }

    size_t new_cap = (cmd->capacity + needed) * ECS_GROWTH_FACTOR;
    void *new_buf = NULL;
    EngineResult res = allocator_realloc(
        cmd->allocator,
        cmd->buffer,
        cmd->capacity,
        new_cap,
        ECS_ALIGN_U8,
        &new_buf);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->buffer = (uint8_t *)new_buf;
    cmd->capacity = new_cap;
    return ENGINE_RESULT_OK;
}

EngineResult ecs_command_buffer_spawn(
    EcsCommandBuffer *cmd,
    EntityId *out_entity)
{
    if (cmd == NULL || out_entity == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_entity->index = ECS_INVALID_INDEX;
    out_entity->generation = ECS_INITIAL_GENERATION;
    EngineResult res = ensure_capacity(cmd, sizeof(EcsCommandHeader));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    EcsCommandHeader hdr;
    hdr.kind = (uint8_t)ECS_CMD_SPAWN;
    hdr.reserved = (uint8_t)ECS_FLAG_DEAD;
    hdr.data_size = (uint16_t)ECS_COUNT_ZERO;
    hdr.entity.index = ECS_INVALID_INDEX;
    hdr.entity.generation = ECS_INITIAL_GENERATION;
    hdr.type_id = (ComponentTypeId)ECS_INVALID_INDEX;
    hdr.target_out = out_entity;

    memcpy(cmd->buffer + cmd->size, &hdr, sizeof(EcsCommandHeader));
    cmd->size += sizeof(EcsCommandHeader);
    cmd->command_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_command_buffer_despawn(
    EcsCommandBuffer *cmd,
    EntityId entity)
{
    if (cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = ensure_capacity(cmd, sizeof(EcsCommandHeader));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    EcsCommandHeader hdr;
    hdr.kind = (uint8_t)ECS_CMD_DESPAWN;
    hdr.reserved = (uint8_t)ECS_FLAG_DEAD;
    hdr.data_size = (uint16_t)ECS_COUNT_ZERO;
    hdr.entity = entity;
    hdr.type_id = (ComponentTypeId)ECS_INVALID_INDEX;
    hdr.target_out = NULL;

    memcpy(cmd->buffer + cmd->size, &hdr, sizeof(EcsCommandHeader));
    cmd->size += sizeof(EcsCommandHeader);
    cmd->command_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_command_buffer_attach(
    EcsCommandBuffer *cmd,
    EntityId entity,
    ComponentTypeId type_id,
    const void *component_data,
    size_t data_size)
{
    if (cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t total_needed = sizeof(EcsCommandHeader) + data_size;
    EngineResult res = ensure_capacity(cmd, total_needed);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    EcsCommandHeader hdr;
    hdr.kind = (uint8_t)ECS_CMD_ATTACH;
    hdr.reserved = (uint8_t)ECS_FLAG_DEAD;
    hdr.data_size = (uint16_t)data_size;
    hdr.entity = entity;
    hdr.type_id = type_id;
    hdr.target_out = NULL;

    memcpy(cmd->buffer + cmd->size, &hdr, sizeof(EcsCommandHeader));
    cmd->size += sizeof(EcsCommandHeader);

    if (component_data != NULL && data_size > ECS_COUNT_ZERO) {
        memcpy(cmd->buffer + cmd->size, component_data, data_size);
        cmd->size += data_size;
    }
    cmd->command_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_command_buffer_detach(
    EcsCommandBuffer *cmd,
    EntityId entity,
    ComponentTypeId type_id)
{
    if (cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = ensure_capacity(cmd, sizeof(EcsCommandHeader));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    EcsCommandHeader hdr;
    hdr.kind = (uint8_t)ECS_CMD_DETACH;
    hdr.reserved = (uint8_t)ECS_FLAG_DEAD;
    hdr.data_size = (uint16_t)ECS_COUNT_ZERO;
    hdr.entity = entity;
    hdr.type_id = type_id;
    hdr.target_out = NULL;

    memcpy(cmd->buffer + cmd->size, &hdr, sizeof(EcsCommandHeader));
    cmd->size += sizeof(EcsCommandHeader);
    cmd->command_count += ECS_STEP_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult ecs_command_buffer_flush(
    EcsCommandBuffer *cmd,
    EcsWorld *world)
{
    if (cmd == NULL || world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t offset = ECS_COUNT_ZERO;
    while (offset + sizeof(EcsCommandHeader) <= cmd->size) {
        EcsCommandHeader hdr;
        memcpy(&hdr, cmd->buffer + offset, sizeof(EcsCommandHeader));
        offset += sizeof(EcsCommandHeader);

        void *data = NULL;
        if (hdr.data_size > ECS_COUNT_ZERO) {
            if (offset + hdr.data_size > cmd->size) {
                break;
            }
            data = cmd->buffer + offset;
            offset += hdr.data_size;
        }

        if (hdr.kind == (uint8_t)ECS_CMD_SPAWN && hdr.target_out != NULL) {
            engine_result_ignore(ecs_world_spawn(world, hdr.target_out));
        } else if (hdr.kind == (uint8_t)ECS_CMD_DESPAWN) {
            engine_result_ignore(ecs_world_despawn(world, hdr.entity));
        } else if (hdr.kind == (uint8_t)ECS_CMD_ATTACH) {
            engine_result_ignore(ecs_world_attach(world, hdr.entity, hdr.type_id, data));
        } else if (hdr.kind == (uint8_t)ECS_CMD_DETACH) {
            engine_result_ignore(ecs_world_detach(world, hdr.entity, hdr.type_id));
        }
    }

    ecs_command_buffer_clear(cmd);
    return ENGINE_RESULT_OK;
}

size_t ecs_command_buffer_count(const EcsCommandBuffer *cmd)
{
    if (cmd == NULL) {
        return ECS_COUNT_ZERO;
    }
    return cmd->command_count;
}
