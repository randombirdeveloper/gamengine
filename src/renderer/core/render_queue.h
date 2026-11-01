#ifndef RENDERER_CORE_RENDER_QUEUE_H
#define RENDERER_CORE_RENDER_QUEUE_H

#include "renderer/core/render_defs.h"

typedef struct RenderDrawCommand {
    uint64_t sort_key;
    uint32_t material_id;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    uint32_t first_index;
    uint32_t index_count;
    int32_t vertex_offset;
    void *user_data;
} RenderDrawCommand;

typedef struct RenderQueue {
    Allocator *allocator;
    RenderDrawCommand *commands;
    size_t count;
    size_t capacity;
} RenderQueue;

ENGINE_NODISCARD uint64_t render_key_build(
    uint8_t layer,
    uint8_t translucency,
    uint16_t depth_or_pipeline,
    uint32_t material_id,
    uint16_t tie_break
);

ENGINE_NODISCARD EngineResult render_queue_init(RenderQueue *queue, Allocator *allocator, size_t initial_capacity);

ENGINE_NODISCARD EngineResult render_queue_cleanup(RenderQueue *queue);

ENGINE_NODISCARD EngineResult render_queue_push(RenderQueue *queue, const RenderDrawCommand *cmd);

ENGINE_NODISCARD EngineResult render_queue_sort(RenderQueue *queue);

ENGINE_NODISCARD EngineResult render_queue_clear(RenderQueue *queue);

ENGINE_NODISCARD EngineResult render_queue_get(const RenderQueue *queue, size_t index, RenderDrawCommand *out_cmd);

ENGINE_NODISCARD size_t render_queue_count(const RenderQueue *queue);

ENGINE_NODISCARD uint8_t render_key_get_layer(uint64_t sort_key);

ENGINE_NODISCARD EngineResult render_queue_get_layer_span(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer,
    const RenderDrawCommand **out_commands,
    size_t *out_count
);

ENGINE_NODISCARD EngineResult render_queue_get_filtered(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer,
    size_t index,
    RenderDrawCommand *out_cmd
);

ENGINE_NODISCARD size_t render_queue_count_filtered(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer
);

#endif
