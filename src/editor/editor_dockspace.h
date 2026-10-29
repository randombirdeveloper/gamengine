#ifndef EDITOR_EDITOR_DOCKSPACE_H
#define EDITOR_EDITOR_DOCKSPACE_H

#include "editor/editor_defs.h"

typedef struct EditorDockPanel {
    uint32_t id;
    char name[EDITOR_PANEL_NAME_MAX_LEN];
    EditorDockSlot slot;
    UiRect bounds;
    bool is_open;
    bool is_focused;
} EditorDockPanel;

typedef struct EditorDockspace {
    Allocator *allocator;
    EditorDockPanel panels[EDITOR_PANEL_MAX_COUNT];
    uint32_t panel_count;
    UiRect container_bounds;
    float left_ratio;
    float right_ratio;
    float bottom_ratio;
} EditorDockspace;

ENGINE_NODISCARD EngineResult editor_dockspace_init(
    EditorDockspace *dockspace,
    Allocator *allocator);

EngineResult editor_dockspace_cleanup(
    EditorDockspace *dockspace);

ENGINE_NODISCARD EngineResult editor_dockspace_register_panel(
    EditorDockspace *dockspace,
    uint32_t panel_id,
    const char *name,
    EditorDockSlot slot);

ENGINE_NODISCARD EngineResult editor_dockspace_set_container_bounds(
    EditorDockspace *dockspace,
    UiRect bounds);

ENGINE_NODISCARD EngineResult editor_dockspace_set_split_ratios(
    EditorDockspace *dockspace,
    float left_ratio,
    float right_ratio,
    float bottom_ratio);

ENGINE_NODISCARD EngineResult editor_dockspace_recalculate(
    EditorDockspace *dockspace);

ENGINE_NODISCARD EngineResult editor_dockspace_set_panel_open(
    EditorDockspace *dockspace,
    uint32_t panel_id,
    bool is_open);

ENGINE_NODISCARD EngineResult editor_dockspace_get_panel(
    const EditorDockspace *dockspace,
    uint32_t panel_id,
    const EditorDockPanel **out_panel);

#endif
