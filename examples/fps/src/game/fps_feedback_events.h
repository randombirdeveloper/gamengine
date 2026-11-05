#ifndef GAME_FPS_FEEDBACK_EVENTS_H
#define GAME_FPS_FEEDBACK_EVENTS_H

#include "core/compiler_attributes.h"
#include "game/fps_defs.h"
#include "math/vec3.h"
#include "vfs/vfs_context.h"

typedef enum FpsFeedbackKind {
    FPS_FEEDBACK_AUDIO,
    FPS_FEEDBACK_SHOT,
    FPS_FEEDBACK_IMPACT,
    FPS_FEEDBACK_DAMAGE,
    FPS_FEEDBACK_MAGAZINE_DROP,
    FPS_FEEDBACK_KIND_COUNT
} FpsFeedbackKind;

typedef enum FpsFeedbackConsumer {
    FPS_FEEDBACK_CONSUMER_AUDIO,
    FPS_FEEDBACK_CONSUMER_VFX,
    FPS_FEEDBACK_CONSUMER_HUD,
    FPS_FEEDBACK_CONSUMER_COUNT
} FpsFeedbackConsumer;

typedef struct FpsObjectRef {
    uint32_t kind;
    uint32_t index;
    uint32_t generation;
    uint32_t session;
} FpsObjectRef;

typedef struct FpsFeedbackEvent {
    uint64_t sequence;
    uint64_t tick;
    uint64_t shot_id;
    uint32_t session;
    FpsFeedbackKind kind;
    uint32_t audio_event;
    uint32_t weapon;
    FpsObjectRef target;
    Vec3 position;
    Vec3 origin;
    Vec3 normal;
    uint32_t material;
    uint32_t damage;
    uint32_t health;
    bool killed;
    bool is_headshot;
} FpsFeedbackEvent;

typedef struct FpsFeedbackConfig {
    size_t capacity;
    size_t per_tick;
    size_t buffered_ticks;
} FpsFeedbackConfig;

typedef struct FpsFeedbackStream FpsFeedbackStream;

typedef struct FpsFeedbackBatch {
    uint64_t tick;
    uint32_t session;
    size_t event_count;
} FpsFeedbackBatch;

typedef struct FpsFeedbackWriter {
    FpsFeedbackStream *stream;
    FpsFeedbackBatch batch;
    size_t remaining;
} FpsFeedbackWriter;

ENGINE_NODISCARD EngineResult fps_feedback_config_load(Allocator *allocator, VfsContext *vfs, FpsFeedbackConfig *out_config);
ENGINE_NODISCARD EngineResult fps_feedback_create(Allocator *allocator, const FpsFeedbackConfig *config, FpsFeedbackStream **out_stream);
ENGINE_NODISCARD EngineResult fps_feedback_destroy(FpsFeedbackStream *stream);
ENGINE_NODISCARD EngineResult fps_feedback_reset(FpsFeedbackStream *stream, uint32_t session);
ENGINE_NODISCARD EngineResult fps_feedback_begin(FpsFeedbackStream *stream, const FpsFeedbackBatch *batch, FpsFeedbackWriter *out_writer);
ENGINE_NODISCARD EngineResult fps_feedback_writer_validate(const FpsFeedbackWriter *writer, uint32_t session, uint64_t tick, size_t minimum_events);
ENGINE_NODISCARD EngineResult fps_feedback_emit(FpsFeedbackWriter *writer, const FpsFeedbackEvent *event);
ENGINE_NODISCARD EngineResult fps_feedback_emit_audio(FpsFeedbackWriter *writer, uint32_t audio_event, Vec3 position);
ENGINE_NODISCARD EngineResult fps_feedback_emit_mag_drop(FpsFeedbackWriter *writer, uint32_t weapon_type, Vec3 position, Vec3 velocity);
ENGINE_NODISCARD EngineResult fps_feedback_next(FpsFeedbackStream *stream, FpsFeedbackConsumer consumer, FpsFeedbackEvent *out_event, bool *out_has_event);

#endif
