#include "scene/scene_serializer.h"
#include <string.h>

typedef struct BufferWriter {
    uint8_t *data;
    size_t size;
    size_t capacity;
    Allocator *allocator;
} BufferWriter;

static EngineResult buffer_writer_write(BufferWriter *w, const void *src, size_t bytes)
{
    if (w->size + bytes > w->capacity) {
        size_t new_cap = (w->capacity == SCENE_COUNT_ZERO)
            ? SCENE_DEFAULT_BUFFER_CAPACITY : w->capacity * SCENE_BUFFER_GROWTH_FACTOR;
        while (new_cap < w->size + bytes) {
            new_cap *= SCENE_BUFFER_GROWTH_FACTOR;
        }
        uint8_t *new_data = NULL;
        EngineResult res = allocator_alloc(
            w->allocator, new_cap, SCENE_SCRATCH_ALIGNMENT, (void **)&new_data);
        if (res != ENGINE_RESULT_OK || new_data == NULL) {
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }
        if (w->data != NULL && w->size > SCENE_COUNT_ZERO) {
            memcpy(new_data, w->data, w->size);
            engine_result_ignore(allocator_free(w->allocator, w->data, w->capacity));
        }
        w->data = new_data;
        w->capacity = new_cap;
    }
    memcpy(w->data + w->size, src, bytes);
    w->size += bytes;
    return ENGINE_RESULT_OK;
}

static uint32_t find_local_id(const EntityId *list, size_t count, EntityId target)
{
    for (size_t k = SCENE_INDEX_ZERO; k < count; k += SCENE_STEP_ONE) {
        if (entity_id_equal(list[k], target)) {
            return (uint32_t)k;
        }
    }
    return SCENE_LOCAL_ID_INVALID;
}

EngineResult scene_serializer_save_to_buffer(
    const EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const SceneSerializeOptions *options,
    Allocator *allocator,
    void **out_buffer,
    size_t *out_size)
{
    if (world == NULL || reflection == NULL || allocator == NULL || out_buffer == NULL || out_size == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t active_count = world->entity_pool.active_count;
    SceneHeader header = {0};
    memcpy(header.magic, SCENE_MAGIC, SCENE_MAGIC_LEN);
    header.version = (options != NULL && options->schema_version != SCENE_COUNT_ZERO)
        ? options->schema_version : SCENE_FORMAT_VERSION;
    if (options != NULL && options->scene_name != NULL) {
        scene_string_copy(header.scene_name, SCENE_MAX_NAME_LENGTH, options->scene_name);
    }
    header.entity_count = (uint32_t)active_count;
    BufferWriter writer = {0};
    writer.allocator = allocator;
    EngineResult res = buffer_writer_write(&writer, &header, sizeof(SceneHeader));
    if (res != ENGINE_RESULT_OK) {
        if (writer.data != NULL) {
            engine_result_ignore(allocator_free(allocator, writer.data, writer.capacity));
        }
        return res;
    }
    if (active_count > SCENE_COUNT_ZERO) {
        size_t ent_alloc_bytes = active_count * sizeof(EntityId);
        EntityId *alive_entities = NULL;
        res = allocator_alloc(allocator, ent_alloc_bytes, _Alignof(EntityId), (void **)&alive_entities);
        if (res != ENGINE_RESULT_OK || alive_entities == NULL) {
            if (writer.data != NULL) {
                engine_result_ignore(allocator_free(allocator, writer.data, writer.capacity));
            }
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }
        size_t collected = SCENE_COUNT_ZERO;
        for (size_t i = SCENE_INDEX_ZERO; i < world->entity_pool.capacity; i += SCENE_STEP_ONE) {
            if (world->entity_pool.alive_flags[i] == ECS_FLAG_ALIVE) {
                alive_entities[collected].index = (uint32_t)i;
                alive_entities[collected].generation = world->entity_pool.generations[i];
                collected += SCENE_STEP_ONE;
            }
        }
        for (size_t i = SCENE_INDEX_ZERO; i < collected; i += SCENE_STEP_ONE) {
            EntityId ent = alive_entities[i];
            uint32_t local_id = (uint32_t)i;
            buffer_writer_write(&writer, &local_id, sizeof(uint32_t));
            uint32_t ent_comp_count = SCENE_COUNT_ZERO;
            for (size_t r = SCENE_INDEX_ZERO; r < reflection->count; r += SCENE_STEP_ONE) {
                if (ecs_world_has(world, ent, reflection->type_ids[r])) {
                    ent_comp_count += SCENE_COUNT_ONE;
                }
            }
            buffer_writer_write(&writer, &ent_comp_count, sizeof(uint32_t));
            for (size_t r = SCENE_INDEX_ZERO; r < reflection->count; r += SCENE_STEP_ONE) {
                ComponentTypeId tid = reflection->type_ids[r];
                if (!ecs_world_has(world, ent, tid)) {
                    continue;
                }
                const ComponentReflectionDesc *desc = &reflection->descriptors[r];
                const void *comp_data = ecs_world_get(world, ent, tid);
                char tname_buf[SCENE_MAX_TYPE_NAME_LENGTH] = {0};
                scene_string_copy(tname_buf, SCENE_MAX_TYPE_NAME_LENGTH, desc->component_type_name);
                buffer_writer_write(&writer, tname_buf, SCENE_MAX_TYPE_NAME_LENGTH);
                uint32_t s_ver = desc->schema_version;
                buffer_writer_write(&writer, &s_ver, sizeof(uint32_t));
                uint32_t p_size = (uint32_t)desc->component_size_bytes;
                buffer_writer_write(&writer, &p_size, sizeof(uint32_t));
                uint8_t scratch[SCENE_SCRATCH_PAYLOAD_SIZE] = {0};
                if (p_size <= sizeof(scratch)) {
                    memcpy(scratch, comp_data, p_size);
                    for (size_t f = SCENE_INDEX_ZERO; f < desc->field_count; f += SCENE_STEP_ONE) {
                        const PropertyFieldDesc *fd = &desc->fields[f];
                        if (fd->field_kind == PROPERTY_FIELD_ENTITY_REF) {
                            EntityId ref = *(const EntityId *)(scratch + fd->byte_offset);
                            *(uint32_t *)(scratch + fd->byte_offset) = find_local_id(alive_entities, collected, ref);
                        }
                    }
                    buffer_writer_write(&writer, scratch, p_size);
                } else {
                    buffer_writer_write(&writer, comp_data, p_size);
                }
            }
        }
        engine_result_ignore(allocator_free(allocator, alive_entities, ent_alloc_bytes));
    }
    uint8_t *exact_buf = NULL;
    res = allocator_alloc(allocator, writer.size, SCENE_SCRATCH_ALIGNMENT, (void **)&exact_buf);
    if (res != ENGINE_RESULT_OK || exact_buf == NULL) {
        if (writer.data != NULL) {
            engine_result_ignore(allocator_free(allocator, writer.data, writer.capacity));
        }
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    memcpy(exact_buf, writer.data, writer.size);
    engine_result_ignore(allocator_free(allocator, writer.data, writer.capacity));
    *out_buffer = exact_buf;
    *out_size = writer.size;
    return ENGINE_RESULT_OK;
}

EngineResult scene_serializer_load_from_buffer(
    EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const void *buffer,
    size_t size,
    Allocator *scratch_allocator)
{
    if (world == NULL || reflection == NULL || buffer == NULL || scratch_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (size < sizeof(SceneHeader)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SceneHeader header = {0};
    memcpy(&header, buffer, sizeof(SceneHeader));
    if (memcmp(header.magic, SCENE_MAGIC, SCENE_MAGIC_LEN) != SCENE_MEMCMP_EQUAL || header.version != SCENE_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (header.entity_count == SCENE_COUNT_ZERO) {
        return ENGINE_RESULT_OK;
    }

    size_t remap_bytes = header.entity_count * sizeof(EntityId);
    EntityId *remap = NULL;
    EngineResult res = allocator_alloc(scratch_allocator, remap_bytes, _Alignof(EntityId), (void **)&remap);
    if (res != ENGINE_RESULT_OK || remap == NULL) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    for (uint32_t i = SCENE_INDEX_ZERO; i < header.entity_count; i += SCENE_STEP_ONE) {
        res = ecs_world_spawn(world, &remap[i]);
        if (res != ENGINE_RESULT_OK) {
            engine_result_ignore(allocator_free(scratch_allocator, remap, remap_bytes));
            return res;
        }
    }

    const uint8_t *cur = (const uint8_t *)buffer + sizeof(SceneHeader);
    const uint8_t *end = (const uint8_t *)buffer + size;
    for (uint32_t i = SCENE_INDEX_ZERO; i < header.entity_count; i += SCENE_STEP_ONE) {
        if (cur + sizeof(uint32_t) * SCENE_U32_PAIR > end) {
            break;
        }
        uint32_t local_id = *(const uint32_t *)cur;
        cur += sizeof(uint32_t);
        uint32_t comp_count = *(const uint32_t *)cur;
        cur += sizeof(uint32_t);

        for (uint32_t c = SCENE_INDEX_ZERO; c < comp_count; c += SCENE_STEP_ONE) {
            if (cur + SCENE_MAX_TYPE_NAME_LENGTH + sizeof(uint32_t) * SCENE_U32_PAIR > end) {
                break;
            }
            char tname[SCENE_MAX_TYPE_NAME_LENGTH] = {0};
            memcpy(tname, cur, SCENE_MAX_TYPE_NAME_LENGTH);
            cur += SCENE_MAX_TYPE_NAME_LENGTH;

            uint32_t s_ver = *(const uint32_t *)cur;
            cur += sizeof(uint32_t);
            uint32_t p_size = *(const uint32_t *)cur;
            cur += sizeof(uint32_t);
            if (cur + p_size > end) {
                break;
            }

            const ComponentReflectionDesc *desc = property_reflection_find_by_name(reflection, tname);
            ComponentTypeId tid = property_reflection_find_type_id_by_name(reflection, tname);

            if (desc != NULL && desc->schema_version == s_ver &&
                desc->component_size_bytes == p_size && tid != ECS_INVALID_COMPONENT_TYPE_ID) {
                uint8_t scratch[SCENE_SCRATCH_PAYLOAD_SIZE] = {0};
                if (p_size <= sizeof(scratch)) {
                    memcpy(scratch, cur, p_size);
                    for (size_t f = SCENE_INDEX_ZERO; f < desc->field_count; f += SCENE_STEP_ONE) {
                        const PropertyFieldDesc *fd = &desc->fields[f];
                        if (fd->field_kind == PROPERTY_FIELD_ENTITY_REF) {
                            uint32_t old_local = *(const uint32_t *)(scratch + fd->byte_offset);
                            EntityId resolved = ENTITY_ID_INVALID;
                            if (old_local != SCENE_LOCAL_ID_INVALID && old_local < header.entity_count) {
                                resolved = remap[old_local];
                            }
                            *(EntityId *)(scratch + fd->byte_offset) = resolved;
                        }
                    }
                    if (local_id < header.entity_count) {
                        engine_result_ignore(ecs_world_attach(world, remap[local_id], tid, scratch));
                    }
                }
            }
            cur += p_size;
        }
    }

    engine_result_ignore(allocator_free(scratch_allocator, remap, remap_bytes));
    return ENGINE_RESULT_OK;
}

EngineResult scene_serializer_save_to_vfs(
    const EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    const SceneSerializeOptions *options,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator)
{
    if (vfs == NULL || vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    void *buffer = NULL;
    size_t size = SCENE_COUNT_ZERO;
    EngineResult res = scene_serializer_save_to_buffer(
        world, reflection, options, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    ByteSpan span = byte_span_from_parts((const uint8_t *)buffer, size);
    StringView uri = string_view_from_cstr(vfs_path);
    res = vfs_context_write_atomic(vfs, uri, span);
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}

EngineResult scene_serializer_load_from_vfs(
    EcsWorld *world,
    const PropertyReflectionRegistry *reflection,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator)
{
    if (vfs == NULL || vfs_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint8_t *buffer = NULL;
    size_t size = SCENE_COUNT_ZERO;
    StringView uri = string_view_from_cstr(vfs_path);
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = scene_serializer_load_from_buffer(world, reflection, buffer, size, scratch_allocator);
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}
