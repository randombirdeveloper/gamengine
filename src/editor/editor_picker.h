#ifndef EDITOR_EDITOR_PICKER_H
#define EDITOR_EDITOR_PICKER_H

#include "editor/editor_defs.h"
#include "math/aabb3.h"
#include "math/ray3.h"

typedef struct EditorPickerItem {
    Handle entity;
    AABB3 bounds;
} EditorPickerItem;

typedef struct EditorPickerHit {
    Handle entity;
    float distance;
    Vec3 point;
} EditorPickerHit;

typedef struct EditorPicker {
    EditorPickerItem items[EDITOR_PICKER_MAX_ITEMS];
    uint32_t item_count;
} EditorPicker;

ENGINE_NODISCARD EngineResult editor_picker_init(
    EditorPicker *picker);

EngineResult editor_picker_clear(
    EditorPicker *picker);

ENGINE_NODISCARD EngineResult editor_picker_register_entity(
    EditorPicker *picker,
    Handle entity,
    AABB3 bounds);

ENGINE_NODISCARD EngineResult editor_picker_raycast(
    const EditorPicker *picker,
    Ray3 ray,
    EditorPickerHit *out_hit);

#endif
