#ifndef RENDERER_RHI_RHI_CMD_LIST_H
#define RENDERER_RHI_RHI_CMD_LIST_H

#include "memory/allocator.h"
#include "renderer/rhi/rhi_types.h"

typedef enum RhiCommandType {
    RHI_CMD_NONE = 0,
    RHI_CMD_BEGIN_RENDER_PASS = 1,
    RHI_CMD_END_RENDER_PASS = 2,
    RHI_CMD_SET_VIEWPORT = 3,
    RHI_CMD_SET_SCISSOR = 4,
    RHI_CMD_BIND_PIPELINE = 5,
    RHI_CMD_BIND_VERTEX_BUFFER = 6,
    RHI_CMD_BIND_INDEX_BUFFER = 7,
    RHI_CMD_BIND_UNIFORM_BUFFER = 8,
    RHI_CMD_BIND_TEXTURE = 9,
    RHI_CMD_BIND_SAMPLER = 10,
    RHI_CMD_DRAW = 11,
    RHI_CMD_DRAW_INDEXED = 12,
    RHI_CMD_PUSH_UNIFORMS = 13
} RhiCommandType;

typedef struct RhiCmdBindVertexBuffer {
    uint32_t slot;
    RhiBufferHandle buffer;
    size_t offset_bytes;
} RhiCmdBindVertexBuffer;

typedef struct RhiCmdBindIndexBuffer {
    RhiBufferHandle buffer;
    size_t offset_bytes;
    RhiIndexElementSize index_size;
} RhiCmdBindIndexBuffer;

typedef struct RhiCmdBindUniformBuffer {
    uint32_t slot;
    RhiBufferHandle buffer;
    size_t offset_bytes;
    size_t size_bytes;
} RhiCmdBindUniformBuffer;

typedef struct RhiCmdBindTexture {
    uint32_t slot;
    RhiTextureHandle texture;
} RhiCmdBindTexture;

typedef struct RhiCmdBindSampler {
    uint32_t slot;
    RhiSamplerHandle sampler;
} RhiCmdBindSampler;

typedef struct RhiCmdDraw {
    uint32_t vertex_count;
    uint32_t instance_count;
    uint32_t first_vertex;
    uint32_t first_instance;
} RhiCmdDraw;

typedef struct RhiCmdDrawIndexed {
    uint32_t index_count;
    uint32_t instance_count;
    uint32_t first_index;
    int32_t vertex_offset;
    uint32_t first_instance;
} RhiCmdDrawIndexed;

typedef struct RhiCommand {
    RhiCommandType type;
    union {
        RhiRenderPassDesc begin_pass;
        RhiViewport viewport;
        RhiScissorRect scissor;
        RhiPipelineHandle pipeline;
        RhiCmdBindVertexBuffer bind_vertex;
        RhiCmdBindIndexBuffer bind_index;
        RhiCmdBindUniformBuffer bind_uniform;
        RhiCmdBindTexture bind_texture;
        RhiCmdBindSampler bind_sampler;
        RhiCmdDraw draw;
        RhiCmdDrawIndexed draw_indexed;
        struct {
            RhiShaderStage stage;
            uint32_t slot;
            uint32_t size_bytes;
            uint8_t data[RHI_MAX_PUSH_UNIFORM_BYTES];
        } push_uniforms;
    } as;
} RhiCommand;

typedef struct RhiCmdList {
    Allocator *allocator;
    RhiCommand *commands;
    uint32_t command_count;
    uint32_t capacity;
    bool in_render_pass;
} RhiCmdList;

ENGINE_NODISCARD EngineResult rhi_cmd_list_init(RhiCmdList *cmd_list, Allocator *allocator, uint32_t capacity);
EngineResult rhi_cmd_list_cleanup(RhiCmdList *cmd_list);
void rhi_cmd_list_reset(RhiCmdList *cmd_list);

ENGINE_NODISCARD EngineResult rhi_cmd_begin_render_pass(RhiCmdList *cmd_list, const RhiRenderPassDesc *desc);
ENGINE_NODISCARD EngineResult rhi_cmd_end_render_pass(RhiCmdList *cmd_list);
ENGINE_NODISCARD EngineResult rhi_cmd_set_viewport(RhiCmdList *cmd_list, const RhiViewport *viewport);
ENGINE_NODISCARD EngineResult rhi_cmd_set_scissor(RhiCmdList *cmd_list, const RhiScissorRect *scissor);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_pipeline(RhiCmdList *cmd_list, RhiPipelineHandle pipeline);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_vertex_buffer(RhiCmdList *cmd_list, uint32_t slot, RhiBufferHandle buffer, size_t offset_bytes);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_index_buffer(RhiCmdList *cmd_list, RhiBufferHandle buffer, size_t offset_bytes, RhiIndexElementSize index_size);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_uniform_buffer(RhiCmdList *cmd_list, uint32_t slot, RhiBufferHandle buffer, size_t offset_bytes, size_t size_bytes);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_texture(RhiCmdList *cmd_list, uint32_t slot, RhiTextureHandle texture);
ENGINE_NODISCARD EngineResult rhi_cmd_bind_sampler(RhiCmdList *cmd_list, uint32_t slot, RhiSamplerHandle sampler);
ENGINE_NODISCARD EngineResult rhi_cmd_draw(RhiCmdList *cmd_list, uint32_t vertex_count, uint32_t instance_count, uint32_t first_vertex, uint32_t first_instance);
ENGINE_NODISCARD EngineResult rhi_cmd_draw_indexed(RhiCmdList *cmd_list, uint32_t index_count, uint32_t instance_count, uint32_t first_index, int32_t vertex_offset, uint32_t first_instance);

#endif
