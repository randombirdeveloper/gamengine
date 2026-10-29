#ifndef RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_RECORDER_H
#define RENDERER_BACKEND_MOCK_RHI_MOCK_RHI_RECORDER_H

#include "core/compiler_attributes.h"
#include "renderer/backend_mock_rhi/mock_rhi_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"

typedef struct MockRhiStats {
    uint32_t draw_call_count;
    uint32_t draw_indexed_count;
    uint32_t render_pass_count;
    uint32_t pipeline_bind_count;
    uint32_t vertex_buffer_bind_count;
    uint32_t index_buffer_bind_count;
    uint32_t uniform_buffer_bind_count;
    uint32_t texture_bind_count;
    uint32_t sampler_bind_count;
    uint32_t viewport_set_count;
    uint32_t scissor_set_count;
    uint32_t total_commands_executed;
} MockRhiStats;

typedef struct MockRhiRecorder {
    Allocator *allocator;
    RhiCommand *recorded_commands;
    uint32_t command_count;
    uint32_t capacity;
    MockRhiStats stats;
} MockRhiRecorder;

ENGINE_NODISCARD EngineResult mock_rhi_recorder_init(MockRhiRecorder *recorder, Allocator *allocator, uint32_t capacity);
EngineResult mock_rhi_recorder_cleanup(MockRhiRecorder *recorder);
void mock_rhi_recorder_reset(MockRhiRecorder *recorder);

ENGINE_NODISCARD EngineResult mock_rhi_recorder_record_command_list(MockRhiRecorder *recorder, const RhiCmdList *cmd_list);
ENGINE_NODISCARD EngineResult mock_rhi_recorder_get_stats(const MockRhiRecorder *recorder, MockRhiStats *out_stats);
ENGINE_NODISCARD EngineResult mock_rhi_recorder_get_command(const MockRhiRecorder *recorder, uint32_t index, const RhiCommand **out_cmd);

#endif
