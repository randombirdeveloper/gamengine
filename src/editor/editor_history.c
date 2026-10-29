#include "editor/editor_history.h"
#include <string.h>

EngineResult editor_history_init(
    EditorHistory *history,
    Allocator *allocator)
{
    if (history == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(history, (int)EDITOR_U32_ZERO, sizeof(EditorHistory));
    history->allocator = allocator;
    history->count = EDITOR_U32_ZERO;
    history->cursor = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_history_cleanup(
    EditorHistory *history)
{
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(history, (int)EDITOR_U32_ZERO, sizeof(EditorHistory));
    return ENGINE_RESULT_OK;
}

EngineResult editor_history_push(
    EditorHistory *history,
    const EditorCommand *command)
{
    if (history == NULL || command == NULL || command->apply_fn == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (command->payload_size > sizeof(command->before_state)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (history->cursor < history->count) {
        history->count = history->cursor;
    }
    if (history->count >= EDITOR_HISTORY_MAX_COMMANDS) {
        for (uint32_t idx = EDITOR_U32_ZERO; idx < EDITOR_HISTORY_MAX_COMMANDS - EDITOR_U32_ONE; idx += EDITOR_U32_ONE) {
            history->commands[idx] = history->commands[idx + EDITOR_U32_ONE];
        }
        history->count = EDITOR_HISTORY_MAX_COMMANDS - EDITOR_U32_ONE;
        history->cursor = history->count;
    }
    history->commands[history->cursor] = *command;
    history->cursor += EDITOR_U32_ONE;
    history->count = history->cursor;
    return ENGINE_RESULT_OK;
}

EngineResult editor_history_undo(
    EditorHistory *history)
{
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (history->cursor == EDITOR_U32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    history->cursor -= EDITOR_U32_ONE;
    const EditorCommand *cmd = &history->commands[history->cursor];
    return cmd->apply_fn(cmd->user_data, cmd->before_state, cmd->payload_size);
}

EngineResult editor_history_redo(
    EditorHistory *history)
{
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (history->cursor >= history->count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    const EditorCommand *cmd = &history->commands[history->cursor];
    history->cursor += EDITOR_U32_ONE;
    return cmd->apply_fn(cmd->user_data, cmd->after_state, cmd->payload_size);
}

bool editor_history_can_undo(
    const EditorHistory *history)
{
    if (history == NULL) {
        return false;
    }
    return history->cursor > EDITOR_U32_ZERO;
}

bool editor_history_can_redo(
    const EditorHistory *history)
{
    if (history == NULL) {
        return false;
    }
    return history->cursor < history->count;
}

EngineResult editor_history_clear(
    EditorHistory *history)
{
    if (history == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    history->count = EDITOR_U32_ZERO;
    history->cursor = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}
