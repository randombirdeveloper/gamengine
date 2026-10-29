#include "renderer/rhi/rhi_cmd_list.h"
#include <string.h>

static EngineResult rhi_cmd_list_reserve_slot(RhiCmdList *cmd_list, RhiCommand **out_cmd)
{
    if (cmd_list == NULL || out_cmd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (cmd_list->command_count >= cmd_list->capacity) {
        size_t new_cap = (size_t)cmd_list->capacity * (size_t)RHI_CAPACITY_GROWTH_FACTOR;
        if (new_cap <= (size_t)cmd_list->capacity) {
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }
        void *new_cmds = NULL;
        EngineResult res = allocator_alloc_array_zeroed(
            cmd_list->allocator,
            new_cap,
            sizeof(RhiCommand),
            _Alignof(RhiCommand),
            &new_cmds);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
        if (cmd_list->commands != NULL && cmd_list->command_count > RHI_COUNT_ZERO) {
            memcpy(new_cmds, cmd_list->commands, (size_t)cmd_list->command_count * sizeof(RhiCommand));
            engine_result_ignore(allocator_free(
                cmd_list->allocator,
                cmd_list->commands,
                (size_t)cmd_list->capacity * sizeof(RhiCommand)));
        }
        cmd_list->commands = (RhiCommand *)new_cmds;
        cmd_list->capacity = (uint32_t)new_cap;
    }
    *out_cmd = &cmd_list->commands[cmd_list->command_count];
    cmd_list->command_count += RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_list_init(RhiCmdList *cmd_list, Allocator *allocator, uint32_t capacity)
{
    if (cmd_list == NULL || allocator == NULL || capacity == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(cmd_list, RHI_BYTE_ZERO, sizeof(*cmd_list));
    cmd_list->allocator = allocator;
    cmd_list->capacity = capacity;
    void *cmds = NULL;
    EngineResult res = allocator_alloc_array_zeroed(
        allocator,
        (size_t)capacity,
        sizeof(RhiCommand),
        _Alignof(RhiCommand),
        &cmds);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd_list->commands = (RhiCommand *)cmds;
    cmd_list->command_count = RHI_COUNT_ZERO;
    cmd_list->in_render_pass = false;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_list_cleanup(RhiCmdList *cmd_list)
{
    if (cmd_list == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (cmd_list->commands != NULL && cmd_list->allocator != NULL) {
        engine_result_ignore(allocator_free(
            cmd_list->allocator,
            cmd_list->commands,
            (size_t)cmd_list->capacity * sizeof(RhiCommand)));
    }
    memset(cmd_list, RHI_BYTE_ZERO, sizeof(*cmd_list));
    return ENGINE_RESULT_OK;
}

void rhi_cmd_list_reset(RhiCmdList *cmd_list)
{
    if (cmd_list != NULL) {
        cmd_list->command_count = RHI_COUNT_ZERO;
        cmd_list->in_render_pass = false;
    }
}

EngineResult rhi_cmd_begin_render_pass(RhiCmdList *cmd_list, const RhiRenderPassDesc *desc)
{
    if (cmd_list == NULL || desc == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (cmd_list->in_render_pass) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    EngineResult val_res = rhi_render_pass_desc_validate(desc);
    if (val_res != ENGINE_RESULT_OK) {
        return val_res;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BEGIN_RENDER_PASS;
    cmd->as.begin_pass = *desc;
    cmd_list->in_render_pass = true;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_end_render_pass(RhiCmdList *cmd_list)
{
    if (cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!cmd_list->in_render_pass) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_END_RENDER_PASS;
    cmd_list->in_render_pass = false;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_set_viewport(RhiCmdList *cmd_list, const RhiViewport *viewport)
{
    if (cmd_list == NULL || viewport == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_SET_VIEWPORT;
    cmd->as.viewport = *viewport;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_set_scissor(RhiCmdList *cmd_list, const RhiScissorRect *scissor)
{
    if (cmd_list == NULL || scissor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_SET_SCISSOR;
    cmd->as.scissor = *scissor;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_pipeline(RhiCmdList *cmd_list, RhiPipelineHandle pipeline)
{
    if (cmd_list == NULL || !rhi_pipeline_handle_is_valid(pipeline)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_PIPELINE;
    cmd->as.pipeline = pipeline;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_vertex_buffer(RhiCmdList *cmd_list, uint32_t slot, RhiBufferHandle buffer, size_t offset_bytes)
{
    if (cmd_list == NULL || !rhi_buffer_handle_is_valid(buffer) || slot >= RHI_MAX_VERTEX_BUFFER_SLOTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_VERTEX_BUFFER;
    cmd->as.bind_vertex.slot = slot;
    cmd->as.bind_vertex.buffer = buffer;
    cmd->as.bind_vertex.offset_bytes = offset_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_index_buffer(RhiCmdList *cmd_list, RhiBufferHandle buffer, size_t offset_bytes, RhiIndexElementSize index_size)
{
    if (cmd_list == NULL || !rhi_buffer_handle_is_valid(buffer)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_INDEX_BUFFER;
    cmd->as.bind_index.buffer = buffer;
    cmd->as.bind_index.offset_bytes = offset_bytes;
    cmd->as.bind_index.index_size = index_size;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_uniform_buffer(RhiCmdList *cmd_list, uint32_t slot, RhiBufferHandle buffer, size_t offset_bytes, size_t size_bytes)
{
    if (cmd_list == NULL || !rhi_buffer_handle_is_valid(buffer) || slot >= RHI_MAX_UNIFORM_BUFFERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_UNIFORM_BUFFER;
    cmd->as.bind_uniform.slot = slot;
    cmd->as.bind_uniform.buffer = buffer;
    cmd->as.bind_uniform.offset_bytes = offset_bytes;
    cmd->as.bind_uniform.size_bytes = size_bytes;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_texture(RhiCmdList *cmd_list, uint32_t slot, RhiTextureHandle texture)
{
    if (cmd_list == NULL || !rhi_texture_handle_is_valid(texture) || slot >= RHI_MAX_TEXTURE_BINDINGS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_TEXTURE;
    cmd->as.bind_texture.slot = slot;
    cmd->as.bind_texture.texture = texture;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_bind_sampler(RhiCmdList *cmd_list, uint32_t slot, RhiSamplerHandle sampler)
{
    if (cmd_list == NULL || !rhi_sampler_handle_is_valid(sampler) || slot >= RHI_MAX_SAMPLER_BINDINGS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_BIND_SAMPLER;
    cmd->as.bind_sampler.slot = slot;
    cmd->as.bind_sampler.sampler = sampler;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_draw(RhiCmdList *cmd_list, uint32_t vertex_count, uint32_t instance_count, uint32_t first_vertex, uint32_t first_instance)
{
    if (cmd_list == NULL || vertex_count == RHI_COUNT_ZERO || instance_count == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_DRAW;
    cmd->as.draw.vertex_count = vertex_count;
    cmd->as.draw.instance_count = instance_count;
    cmd->as.draw.first_vertex = first_vertex;
    cmd->as.draw.first_instance = first_instance;
    return ENGINE_RESULT_OK;
}

EngineResult rhi_cmd_draw_indexed(RhiCmdList *cmd_list, uint32_t index_count, uint32_t instance_count, uint32_t first_index, int32_t vertex_offset, uint32_t first_instance)
{
    if (cmd_list == NULL || index_count == RHI_COUNT_ZERO || instance_count == RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    RhiCommand *cmd = NULL;
    EngineResult res = rhi_cmd_list_reserve_slot(cmd_list, &cmd);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    cmd->type = RHI_CMD_DRAW_INDEXED;
    cmd->as.draw_indexed.index_count = index_count;
    cmd->as.draw_indexed.instance_count = instance_count;
    cmd->as.draw_indexed.first_index = first_index;
    cmd->as.draw_indexed.vertex_offset = vertex_offset;
    cmd->as.draw_indexed.first_instance = first_instance;
    return ENGINE_RESULT_OK;
}
