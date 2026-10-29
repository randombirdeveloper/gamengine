#ifndef EDITOR_EDITOR_DRAG_DROP_H
#define EDITOR_EDITOR_DRAG_DROP_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_drag_drop_defs.h"

typedef struct EditorDragDrop {
    bool is_dragging;
    EditorDragDropType type;
    uint32_t payload_id;
    char label[DRAG_DROP_LABEL_MAX_LEN];
    float start_x;
    float start_y;
    float current_x;
    float current_y;
    float delta_x;
    float delta_y;
    float threshold_px;
} EditorDragDrop;

ENGINE_NODISCARD EngineResult editor_drag_drop_init(
    EditorDragDrop *dd);

ENGINE_NODISCARD EngineResult editor_drag_drop_start(
    EditorDragDrop *dd,
    EditorDragDropType type,
    uint32_t payload_id,
    const char *label,
    float start_x,
    float start_y);

ENGINE_NODISCARD EngineResult editor_drag_drop_update(
    EditorDragDrop *dd,
    float current_x,
    float current_y);

ENGINE_NODISCARD EngineResult editor_drag_drop_drop(
    EditorDragDrop *dd,
    float drop_x,
    float drop_y,
    EditorDropTarget target,
    uint32_t *out_payload_id,
    EditorDragDropType *out_type);

ENGINE_NODISCARD EngineResult editor_drag_drop_cancel(
    EditorDragDrop *dd);

ENGINE_NODISCARD bool editor_drag_drop_is_active(
    const EditorDragDrop *dd);

ENGINE_NODISCARD EngineResult editor_drag_drop_get_delta(
    const EditorDragDrop *dd,
    float *out_dx,
    float *out_dy);

ENGINE_NODISCARD EngineResult editor_drag_drop_render_ghost(
    const EditorDragDrop *dd,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h);

#endif
