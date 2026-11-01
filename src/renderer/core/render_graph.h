#ifndef RENDERER_CORE_RENDER_GRAPH_H
#define RENDERER_CORE_RENDER_GRAPH_H

#include "renderer/core/camera_defs.h"
#include "renderer/core/render_defs.h"
#include "renderer/core/render_queue.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct RenderGraphContext {
    RhiDevice *device;
    RhiCmdList *cmd_list;
    const CameraFrameUniforms *camera;
    RenderQueue *queue;
    void *custom_pass_data;
    float interpolation_alpha;
    float render_time_seconds;
} RenderGraphContext;

typedef struct RenderPassVTable {
    EngineResult (*prepare)(void *self, RenderGraphContext *ctx);
    EngineResult (*execute)(void *self, RenderGraphContext *ctx);
    void (*cleanup)(void *self, Allocator *allocator);
} RenderPassVTable;

typedef struct RenderGraphPassNode {
    char name[RENDER_PASS_NAME_MAX_LEN];
    const RenderPassVTable *vtable;
    void *pass_instance;
    bool is_enabled;
} RenderGraphPassNode;

typedef struct RenderGraph {
    Allocator *allocator;
    RenderGraphPassNode passes[RENDER_GRAPH_MAX_PASSES];
    size_t pass_count;
} RenderGraph;

ENGINE_NODISCARD EngineResult render_graph_init(RenderGraph *graph, Allocator *allocator);

ENGINE_NODISCARD EngineResult render_graph_cleanup(RenderGraph *graph);

ENGINE_NODISCARD EngineResult render_graph_add_pass(
    RenderGraph *graph,
    const char *name,
    const RenderPassVTable *vtable,
    void *instance
);

ENGINE_NODISCARD EngineResult render_graph_set_pass_enabled(
    RenderGraph *graph,
    const char *name,
    bool enabled
);

ENGINE_NODISCARD EngineResult render_graph_execute(
    RenderGraph *graph,
    RenderGraphContext *ctx
);

ENGINE_NODISCARD size_t render_graph_pass_count(const RenderGraph *graph);

#endif
