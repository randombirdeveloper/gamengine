#include "renderer/rhi/rhi_uniforms.h"
#include <string.h>

EngineResult rhi_cmd_push_uniforms(
    RhiCmdList *commands, RhiShaderStage stage, uint32_t slot, const void *data, size_t size_bytes)
{
    if (commands == NULL || commands->commands == NULL || data == NULL ||
        size_bytes == RHI_COUNT_ZERO || size_bytes > RHI_MAX_PUSH_UNIFORM_BYTES ||
        slot >= RHI_MAX_UNIFORM_BUFFERS ||
        (stage != RHI_SHADER_STAGE_VERTEX && stage != RHI_SHADER_STAGE_FRAGMENT)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (commands->command_count >= commands->capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    RhiCommand *command = &commands->commands[commands->command_count];
    memset(command, RHI_BYTE_ZERO, sizeof(*command));
    command->type = RHI_CMD_PUSH_UNIFORMS;
    command->as.push_uniforms.stage = stage;
    command->as.push_uniforms.slot = slot;
    command->as.push_uniforms.size_bytes = (uint32_t)size_bytes;
    memcpy(command->as.push_uniforms.data, data, size_bytes);
    commands->command_count += RHI_COUNT_ONE;
    return ENGINE_RESULT_OK;
}
