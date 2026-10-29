#include "renderer/backend_mock_rhi/mock_rhi_recorder.h"
#include <string.h>

EngineResult mock_rhi_recorder_init(MockRhiRecorder *recorder, Allocator *allocator, uint32_t capacity)
{
    if (recorder == NULL || allocator == NULL || capacity == MOCK_RHI_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(recorder, MOCK_RHI_BYTE_ZERO, sizeof(*recorder));
    recorder->allocator = allocator;
    recorder->capacity = capacity;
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
    recorder->recorded_commands = (RhiCommand *)cmds;
    recorder->command_count = MOCK_RHI_COUNT_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult mock_rhi_recorder_cleanup(MockRhiRecorder *recorder)
{
    if (recorder == NULL) {
        return ENGINE_RESULT_OK;
    }
    if (recorder->recorded_commands != NULL && recorder->allocator != NULL) {
        engine_result_ignore(allocator_free(
            recorder->allocator,
            recorder->recorded_commands,
            (size_t)recorder->capacity * sizeof(RhiCommand)));
    }
    memset(recorder, MOCK_RHI_BYTE_ZERO, sizeof(*recorder));
    return ENGINE_RESULT_OK;
}

void mock_rhi_recorder_reset(MockRhiRecorder *recorder)
{
    if (recorder != NULL) {
        recorder->command_count = MOCK_RHI_COUNT_ZERO;
        memset(&recorder->stats, MOCK_RHI_BYTE_ZERO, sizeof(recorder->stats));
    }
}

static void mock_rhi_recorder_update_stats(MockRhiStats *stats, RhiCommandType type)
{
    stats->total_commands_executed += MOCK_RHI_COUNT_ONE;
    switch (type) {
    case RHI_CMD_BEGIN_RENDER_PASS:
        stats->render_pass_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_SET_VIEWPORT:
        stats->viewport_set_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_SET_SCISSOR:
        stats->scissor_set_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_PIPELINE:
        stats->pipeline_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_VERTEX_BUFFER:
        stats->vertex_buffer_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_INDEX_BUFFER:
        stats->index_buffer_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_UNIFORM_BUFFER:
        stats->uniform_buffer_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_TEXTURE:
        stats->texture_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_BIND_SAMPLER:
        stats->sampler_bind_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_DRAW:
        stats->draw_call_count += MOCK_RHI_COUNT_ONE;
        break;
    case RHI_CMD_DRAW_INDEXED:
        stats->draw_indexed_count += MOCK_RHI_COUNT_ONE;
        break;
    default:
        break;
    }
}

EngineResult mock_rhi_recorder_record_command_list(MockRhiRecorder *recorder, const RhiCmdList *cmd_list)
{
    if (recorder == NULL || cmd_list == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = MOCK_RHI_INDEX_ZERO; i < cmd_list->command_count; i += MOCK_RHI_INDEX_STEP) {
        if (recorder->command_count >= recorder->capacity) {
            size_t new_cap = (size_t)recorder->capacity * (size_t)RHI_CAPACITY_GROWTH_FACTOR;
            if (new_cap <= (size_t)recorder->capacity) {
                return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
            }
            void *new_cmds = NULL;
            EngineResult res = allocator_alloc_array_zeroed(
                recorder->allocator,
                new_cap,
                sizeof(RhiCommand),
                _Alignof(RhiCommand),
                &new_cmds);
            if (res != ENGINE_RESULT_OK) {
                return res;
            }
            if (recorder->recorded_commands != NULL && recorder->command_count > MOCK_RHI_COUNT_ZERO) {
                memcpy(new_cmds, recorder->recorded_commands, (size_t)recorder->command_count * sizeof(RhiCommand));
                engine_result_ignore(allocator_free(
                    recorder->allocator,
                    recorder->recorded_commands,
                    (size_t)recorder->capacity * sizeof(RhiCommand)));
            }
            recorder->recorded_commands = (RhiCommand *)new_cmds;
            recorder->capacity = (uint32_t)new_cap;
        }
        recorder->recorded_commands[recorder->command_count] = cmd_list->commands[i];
        mock_rhi_recorder_update_stats(&recorder->stats, cmd_list->commands[i].type);
        recorder->command_count += MOCK_RHI_COUNT_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult mock_rhi_recorder_get_stats(const MockRhiRecorder *recorder, MockRhiStats *out_stats)
{
    if (recorder == NULL || out_stats == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_stats = recorder->stats;
    return ENGINE_RESULT_OK;
}

EngineResult mock_rhi_recorder_get_command(const MockRhiRecorder *recorder, uint32_t index, const RhiCommand **out_cmd)
{
    if (recorder == NULL || out_cmd == NULL || index >= recorder->command_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_cmd = &recorder->recorded_commands[index];
    return ENGINE_RESULT_OK;
}
