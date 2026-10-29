#ifndef EDITOR_EDITOR_HISTORY_H
#define EDITOR_EDITOR_HISTORY_H

#include "editor/editor_defs.h"

typedef EngineResult (*EditorCommandApplyFn)(
    void *user_data,
    const void *state_payload,
    size_t payload_size);

typedef struct EditorCommand {
    uint32_t command_id;
    Handle target_entity;
    uint8_t before_state[EDITOR_COMMAND_PAYLOAD_MAX_BYTES];
    uint8_t after_state[EDITOR_COMMAND_PAYLOAD_MAX_BYTES];
    size_t payload_size;
    EditorCommandApplyFn apply_fn;
    void *user_data;
} EditorCommand;

typedef struct EditorHistory {
    Allocator *allocator;
    EditorCommand commands[EDITOR_HISTORY_MAX_COMMANDS];
    uint32_t count;
    uint32_t cursor;
} EditorHistory;

ENGINE_NODISCARD EngineResult editor_history_init(
    EditorHistory *history,
    Allocator *allocator);

EngineResult editor_history_cleanup(
    EditorHistory *history);

ENGINE_NODISCARD EngineResult editor_history_push(
    EditorHistory *history,
    const EditorCommand *command);

ENGINE_NODISCARD EngineResult editor_history_undo(
    EditorHistory *history);

ENGINE_NODISCARD EngineResult editor_history_redo(
    EditorHistory *history);

bool editor_history_can_undo(
    const EditorHistory *history);

bool editor_history_can_redo(
    const EditorHistory *history);

EngineResult editor_history_clear(
    EditorHistory *history);

#endif
