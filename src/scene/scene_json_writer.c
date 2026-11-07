#include "scene/scene_json_writer.h"
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "core/string_view.h"
#include "memory/memory_defs.h"

typedef struct JsonBuffer {
    char *data;
    size_t length;
    size_t capacity;
    Allocator *allocator;
    bool failed;
} JsonBuffer;

static void json_buf_append(JsonBuffer *b, const char *str, size_t str_len)
{
    if (b == NULL || b->failed || str == NULL || str_len == SIZE_ZERO) { return; }
    if (b->length + str_len + SIZE_ONE > b->capacity) {
        size_t new_cap = (b->capacity == SIZE_ZERO) ? SCENE_WRITER_INITIAL_CAPACITY :
            b->capacity * SCENE_WRITER_GROWTH_FACTOR;
        while (new_cap < b->length + str_len + SIZE_ONE) {
            new_cap *= SCENE_WRITER_GROWTH_FACTOR;
        }
        char *new_data = NULL;
        EngineResult res = allocator_alloc(b->allocator, new_cap, SCENE_WRITER_SCRATCH_ALIGN, (void **)&new_data);
        if (res != ENGINE_RESULT_OK || new_data == NULL) {
            b->failed = true;
            return;
        }
        if (b->data != NULL && b->length > SIZE_ZERO) {
            memcpy(new_data, b->data, b->length);
            engine_result_ignore(allocator_free(b->allocator, b->data, b->capacity));
        }
        b->data = new_data;
        b->capacity = new_cap;
    }
    memcpy(b->data + b->length, str, str_len);
    b->length += str_len;
    b->data[b->length] = CHAR_NULL_TERMINATOR;
}

static void json_buf_append_cstr(JsonBuffer *b, const char *str)
{
    if (str != NULL) { json_buf_append(b, str, strlen(str)); }
}

static void json_buf_append_u32(JsonBuffer *b, uint32_t val)
{
    char tmp[SCENE_WRITER_TEMP_BUF_SIZE] = {0};
    int written = snprintf(tmp, sizeof(tmp), SCENE_WRITER_FMT_U32, val);
    if (written > I32_ZERO) { json_buf_append(b, tmp, (size_t)written); }
}

#include "math/transform3d.h"

static ComponentTypeId writer_find_comp_id(const EcsWorld *ecs, const char *name)
{
    if (ecs == NULL || name == NULL) { return ECS_INVALID_COMPONENT_TYPE_ID; }
    for (size_t t = SIZE_ZERO; t < ecs->component_count; t += SIZE_ONE) {
        if (ecs->component_registered[t] && ecs->descriptors[t].name != NULL &&
            strcmp(ecs->descriptors[t].name, name) == I32_ZERO) {
            return (ComponentTypeId)t;
        }
    }
    return ECS_INVALID_COMPONENT_TYPE_ID;
}

static void writer_append_reflected_comp(JsonBuffer *buf, const ComponentReflectionDesc *desc, const uint8_t *cdata)
{
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_OPEN);
    json_buf_append_cstr(buf, desc->component_type_name);
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_MID);
    uint32_t fields_written = U32_ZERO;
    if (desc->field_count == SIZE_ZERO &&
        strcmp(desc->component_type_name, SCENE_COMPONENT_TRANSFORM3D_NAME) == I32_ZERO &&
        desc->component_size_bytes == sizeof(Transform3D)) {
        const Transform3D *tf = (const Transform3D *)cdata;
        char tf_buf[SCENE_WRITER_TF_BUF_SIZE] = {0};
        int w = snprintf(tf_buf, sizeof(tf_buf), SCENE_WRITER_TF_FMT,
            (double)tf->position.x, (double)tf->position.y, (double)tf->position.z,
            (double)tf->scale.x, (double)tf->scale.y, (double)tf->scale.z);
        if (w > I32_ZERO) { json_buf_append(buf, tf_buf, (size_t)w); fields_written += U32_ONE; }
    }
    for (size_t f = SIZE_ZERO; f < desc->field_count; f += SIZE_ONE) {
        const PropertyFieldDesc *fd = &desc->fields[f];
        if (fd->field_name == NULL || fd->byte_offset + fd->byte_size > desc->component_size_bytes) { continue; }
        char val_buf[SCENE_WRITER_TEMP_BUF_SIZE] = {0};
        int vw = I32_ZERO;
        if (fd->field_kind == PROPERTY_FIELD_FLOAT32 && fd->byte_size == sizeof(float)) {
            float fv = FLOAT_ZERO; memcpy(&fv, cdata + fd->byte_offset, sizeof(float));
            vw = snprintf(val_buf, sizeof(val_buf), SCENE_WRITER_FMT_F32, (double)fv);
        } else if (fd->field_kind == PROPERTY_FIELD_BOOL && fd->byte_size == sizeof(bool)) {
            bool bv = false; memcpy(&bv, cdata + fd->byte_offset, sizeof(bool));
            const char *bstr = bv ? SCENE_WRITER_STR_TRUE : SCENE_WRITER_STR_FALSE;
            size_t blen = strlen(bstr);
            memcpy(val_buf, bstr, blen);
            vw = (int)blen;
        } else if (fd->field_kind == PROPERTY_FIELD_INT32 && fd->byte_size == sizeof(int32_t)) {
            int32_t iv = I32_ZERO; memcpy(&iv, cdata + fd->byte_offset, sizeof(int32_t));
            vw = snprintf(val_buf, sizeof(val_buf), SCENE_WRITER_FMT_I32, (int)iv);
        } else if (fd->byte_size == sizeof(uint32_t)) {
            uint32_t uv = U32_ZERO; memcpy(&uv, cdata + fd->byte_offset, sizeof(uint32_t));
            vw = snprintf(val_buf, sizeof(val_buf), SCENE_WRITER_FMT_U32, uv);
        }
        if (vw > I32_ZERO) {
            if (fields_written > U32_ZERO) { json_buf_append_cstr(buf, SCENE_WRITER_FIELD_SEP); }
            json_buf_append_cstr(buf, SCENE_WRITER_KEY_OPEN);
            json_buf_append_cstr(buf, fd->field_name);
            json_buf_append_cstr(buf, SCENE_WRITER_KEY_SEP);
            json_buf_append(buf, val_buf, (size_t)vw);
            fields_written += U32_ONE;
        }
    }
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_CLOSE);
}

static void writer_append_opaque_comp(JsonBuffer *buf, const SceneOpaqueComponentEntry *op)
{
    const char *d = op->json_data;
    size_t len = op->json_len;
    if (len >= (size_t)U32_TWO && d[SIZE_ZERO] == SCENE_WRITER_CHAR_LBRACE && d[len - SIZE_ONE] == SCENE_WRITER_CHAR_RBRACE) {
        d += SIZE_ONE; len -= (size_t)U32_TWO;
    }
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_OPEN);
    json_buf_append_cstr(buf, op->type_name);
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_MID);
    json_buf_append(buf, d, len);
    json_buf_append_cstr(buf, SCENE_WRITER_TYPE_CLOSE);
}

EngineResult scene_json_writer_write_buffer(
    const EcsWorld *ecs, const PropertyReflectionRegistry *reflection,
    const SceneOpaqueComponentStore *opaque_store, const SceneSaveOptions *options,
    Allocator *allocator, char **out_json, size_t *out_len)
{
    if (allocator == NULL || out_json == NULL || out_len == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_json = NULL;
    *out_len = SIZE_ZERO;

    uint32_t ver = (options != NULL && options->schema_version != U32_ZERO) ?
        options->schema_version : SCENE_WRITER_DEFAULT_SCHEMA_VERSION;
    const char *scene_id = (options != NULL && options->scene_id != NULL) ?
        options->scene_id : SCENE_WRITER_DEFAULT_SCENE_ID;

    JsonBuffer buf = {.allocator = allocator};
    json_buf_append_cstr(&buf, SCENE_WRITER_PFX_SCHEMA);
    json_buf_append_u32(&buf, ver);
    json_buf_append_cstr(&buf, SCENE_WRITER_PFX_SCENE_ID);
    json_buf_append_cstr(&buf, scene_id);
    json_buf_append_cstr(&buf, SCENE_WRITER_PFX_ENTITIES);

    EntityId alive_ents[SCENE_WRITER_MAX_ENTITIES] = {0};
    uint32_t entity_count = U32_ZERO;
    if (ecs != NULL && ecs->entity_pool.alive_flags != NULL) {
        for (size_t s = SIZE_ZERO; s < ecs->entity_pool.capacity && entity_count < (uint32_t)SCENE_WRITER_MAX_ENTITIES; s += SIZE_ONE) {
            if (ecs->entity_pool.alive_flags[s] == ECS_FLAG_ALIVE) {
                alive_ents[entity_count].index = (uint32_t)s;
                alive_ents[entity_count].generation = ecs->entity_pool.generations[s];
                entity_count += U32_ONE;
            }
        }
    }
    ComponentTypeId hier_tid = writer_find_comp_id(ecs, SCENE_COMPONENT_HIERARCHY_NAME);
    uint32_t entities_written = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < entity_count; i += U32_ONE) {
        EntityId ent = alive_ents[i];
        uint32_t parent_local = U32_ZERO;
        if (hier_tid != ECS_INVALID_COMPONENT_TYPE_ID) {
            const HierarchyComponent *hc = (const HierarchyComponent *)ecs_world_get(ecs, ent, hier_tid);
            if (hc != NULL && entity_id_is_valid(hc->parent)) {
                for (uint32_t p = U32_ZERO; p < entity_count; p += U32_ONE) {
                    if (entity_id_equal(alive_ents[p], hc->parent)) { parent_local = p + U32_ONE; break; }
                }
            }
        }
        if (entities_written > U32_ZERO) { json_buf_append_cstr(&buf, SCENE_WRITER_COMMA_NL); }
        json_buf_append_cstr(&buf, SCENE_WRITER_ENTITY_OPEN);
        json_buf_append_u32(&buf, i + U32_ONE);
        json_buf_append_cstr(&buf, SCENE_WRITER_PARENT_PART);
        json_buf_append_u32(&buf, parent_local);
        json_buf_append_cstr(&buf, SCENE_WRITER_COMP_OPEN);

        uint32_t comp_written = U32_ZERO;
        if (reflection != NULL && ecs != NULL) {
            for (size_t r = SIZE_ZERO; r < reflection->count; r += SIZE_ONE) {
                ComponentTypeId tid = reflection->type_ids[r];
                const ComponentReflectionDesc *desc = &reflection->descriptors[r];
                if (tid == hier_tid || desc->component_type_name == NULL || !ecs_world_has(ecs, ent, tid)) { continue; }
                const uint8_t *cdata = (const uint8_t *)ecs_world_get(ecs, ent, tid);
                if (cdata == NULL) { continue; }
                if (comp_written > U32_ZERO) { json_buf_append_cstr(&buf, SCENE_WRITER_COMMA_NL); }
                writer_append_reflected_comp(&buf, desc, cdata);
                comp_written += U32_ONE;
            }
        }
        if (opaque_store != NULL) {
            uint32_t match_idx = U32_ZERO;
            const SceneOpaqueComponentEntry *op = scene_opaque_store_find_by_entity(opaque_store, i + U32_ONE, match_idx);
            while (op != NULL) {
                if (comp_written > U32_ZERO) { json_buf_append_cstr(&buf, SCENE_WRITER_COMMA_NL); }
                writer_append_opaque_comp(&buf, op);
                comp_written += U32_ONE;
                match_idx += U32_ONE;
                op = scene_opaque_store_find_by_entity(opaque_store, i + U32_ONE, match_idx);
            }
        }
        json_buf_append_cstr(&buf, SCENE_WRITER_NL);
        json_buf_append_cstr(&buf, SCENE_WRITER_COMP_CLOSE);
        entities_written += U32_ONE;
    }

    if (entity_count == U32_ZERO && opaque_store != NULL && scene_opaque_store_count(opaque_store) > U32_ZERO) {
        uint32_t op_count = scene_opaque_store_count(opaque_store);
        for (uint32_t j = U32_ZERO; j < op_count; j += U32_ONE) {
            const SceneOpaqueComponentEntry *op = scene_opaque_store_get(opaque_store, j);
            if (op == NULL) { continue; }
            if (entities_written > U32_ZERO) { json_buf_append_cstr(&buf, SCENE_WRITER_COMMA_NL); }
            json_buf_append_cstr(&buf, SCENE_WRITER_ENTITY_OPEN);
            json_buf_append_u32(&buf, op->entity_local_id);
            json_buf_append_cstr(&buf, SCENE_WRITER_PARENT_PART);
            json_buf_append_u32(&buf, U32_ZERO);
            json_buf_append_cstr(&buf, SCENE_WRITER_COMP_OPEN);
            writer_append_opaque_comp(&buf, op);
            json_buf_append_cstr(&buf, SCENE_WRITER_NL);
            json_buf_append_cstr(&buf, SCENE_WRITER_COMP_CLOSE);
            entities_written += U32_ONE;
        }
    }

    json_buf_append_cstr(&buf, SCENE_WRITER_SFX_CLOSE);

    if (buf.failed) {
        if (buf.data != NULL) { engine_result_ignore(allocator_free(allocator, buf.data, buf.capacity)); }
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }

    char *exact = NULL;
    EngineResult ares = allocator_alloc(allocator, buf.length + SIZE_ONE, SCENE_WRITER_SCRATCH_ALIGN, (void **)&exact);
    if (ares != ENGINE_RESULT_OK || exact == NULL) {
        if (buf.data != NULL) { engine_result_ignore(allocator_free(allocator, buf.data, buf.capacity)); }
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    if (buf.data != NULL && buf.length > SIZE_ZERO) {
        memcpy(exact, buf.data, buf.length);
    }
    exact[buf.length] = CHAR_NULL_TERMINATOR;
    if (buf.data != NULL) {
        engine_result_ignore(allocator_free(allocator, buf.data, buf.capacity));
    }

    *out_json = exact;
    *out_len = buf.length;
    return ENGINE_RESULT_OK;
}

EngineResult scene_json_writer_save_vfs(
    const EcsWorld *ecs,
    const PropertyReflectionRegistry *reflection,
    const SceneOpaqueComponentStore *opaque_store,
    const SceneSaveOptions *options,
    VfsContext *vfs,
    const char *vfs_path,
    Allocator *scratch_allocator)
{
    if (vfs == NULL || vfs_path == NULL || scratch_allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    char *json = NULL;
    size_t json_len = SIZE_ZERO;
    EngineResult res = scene_json_writer_write_buffer(ecs, reflection, opaque_store,
        options, scratch_allocator, &json, &json_len);
    if (res != ENGINE_RESULT_OK) { return res; }

    bool backup = (options != NULL) ? options->create_backup : true;
    if (backup) {
        char bak_path[SCENE_WRITER_PATH_MAX] = {0};
        size_t p_len = strlen(vfs_path);
        size_t s_len = strlen(SCENE_WRITER_BAK_SUFFIX);
        if (p_len + s_len < sizeof(bak_path)) {
            memcpy(bak_path, vfs_path, p_len);
            memcpy(bak_path + p_len, SCENE_WRITER_BAK_SUFFIX, s_len);
            uint8_t *old_buf = NULL;
            size_t old_sz = SIZE_ZERO;
            if (vfs_context_read_entire_file(vfs, string_view_from_cstr(vfs_path), scratch_allocator, &old_buf, &old_sz) == ENGINE_RESULT_OK) {
                if (old_buf != NULL) {
                    ByteSpan bak_span = byte_span_from_parts(old_buf, old_sz);
                    engine_result_ignore(vfs_context_write_atomic(vfs, string_view_from_cstr(bak_path), bak_span));
                    engine_result_ignore(allocator_free(scratch_allocator, old_buf, old_sz));
                }
            }
        }
    }

    ByteSpan json_span = byte_span_from_parts((const uint8_t *)json, json_len);
    res = vfs_context_write_atomic(vfs, string_view_from_cstr(vfs_path), json_span);
    engine_result_ignore(allocator_free(scratch_allocator, json, json_len + SIZE_ONE));
    return res;
}
