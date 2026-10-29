#ifndef EDITOR_EDITOR_VIEW_H
#define EDITOR_EDITOR_VIEW_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_context.h"
#include "editor/editor_dockspace.h"
#include "editor/editor_view_defs.h"
#include "memory/allocator.h"

typedef struct EditorView EditorView;

ENGINE_NODISCARD EngineResult editor_view_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    EditorView **out_view);

ENGINE_NODISCARD EngineResult editor_view_destroy(
    EditorView *view);

ENGINE_NODISCARD EngineResult editor_view_resize(
    EditorView *view,
    uint32_t new_width,
    uint32_t new_height);

ENGINE_NODISCARD EngineResult editor_view_render(
    EditorView *view,
    const EditorContext *context,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD uint32_t editor_view_get_width(
    const EditorView *view);

ENGINE_NODISCARD uint32_t editor_view_get_height(
    const EditorView *view);

#endif
