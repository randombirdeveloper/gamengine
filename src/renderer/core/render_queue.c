#include "renderer/core/render_queue.h"
#include <string.h>

uint64_t render_key_build(
    uint8_t layer,
    uint8_t translucency,
    uint16_t depth_or_pipeline,
    uint32_t material_id,
    uint16_t tie_break
)
{
    uint64_t k_layer = ((uint64_t)layer & RENDER_KEY_LAYER_MASK) << RENDER_KEY_LAYER_SHIFT;
    uint64_t k_trans = ((uint64_t)translucency & RENDER_KEY_TRANSLUCENCY_MASK) << RENDER_KEY_TRANSLUCENCY_SHIFT;
    uint64_t k_depth = ((uint64_t)depth_or_pipeline & RENDER_KEY_DEPTH_MASK) << RENDER_KEY_DEPTH_SHIFT;
    uint64_t k_mat = ((uint64_t)material_id & RENDER_KEY_MATERIAL_MASK) << RENDER_KEY_MATERIAL_SHIFT;
    uint64_t k_tie = ((uint64_t)tie_break & RENDER_KEY_TIEBREAK_MASK) << RENDER_KEY_TIEBREAK_SHIFT;

    return k_layer | k_trans | k_depth | k_mat | k_tie;
}

static void render_queue_qsort_internal(RenderDrawCommand *cmds, size_t count)
{
    if (count <= RENDER_SIZE_ONE) {
        return;
    }
    size_t pivot_idx = count / RENDER_QUEUE_GROWTH_FACTOR;
    uint64_t pivot = cmds[pivot_idx].sort_key;
    size_t left = RENDER_SIZE_ZERO;
    size_t right = count - RENDER_SIZE_ONE;

    while (left <= right) {
        while (cmds[left].sort_key < pivot) {
            left += RENDER_SIZE_ONE;
        }
        while (cmds[right].sort_key > pivot) {
            if (right == RENDER_SIZE_ZERO) {
                break;
            }
            right -= RENDER_SIZE_ONE;
        }
        if (left <= right) {
            RenderDrawCommand temp = cmds[left];
            cmds[left] = cmds[right];
            cmds[right] = temp;
            left += RENDER_SIZE_ONE;
            if (right > RENDER_SIZE_ZERO) {
                right -= RENDER_SIZE_ONE;
            }
        }
    }

    if (right > RENDER_SIZE_ZERO) {
        render_queue_qsort_internal(cmds, right + RENDER_SIZE_ONE);
    }
    if (left < count) {
        render_queue_qsort_internal(&cmds[left], count - left);
    }
}

EngineResult render_queue_init(RenderQueue *queue, Allocator *allocator, size_t initial_capacity)
{
    if (queue == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (initial_capacity == RENDER_QUEUE_SIZE_ZERO) {
        initial_capacity = RENDER_QUEUE_INITIAL_CAPACITY;
    }

    RenderDrawCommand *cmds = NULL;
    EngineResult alloc_res = allocator_alloc_array_zeroed(
        allocator,
        initial_capacity,
        sizeof(RenderDrawCommand),
        _Alignof(RenderDrawCommand),
        (void **)&cmds
    );
    if (engine_result_is_error(alloc_res)) {
        return alloc_res;
    }

    queue->allocator = allocator;
    queue->commands = cmds;
    queue->count = RENDER_QUEUE_SIZE_ZERO;
    queue->capacity = initial_capacity;

    return ENGINE_RESULT_OK;
}

EngineResult render_queue_cleanup(RenderQueue *queue)
{
    if (queue == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (queue->commands != NULL && queue->allocator != NULL) {
        size_t alloc_bytes = queue->capacity * sizeof(RenderDrawCommand);
        EngineResult free_res = allocator_free(queue->allocator, queue->commands, alloc_bytes);
        if (engine_result_is_error(free_res)) {
            return free_res;
        }
    }
    queue->commands = NULL;
    queue->allocator = NULL;
    queue->count = RENDER_QUEUE_SIZE_ZERO;
    queue->capacity = RENDER_QUEUE_SIZE_ZERO;

    return ENGINE_RESULT_OK;
}

EngineResult render_queue_push(RenderQueue *queue, const RenderDrawCommand *cmd)
{
    if (queue == NULL || cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (queue->count >= queue->capacity) {
        size_t new_cap = queue->capacity * RENDER_QUEUE_GROWTH_FACTOR;
        size_t old_bytes = queue->capacity * sizeof(RenderDrawCommand);
        size_t new_bytes = new_cap * sizeof(RenderDrawCommand);

        RenderDrawCommand *new_cmds = NULL;
        EngineResult realloc_res = allocator_realloc(
            queue->allocator,
            queue->commands,
            old_bytes,
            new_bytes,
            _Alignof(RenderDrawCommand),
            (void **)&new_cmds
        );
        if (engine_result_is_error(realloc_res)) {
            return realloc_res;
        }
        queue->commands = new_cmds;
        queue->capacity = new_cap;
    }

    queue->commands[queue->count] = *cmd;
    queue->count += RENDER_SIZE_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult render_queue_sort(RenderQueue *queue)
{
    if (queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (queue->count > RENDER_SIZE_ONE && queue->commands != NULL) {
        render_queue_qsort_internal(queue->commands, queue->count);
    }
    return ENGINE_RESULT_OK;
}

EngineResult render_queue_clear(RenderQueue *queue)
{
    if (queue == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    queue->count = RENDER_QUEUE_SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult render_queue_get(const RenderQueue *queue, size_t index, RenderDrawCommand *out_cmd)
{
    if (queue == NULL || out_cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (index >= queue->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_cmd = queue->commands[index];
    return ENGINE_RESULT_OK;
}

size_t render_queue_count(const RenderQueue *queue)
{
    if (queue == NULL) {
        return RENDER_QUEUE_SIZE_ZERO;
    }
    return queue->count;
}

uint8_t render_key_get_layer(uint64_t sort_key)
{
    return (uint8_t)((sort_key >> RENDER_KEY_LAYER_SHIFT) & RENDER_KEY_LAYER_MASK);
}

EngineResult render_queue_get_layer_span(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer,
    const RenderDrawCommand **out_commands,
    size_t *out_count)
{
    if (queue == NULL || out_commands == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (queue->count == RENDER_SIZE_ZERO || queue->commands == NULL) {
        *out_commands = NULL;
        *out_count = RENDER_SIZE_ZERO;
        return ENGINE_RESULT_OK;
    }
    size_t start = queue->count;
    size_t end = queue->count;
    for (size_t i = RENDER_SIZE_ZERO; i < queue->count; i += RENDER_SIZE_ONE) {
        uint8_t l = render_key_get_layer(queue->commands[i].sort_key);
        if (l >= min_layer) {
            start = i;
            break;
        }
    }
    for (size_t i = start; i < queue->count; i += RENDER_SIZE_ONE) {
        uint8_t l = render_key_get_layer(queue->commands[i].sort_key);
        if (l > max_layer) {
            end = i;
            break;
        }
    }
    if (start < end) {
        *out_commands = &queue->commands[start];
        *out_count = end - start;
    } else {
        *out_commands = NULL;
        *out_count = RENDER_SIZE_ZERO;
    }
    return ENGINE_RESULT_OK;
}

EngineResult render_queue_get_filtered(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer,
    size_t index,
    RenderDrawCommand *out_cmd)
{
    if (queue == NULL || out_cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const RenderDrawCommand *cmds = NULL;
    size_t count = RENDER_SIZE_ZERO;
    EngineResult res = render_queue_get_layer_span(queue, min_layer, max_layer, &cmds, &count);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    if (index >= count || cmds == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_cmd = cmds[index];
    return ENGINE_RESULT_OK;
}

size_t render_queue_count_filtered(
    const RenderQueue *queue,
    uint8_t min_layer,
    uint8_t max_layer)
{
    if (queue == NULL) {
        return RENDER_QUEUE_SIZE_ZERO;
    }
    const RenderDrawCommand *cmds = NULL;
    size_t count = RENDER_SIZE_ZERO;
    EngineResult res = render_queue_get_layer_span(queue, min_layer, max_layer, &cmds, &count);
    return (res == ENGINE_RESULT_OK) ? count : RENDER_QUEUE_SIZE_ZERO;
}
