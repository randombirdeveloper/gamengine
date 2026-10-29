#include "renderer/core/render_graph.h"
#include <string.h>

EngineResult render_graph_init(RenderGraph *graph, Allocator *allocator)
{
    if (graph == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    memset(graph->passes, RENDER_INT_ZERO, sizeof(graph->passes));
    graph->allocator = allocator;
    graph->pass_count = RENDER_SIZE_ZERO;

    return ENGINE_RESULT_OK;
}

EngineResult render_graph_cleanup(RenderGraph *graph)
{
    if (graph == NULL) {
        return ENGINE_RESULT_OK;
    }

    for (size_t i = RENDER_SIZE_ZERO; i < graph->pass_count; ++i) {
        if (graph->passes[i].vtable != NULL && graph->passes[i].vtable->cleanup != NULL) {
            graph->passes[i].vtable->cleanup(graph->passes[i].pass_instance, graph->allocator);
        }
    }

    memset(graph->passes, RENDER_INT_ZERO, sizeof(graph->passes));
    graph->allocator = NULL;
    graph->pass_count = RENDER_SIZE_ZERO;

    return ENGINE_RESULT_OK;
}

EngineResult render_graph_add_pass(
    RenderGraph *graph,
    const char *name,
    const RenderPassVTable *vtable,
    void *instance
)
{
    if (graph == NULL || name == NULL || vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (graph->pass_count >= RENDER_GRAPH_MAX_PASSES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    size_t idx = graph->pass_count;
    RenderGraphPassNode *node = &graph->passes[idx];

    size_t name_len = strlen(name);
    size_t copy_len = name_len;
    if (copy_len >= RENDER_PASS_NAME_MAX_LEN) {
        copy_len = RENDER_PASS_NAME_MAX_LEN - RENDER_SIZE_ONE;
    }

    memcpy(node->name, name, copy_len);
    node->name[copy_len] = (char)RENDER_INT_ZERO;
    node->vtable = vtable;
    node->pass_instance = instance;
    node->is_enabled = true;

    graph->pass_count += RENDER_SIZE_ONE;

    return ENGINE_RESULT_OK;
}

EngineResult render_graph_set_pass_enabled(
    RenderGraph *graph,
    const char *name,
    bool enabled
)
{
    if (graph == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (size_t i = RENDER_SIZE_ZERO; i < graph->pass_count; ++i) {
        if (strncmp(graph->passes[i].name, name, RENDER_PASS_NAME_MAX_LEN) == RENDER_INT_ZERO) {
            graph->passes[i].is_enabled = enabled;
            return ENGINE_RESULT_OK;
        }
    }

    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult render_graph_execute(
    RenderGraph *graph,
    RenderGraphContext *ctx
)
{
    if (graph == NULL || ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (size_t i = RENDER_SIZE_ZERO; i < graph->pass_count; ++i) {
        RenderGraphPassNode *node = &graph->passes[i];
        if (!node->is_enabled || node->vtable == NULL) {
            continue;
        }
        if (node->vtable->prepare != NULL) {
            EngineResult res = node->vtable->prepare(node->pass_instance, ctx);
            if (engine_result_is_error(res)) {
                return res;
            }
        }
    }

    if (ctx->queue != NULL) {
        EngineResult sort_res = render_queue_sort(ctx->queue);
        if (engine_result_is_error(sort_res)) {
            return sort_res;
        }
    }

    for (size_t i = RENDER_SIZE_ZERO; i < graph->pass_count; ++i) {
        RenderGraphPassNode *node = &graph->passes[i];
        if (!node->is_enabled || node->vtable == NULL) {
            continue;
        }
        if (node->vtable->execute != NULL) {
            EngineResult res = node->vtable->execute(node->pass_instance, ctx);
            if (engine_result_is_error(res)) {
                return res;
            }
        }
    }

    return ENGINE_RESULT_OK;
}

size_t render_graph_pass_count(const RenderGraph *graph)
{
    if (graph == NULL) {
        return RENDER_SIZE_ZERO;
    }
    return graph->pass_count;
}
