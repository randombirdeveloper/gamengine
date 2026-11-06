#include "debug/replay_semantic.h"
#include <string.h>

EngineResult replay_semantic_stream_init(
    ReplaySemanticStream *stream,
    Allocator *allocator,
    uint64_t project_hash,
    uint64_t module_hash,
    uint64_t scene_hash,
    uint64_t config_hash,
    uint64_t initial_seed)
{
    if (stream == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(stream, (int)REPLAY_U32_ZERO, sizeof(ReplaySemanticStream));
    stream->allocator = allocator;
    memcpy(stream->header.magic, REPLAY_SEMANTIC_MAGIC, (size_t)REPLAY_SEMANTIC_MAGIC_LEN);
    stream->header.schema_version = REPLAY_SEMANTIC_SCHEMA_VERSION;
    stream->header.fixed_hz = REPLAY_SEMANTIC_DEFAULT_HZ;
    stream->header.project_hash = project_hash;
    stream->header.module_hash = module_hash;
    stream->header.scene_hash = scene_hash;
    stream->header.config_hash = config_hash;
    stream->header.initial_seed = initial_seed;

    size_t act_bytes = (size_t)REPLAY_SEMANTIC_INITIAL_CAPACITY * sizeof(ReplaySemanticAction);
    void *act_mem = NULL;
    EngineResult res = allocator_alloc(allocator, act_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &act_mem);
    if (engine_result_is_error(res)) {
        return res;
    }
    stream->actions = (ReplaySemanticAction *)act_mem;
    stream->action_capacity = REPLAY_SEMANTIC_INITIAL_CAPACITY;

    size_t sync_bytes = (size_t)REPLAY_SEMANTIC_INITIAL_CAPACITY * sizeof(ReplaySemanticSyncPoint);
    void *sync_mem = NULL;
    res = allocator_alloc(allocator, sync_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &sync_mem);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, stream->actions, act_bytes));
        stream->actions = NULL;
        return res;
    }
    stream->sync_points = (ReplaySemanticSyncPoint *)sync_mem;
    stream->sync_capacity = REPLAY_SEMANTIC_INITIAL_CAPACITY;
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_cleanup(ReplaySemanticStream *stream)
{
    if (stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->allocator != NULL) {
        if (stream->actions != NULL) {
            size_t act_bytes = (size_t)stream->action_capacity * sizeof(ReplaySemanticAction);
            engine_result_ignore(allocator_free(stream->allocator, stream->actions, act_bytes));
            stream->actions = NULL;
        }
        if (stream->sync_points != NULL) {
            size_t sync_bytes = (size_t)stream->sync_capacity * sizeof(ReplaySemanticSyncPoint);
            engine_result_ignore(allocator_free(stream->allocator, stream->sync_points, sync_bytes));
            stream->sync_points = NULL;
        }
    }
    memset(stream, (int)REPLAY_U32_ZERO, sizeof(ReplaySemanticStream));
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_record_action(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint32_t action_id,
    float val_x,
    float val_y)
{
    if (stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->header.action_count >= stream->action_capacity) {
        uint32_t new_cap = stream->action_capacity * REPLAY_SEMANTIC_GROWTH_FACTOR;
        size_t old_bytes = (size_t)stream->action_capacity * sizeof(ReplaySemanticAction);
        size_t new_bytes = (size_t)new_cap * sizeof(ReplaySemanticAction);
        void *new_mem = NULL;
        EngineResult res = allocator_realloc(
            stream->allocator, stream->actions, old_bytes, new_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &new_mem);
        if (engine_result_is_error(res)) {
            return res;
        }
        stream->actions = (ReplaySemanticAction *)new_mem;
        stream->action_capacity = new_cap;
    }
    uint32_t idx = stream->header.action_count;
    stream->actions[idx].frame_index = frame_index;
    stream->actions[idx].action_id = action_id;
    stream->actions[idx].value_x = val_x;
    stream->actions[idx].value_y = val_y;
    stream->header.action_count += REPLAY_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_record_sync(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint64_t state_hash)
{
    if (stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->header.sync_count >= stream->sync_capacity) {
        uint32_t new_cap = stream->sync_capacity * REPLAY_SEMANTIC_GROWTH_FACTOR;
        size_t old_bytes = (size_t)stream->sync_capacity * sizeof(ReplaySemanticSyncPoint);
        size_t new_bytes = (size_t)new_cap * sizeof(ReplaySemanticSyncPoint);
        void *new_mem = NULL;
        EngineResult res = allocator_realloc(
            stream->allocator, stream->sync_points, old_bytes, new_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &new_mem);
        if (engine_result_is_error(res)) {
            return res;
        }
        stream->sync_points = (ReplaySemanticSyncPoint *)new_mem;
        stream->sync_capacity = new_cap;
    }
    uint32_t idx = stream->header.sync_count;
    stream->sync_points[idx].frame_index = frame_index;
    stream->sync_points[idx].state_hash = state_hash;
    stream->header.sync_count += REPLAY_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_serialize(
    const ReplaySemanticStream *stream,
    Allocator *out_allocator,
    void **out_buf,
    size_t *out_size)
{
    if (stream == NULL || out_allocator == NULL || out_buf == NULL || out_size == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t act_bytes = (size_t)stream->header.action_count * sizeof(ReplaySemanticAction);
    size_t sync_bytes = (size_t)stream->header.sync_count * sizeof(ReplaySemanticSyncPoint);
    size_t total = sizeof(ReplaySemanticHeader) + act_bytes + sync_bytes;

    void *buf = NULL;
    EngineResult res = allocator_alloc(out_allocator, total, (size_t)REPLAY_ALIGN_DEFAULT, &buf);
    if (engine_result_is_error(res)) {
        return res;
    }
    uint8_t *byte_buf = (uint8_t *)buf;
    size_t offset = REPLAY_SZ_ZERO;
    memcpy(byte_buf + offset, &stream->header, sizeof(ReplaySemanticHeader));
    offset += sizeof(ReplaySemanticHeader);
    if (act_bytes > REPLAY_SZ_ZERO) {
        memcpy(byte_buf + offset, stream->actions, act_bytes);
        offset += act_bytes;
    }
    if (sync_bytes > REPLAY_SZ_ZERO) {
        memcpy(byte_buf + offset, stream->sync_points, sync_bytes);
    }
    *out_buf = buf;
    *out_size = total;
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_deserialize(
    ReplaySemanticStream *stream,
    Allocator *allocator,
    const void *buf,
    size_t size)
{
    if (stream == NULL || allocator == NULL || buf == NULL || size < sizeof(ReplaySemanticHeader)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(stream, (int)REPLAY_U32_ZERO, sizeof(ReplaySemanticStream));
    stream->allocator = allocator;
    const uint8_t *ptr = (const uint8_t *)buf;
    memcpy(&stream->header, ptr, sizeof(ReplaySemanticHeader));

    if (memcmp(stream->header.magic, REPLAY_SEMANTIC_MAGIC, (size_t)REPLAY_SEMANTIC_MAGIC_LEN) != REPLAY_MEMCMP_MATCH) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->header.schema_version != REPLAY_SEMANTIC_SCHEMA_VERSION) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t act_bytes = (size_t)stream->header.action_count * sizeof(ReplaySemanticAction);
    size_t sync_bytes = (size_t)stream->header.sync_count * sizeof(ReplaySemanticSyncPoint);
    if (sizeof(ReplaySemanticHeader) + act_bytes + sync_bytes > size) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t offset = sizeof(ReplaySemanticHeader);
    if (stream->header.action_count > REPLAY_U32_ZERO) {
        void *act_mem = NULL;
        EngineResult res = allocator_alloc(allocator, act_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &act_mem);
        if (engine_result_is_error(res)) {
            return res;
        }
        stream->actions = (ReplaySemanticAction *)act_mem;
        memcpy(stream->actions, ptr + offset, act_bytes);
        stream->action_capacity = stream->header.action_count;
        offset += act_bytes;
    }
    if (stream->header.sync_count > REPLAY_U32_ZERO) {
        void *sync_mem = NULL;
        EngineResult res = allocator_alloc(allocator, sync_bytes, (size_t)REPLAY_ALIGN_DEFAULT, &sync_mem);
        if (engine_result_is_error(res)) {
            if (stream->actions != NULL) {
                engine_result_ignore(allocator_free(allocator, stream->actions, act_bytes));
                stream->actions = NULL;
            }
            return res;
        }
        stream->sync_points = (ReplaySemanticSyncPoint *)sync_mem;
        memcpy(stream->sync_points, ptr + offset, sync_bytes);
        stream->sync_capacity = stream->header.sync_count;
    }
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_validate_environment(
    const ReplaySemanticStream *stream,
    uint64_t project_hash,
    uint64_t module_hash,
    uint64_t scene_hash,
    uint64_t config_hash)
{
    if (stream == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (stream->header.project_hash != project_hash ||
        stream->header.module_hash != module_hash ||
        stream->header.scene_hash != scene_hash ||
        stream->header.config_hash != config_hash) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_poll_frame(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    const ReplaySemanticAction **out_actions,
    uint32_t *out_count)
{
    if (stream == NULL || out_actions == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_actions = NULL;
    *out_count = REPLAY_U32_ZERO;

    while (stream->playback_cursor < stream->header.action_count &&
           stream->actions[stream->playback_cursor].frame_index < frame_index) {
        stream->playback_cursor += REPLAY_U32_ONE;
    }
    if (stream->playback_cursor >= stream->header.action_count ||
        stream->actions[stream->playback_cursor].frame_index != frame_index) {
        return ENGINE_RESULT_OK;
    }

    uint32_t start = stream->playback_cursor;
    uint32_t count = REPLAY_U32_ZERO;
    while (stream->playback_cursor < stream->header.action_count &&
           stream->actions[stream->playback_cursor].frame_index == frame_index) {
        count += REPLAY_U32_ONE;
        stream->playback_cursor += REPLAY_U32_ONE;
    }
    *out_actions = &stream->actions[start];
    *out_count = count;
    return ENGINE_RESULT_OK;
}

EngineResult replay_semantic_stream_verify_sync(
    const ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint64_t computed_hash,
    bool *out_matched)
{
    if (stream == NULL || out_matched == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_matched = false;
    for (uint32_t i = REPLAY_U32_ZERO; i < stream->header.sync_count; i += REPLAY_U32_ONE) {
        if (stream->sync_points[i].frame_index == frame_index) {
            *out_matched = (stream->sync_points[i].state_hash == computed_hash);
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
