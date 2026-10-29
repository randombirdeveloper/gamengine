#ifndef EDITOR_EDITOR_CONTEXT_H
#define EDITOR_EDITOR_CONTEXT_H

#include "editor/editor_defs.h"

typedef struct EditorContext {
    Allocator *allocator;
    EditorMode mode;
    EditorTool tool;
    Handle selected_entity;
    bool has_selection;
    bool is_scene_dirty;
    bool is_playing;
    float play_time;
    float time_scale;
    float mouse_x;
    float mouse_y;
    bool is_mouse_down;
    uint32_t entity_count;
} EditorContext;

ENGINE_NODISCARD EngineResult editor_context_init(
    EditorContext *ctx,
    Allocator *allocator);

EngineResult editor_context_cleanup(
    EditorContext *ctx);

ENGINE_NODISCARD EngineResult editor_context_set_mode(
    EditorContext *ctx,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_context_set_tool(
    EditorContext *ctx,
    EditorTool tool);

ENGINE_NODISCARD EngineResult editor_context_select_entity(
    EditorContext *ctx,
    Handle entity);

EngineResult editor_context_clear_selection(
    EditorContext *ctx);

EngineResult editor_context_set_dirty(
    EditorContext *ctx,
    bool dirty);

EngineResult editor_context_set_play_state(
    EditorContext *ctx,
    bool is_playing);

ENGINE_NODISCARD EngineResult editor_context_advance_play_time(
    EditorContext *ctx,
    float delta_seconds);

void editor_context_set_mouse_pos(
    EditorContext *ctx,
    float x,
    float y);

void editor_context_set_mouse_down(
    EditorContext *ctx,
    bool is_down);

ENGINE_NODISCARD EngineResult editor_context_add_entity(
    EditorContext *ctx);

ENGINE_NODISCARD EngineResult editor_context_remove_entity(
    EditorContext *ctx);

#endif
