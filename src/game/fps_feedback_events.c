#include "game/fps_feedback_events.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "containers/ring_buffer.h"
#include "core/core_defs.h"
#include "game/fps_feedback_events_defs.h"

struct FpsFeedbackStream {
    Allocator *allocator;
    RingBuffer events;
    uint64_t first_sequence;
    uint64_t next_sequence;
    uint64_t last_tick;
    uint64_t cursors[FPS_FEEDBACK_CONSUMER_COUNT];
    uint32_t session;
};

static EngineResult validate_config(const FpsFeedbackConfig *config)
{
    if (config == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t required = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(config->per_tick, config->buffered_ticks, &required);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (config->per_tick < FPS_FEEDBACK_MIN_TICK_EVENTS || config->buffered_ticks == SIZE_ZERO ||
        config->buffered_ticks > FPS_FEEDBACK_MAX_BUFFERED_TICKS ||
        config->capacity < required || config->capacity > FPS_FEEDBACK_MAX_CAPACITY) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_feedback_config_load(Allocator *allocator, VfsContext *vfs, FpsFeedbackConfig *out_config)
{
    if (allocator == NULL || vfs == NULL || out_config == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_FEEDBACK_SETTINGS_URI), allocator);
    static const ConfigFieldSchema schema[] = {
        {FPS_FEEDBACK_CAPACITY_KEY, CONFIG_VALUE_TYPE_INT64, true, FPS_FEEDBACK_MIN_TICK_EVENTS, FPS_FEEDBACK_MAX_CAPACITY},
        {FPS_FEEDBACK_TICK_KEY, CONFIG_VALUE_TYPE_INT64, true, FPS_FEEDBACK_MIN_TICK_EVENTS, FPS_FEEDBACK_MAX_CAPACITY},
        {FPS_FEEDBACK_BUFFERED_KEY, CONFIG_VALUE_TYPE_INT64, true, FPS_F32_ONE, FPS_FEEDBACK_MAX_BUFFERED_TICKS}
    };
    if (status == ENGINE_RESULT_OK) { status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST])); }
    FpsFeedbackConfig config = {0};
    int64_t value = I32_ZERO;
    if (status == ENGINE_RESULT_OK) { status = config_store_get_int64(store, string_view_from_cstr(FPS_FEEDBACK_CAPACITY_KEY), &value); config.capacity = (size_t)value; }
    if (status == ENGINE_RESULT_OK) { status = config_store_get_int64(store, string_view_from_cstr(FPS_FEEDBACK_TICK_KEY), &value); config.per_tick = (size_t)value; }
    if (status == ENGINE_RESULT_OK) { status = config_store_get_int64(store, string_view_from_cstr(FPS_FEEDBACK_BUFFERED_KEY), &value); config.buffered_ticks = (size_t)value; }
    if (status == ENGINE_RESULT_OK) { status = validate_config(&config); }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_config = config; }
    return status;
}

EngineResult fps_feedback_create(Allocator *allocator, const FpsFeedbackConfig *config, FpsFeedbackStream **out_stream)
{
    if (allocator == NULL || out_stream == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_stream = NULL;
    EngineResult status = validate_config(config);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsFeedbackStream *stream = NULL;
    status = allocator_alloc_zeroed(allocator, sizeof(*stream), _Alignof(FpsFeedbackStream), (void **)&stream);
    if (status != ENGINE_RESULT_OK) { return status; }
    stream->allocator = allocator;
    RingBufferConfig ring = {sizeof(FpsFeedbackEvent), _Alignof(FpsFeedbackEvent), config->capacity};
    status = ring_buffer_create(allocator, &ring, &stream->events);
    if (status == ENGINE_RESULT_OK) { status = fps_feedback_reset(stream, U32_ONE); }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(fps_feedback_destroy(stream));
        return status;
    }
    *out_stream = stream;
    return ENGINE_RESULT_OK;
}

EngineResult fps_feedback_destroy(FpsFeedbackStream *stream)
{
    if (stream == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *allocator = stream->allocator;
    if (stream->events.allocator != NULL) { engine_result_ignore(ring_buffer_destroy(&stream->events)); }
    return allocator_free(allocator, stream, sizeof(*stream));
}

EngineResult fps_feedback_reset(FpsFeedbackStream *stream, uint32_t session)
{
    if (stream == NULL || session == U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (stream->session == session || (stream->session != UINT32_MAX && session < stream->session)) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    ring_buffer_clear(&stream->events);
    stream->first_sequence = U64_ONE;
    stream->next_sequence = U64_ONE;
    stream->session = session;
    stream->last_tick = U64_ZERO;
    for (uint32_t index = U32_ZERO; index < FPS_FEEDBACK_CONSUMER_COUNT; index += U32_ONE) { stream->cursors[index] = U64_ONE; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_feedback_begin(FpsFeedbackStream *stream, const FpsFeedbackBatch *batch, FpsFeedbackWriter *out_writer)
{
    if (stream == NULL || batch == NULL || out_writer == NULL || batch->tick == U64_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (batch->session != stream->session) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    if (batch->event_count > ring_buffer_capacity(&stream->events) - ring_buffer_count(&stream->events)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (batch->tick <= stream->last_tick) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    if (batch->event_count > UINT64_MAX - stream->next_sequence) { return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW; }
    *out_writer = (FpsFeedbackWriter){stream, *batch, batch->event_count};
    stream->last_tick = batch->tick;
    return ENGINE_RESULT_OK;
}

EngineResult fps_feedback_writer_validate(const FpsFeedbackWriter *writer, uint32_t session, uint64_t tick, size_t minimum_events)
{
    if (writer == NULL) { return ENGINE_RESULT_OK; }
    if (writer->stream == NULL || writer->batch.session != session || writer->stream->session != session ||
        writer->batch.tick != tick || writer->stream->last_tick != tick) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    return writer->remaining < minimum_events ? ENGINE_RESULT_ERR_CAPACITY_EXCEEDED : ENGINE_RESULT_OK;
}

EngineResult fps_feedback_emit(FpsFeedbackWriter *writer, const FpsFeedbackEvent *event)
{
    if (event == NULL || event->kind >= FPS_FEEDBACK_KIND_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (writer == NULL) { return ENGINE_RESULT_OK; }
    if (writer->stream == NULL || writer->batch.session != writer->stream->session ||
        writer->batch.tick != writer->stream->last_tick) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    if (writer->remaining == SIZE_ZERO) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    FpsFeedbackEvent recorded = *event;
    recorded.sequence = writer->stream->next_sequence;
    recorded.tick = writer->batch.tick;
    recorded.session = writer->batch.session;
    EngineResult status = ring_buffer_push_back(&writer->stream->events, &recorded);
    if (status == ENGINE_RESULT_OK) {
        writer->stream->next_sequence += U64_ONE;
        writer->remaining -= SIZE_ONE;
    }
    return status;
}

EngineResult fps_feedback_emit_audio(FpsFeedbackWriter *writer, uint32_t audio_event, Vec3 position)
{
    if (audio_event >= FPS_AUDIO_EVENT_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (audio_event == FPS_AUDIO_EVENT_NONE) { return ENGINE_RESULT_OK; }
    FpsFeedbackEvent event = {0};
    event.kind = FPS_FEEDBACK_AUDIO;
    event.audio_event = audio_event;
    event.position = position;
    return fps_feedback_emit(writer, &event);
}

EngineResult fps_feedback_emit_mag_drop(FpsFeedbackWriter *writer, uint32_t weapon_type, Vec3 position, Vec3 velocity)
{
    if (weapon_type >= FPS_WEAPON_COUNT ||
        !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z) ||
        !isfinite(velocity.x) || !isfinite(velocity.y) || !isfinite(velocity.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsFeedbackEvent event = {0};
    event.kind = FPS_FEEDBACK_MAGAZINE_DROP;
    event.weapon = weapon_type;
    event.origin = position;
    event.position = velocity;
    return fps_feedback_emit(writer, &event);
}

EngineResult fps_feedback_next(FpsFeedbackStream *stream, FpsFeedbackConsumer consumer, FpsFeedbackEvent *out_event, bool *out_has_event)
{
    if (stream == NULL || consumer >= FPS_FEEDBACK_CONSUMER_COUNT || out_event == NULL || out_has_event == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_has_event = false;
    uint64_t *cursor = &stream->cursors[consumer];
    if (*cursor == stream->next_sequence) { return ENGINE_RESULT_OK; }
    if (*cursor < stream->first_sequence || *cursor > stream->next_sequence) { return ENGINE_RESULT_ERR_STALE_HANDLE; }
    const FpsFeedbackEvent *event = ring_buffer_at_offset_const(&stream->events, (size_t)(*cursor - stream->first_sequence));
    if (event == NULL) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    *out_event = *event;
    *out_has_event = true;
    *cursor += U64_ONE;
    uint64_t minimum = stream->next_sequence;
    for (uint32_t index = U32_ZERO; index < FPS_FEEDBACK_CONSUMER_COUNT; index += U32_ONE) {
        if (stream->cursors[index] < minimum) { minimum = stream->cursors[index]; }
    }
    while (stream->first_sequence < minimum) {
        EngineResult status = ring_buffer_pop_front(&stream->events, NULL);
        if (status != ENGINE_RESULT_OK) { return status; }
        stream->first_sequence += U64_ONE;
    }
    return ENGINE_RESULT_OK;
}
