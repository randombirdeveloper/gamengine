#ifndef DEBUG_REPLAY_SEMANTIC_H
#define DEBUG_REPLAY_SEMANTIC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/replay_semantic_defs.h"
#include "memory/allocator.h"

typedef struct ReplaySemanticAction {
    uint64_t frame_index;
    uint32_t action_id;
    float value_x;
    float value_y;
} ReplaySemanticAction;

typedef struct ReplaySemanticSyncPoint {
    uint64_t frame_index;
    uint64_t state_hash;
} ReplaySemanticSyncPoint;

typedef struct ReplaySemanticHeader {
    char magic[REPLAY_SEMANTIC_MAGIC_LEN];
    uint32_t schema_version;
    uint32_t fixed_hz;
    uint32_t action_count;
    uint32_t sync_count;
    uint64_t project_hash;
    uint64_t module_hash;
    uint64_t scene_hash;
    uint64_t config_hash;
    uint64_t initial_seed;
} ReplaySemanticHeader;

typedef struct ReplaySemanticStream {
    Allocator *allocator;
    ReplaySemanticHeader header;
    ReplaySemanticAction *actions;
    uint32_t action_capacity;
    ReplaySemanticSyncPoint *sync_points;
    uint32_t sync_capacity;
    uint32_t playback_cursor;
} ReplaySemanticStream;

ENGINE_NODISCARD EngineResult replay_semantic_stream_init(
    ReplaySemanticStream *stream,
    Allocator *allocator,
    uint64_t project_hash,
    uint64_t module_hash,
    uint64_t scene_hash,
    uint64_t config_hash,
    uint64_t initial_seed);

ENGINE_NODISCARD EngineResult replay_semantic_stream_cleanup(
    ReplaySemanticStream *stream);

ENGINE_NODISCARD EngineResult replay_semantic_stream_record_action(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint32_t action_id,
    float val_x,
    float val_y);

ENGINE_NODISCARD EngineResult replay_semantic_stream_record_sync(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint64_t state_hash);

ENGINE_NODISCARD EngineResult replay_semantic_stream_serialize(
    const ReplaySemanticStream *stream,
    Allocator *out_allocator,
    void **out_buf,
    size_t *out_size);

ENGINE_NODISCARD EngineResult replay_semantic_stream_deserialize(
    ReplaySemanticStream *stream,
    Allocator *allocator,
    const void *buf,
    size_t size);

ENGINE_NODISCARD EngineResult replay_semantic_stream_validate_environment(
    const ReplaySemanticStream *stream,
    uint64_t project_hash,
    uint64_t module_hash,
    uint64_t scene_hash,
    uint64_t config_hash);

ENGINE_NODISCARD EngineResult replay_semantic_stream_poll_frame(
    ReplaySemanticStream *stream,
    uint64_t frame_index,
    const ReplaySemanticAction **out_actions,
    uint32_t *out_count);

ENGINE_NODISCARD EngineResult replay_semantic_stream_verify_sync(
    const ReplaySemanticStream *stream,
    uint64_t frame_index,
    uint64_t computed_hash,
    bool *out_matched);

#endif
