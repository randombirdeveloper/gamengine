#ifndef EDITOR_EDITOR_OVERLAY_H
#define EDITOR_EDITOR_OVERLAY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_asset_browser.h"
#include "editor/editor_attribute_editor.h"
#include "editor/editor_context.h"
#include "editor/editor_context_menu.h"
#include "editor/editor_layout_presets.h"
#include "editor/editor_overlay_defs.h"
#include "editor/editor_view.h"
#include "memory/allocator.h"

typedef struct EditorOverlay EditorOverlay;

ENGINE_NODISCARD EngineResult editor_overlay_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    EditorOverlay **out_overlay);

ENGINE_NODISCARD EngineResult editor_overlay_destroy(
    EditorOverlay *overlay);

ENGINE_NODISCARD bool editor_overlay_is_active(
    const EditorOverlay *overlay);

void editor_overlay_set_active(
    EditorOverlay *overlay,
    bool active);

void editor_overlay_toggle(
    EditorOverlay *overlay);

bool editor_overlay_handle_key_down(
    EditorOverlay *overlay,
    uint32_t scancode);

void editor_overlay_handle_mouse_motion(
    EditorOverlay *overlay,
    float mouse_x,
    float mouse_y);

bool editor_overlay_handle_mouse_button(
    EditorOverlay *overlay,
    uint32_t button,
    bool is_down,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult editor_overlay_render(
    EditorOverlay *overlay,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD EditorContext *editor_overlay_get_context(
    EditorOverlay *overlay);

ENGINE_NODISCARD EditorContextMenu *editor_overlay_get_context_menu(
    EditorOverlay *overlay);

ENGINE_NODISCARD EditorAssetBrowser *editor_overlay_get_asset_browser(
    EditorOverlay *overlay);

ENGINE_NODISCARD EditorAttributeEditor *editor_overlay_get_attribute_editor(
    EditorOverlay *overlay);

ENGINE_NODISCARD EditorLayoutPreset editor_overlay_get_layout_preset(
    const EditorOverlay *overlay);

void editor_overlay_set_layout_preset(
    EditorOverlay *overlay,
    EditorLayoutPreset preset);

#endif
