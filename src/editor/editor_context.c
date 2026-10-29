#include "editor/editor_context.h"
#include <string.h>

EngineResult editor_context_init(
    EditorContext *ctx,
    Allocator *allocator)
{
    if (ctx == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctx, (int)EDITOR_U32_ZERO, sizeof(EditorContext));
    ctx->allocator = allocator;
    ctx->mode = EDITOR_MODE_2D;
    ctx->tool = EDITOR_TOOL_SELECT;
    ctx->has_selection = false;
    ctx->is_scene_dirty = false;
    ctx->is_playing = false;
    ctx->play_time = EDITOR_F32_ZERO;
    ctx->time_scale = EDITOR_F32_ONE;
    ctx->entity_count = EDITOR_ENTITIES_INITIAL_COUNT;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_cleanup(
    EditorContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(ctx, (int)EDITOR_U32_ZERO, sizeof(EditorContext));
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_set_mode(
    EditorContext *ctx,
    EditorMode mode)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->mode = mode;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_set_tool(
    EditorContext *ctx,
    EditorTool tool)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->tool = tool;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_select_entity(
    EditorContext *ctx,
    Handle entity)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->selected_entity = entity;
    ctx->has_selection = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_clear_selection(
    EditorContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(&ctx->selected_entity, (int)EDITOR_U32_ZERO, sizeof(Handle));
    ctx->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_set_dirty(
    EditorContext *ctx,
    bool dirty)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->is_scene_dirty = dirty;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_set_play_state(
    EditorContext *ctx,
    bool is_playing)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ctx->is_playing = is_playing;
    if (is_playing) {
        ctx->mode = EDITOR_MODE_PLAY;
    } else {
        ctx->mode = EDITOR_MODE_2D;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_advance_play_time(
    EditorContext *ctx,
    float delta_seconds)
{
    if (ctx == NULL || delta_seconds < EDITOR_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->is_playing) {
        ctx->play_time += delta_seconds * ctx->time_scale;
    }
    return ENGINE_RESULT_OK;
}

void editor_context_set_mouse_pos(
    EditorContext *ctx,
    float x,
    float y)
{
    if (ctx != NULL) {
        ctx->mouse_x = x;
        ctx->mouse_y = y;
    }
}

void editor_context_set_mouse_down(
    EditorContext *ctx,
    bool is_down)
{
    if (ctx != NULL) {
        ctx->is_mouse_down = is_down;
    }
}

EngineResult editor_context_add_entity(
    EditorContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->entity_count < EDITOR_ENTITIES_MAX_COUNT) {
        ctx->entity_count += EDITOR_U32_ONE;
        ctx->selected_entity = resource_handle_make(ctx->entity_count - EDITOR_U32_ONE, (uint16_t)EDITOR_U32_ONE, (uint16_t)EDITOR_U32_ONE);
        ctx->has_selection = true;
        ctx->is_scene_dirty = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_remove_entity(
    EditorContext *ctx)
{
    if (ctx == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ctx->entity_count > EDITOR_U32_ONE) {
        ctx->entity_count -= EDITOR_U32_ONE;
        if (ctx->selected_entity.slot_index >= ctx->entity_count) {
            ctx->selected_entity.slot_index = ctx->entity_count - EDITOR_U32_ONE;
        }
        ctx->is_scene_dirty = true;
    }
    return ENGINE_RESULT_OK;
}
