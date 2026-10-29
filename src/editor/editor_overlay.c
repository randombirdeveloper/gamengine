#include "editor/editor_overlay.h"
#include <stddef.h>
#include "editor/editor_defs.h"
#include "memory/memory_defs.h"
#include "platform/platform_defs.h"

struct EditorOverlay {
    Allocator *allocator;
    EditorContext context;
    EditorView *view;
    EditorContextMenu context_menu;
    EditorAssetBrowser asset_browser;
    EditorAttributeEditor attr_editor;
    EditorLayoutPreset layout_preset;
    bool is_active;
    uint32_t width;
    uint32_t height;
};

EngineResult editor_overlay_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    EditorOverlay **out_overlay)
{
    if (allocator == NULL || out_overlay == NULL || width == EDITOR_U32_ZERO || height == EDITOR_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_overlay = NULL;
    EditorOverlay *overlay = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(EditorOverlay), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&overlay);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    overlay->allocator = allocator;
    overlay->width = width;
    overlay->height = height;
    overlay->is_active = false;
    res = editor_context_init(&overlay->context, allocator);
    if (res == ENGINE_RESULT_OK) { res = editor_view_create(allocator, width, height, &overlay->view); }
    if (res == ENGINE_RESULT_OK) { res = editor_context_menu_init(&overlay->context_menu); }
    if (res == ENGINE_RESULT_OK) { res = editor_asset_browser_init(&overlay->asset_browser); }
    if (res == ENGINE_RESULT_OK) { res = editor_attr_editor_init(&overlay->attr_editor); }
    overlay->layout_preset = EDITOR_LAYOUT_2_BY_3;
    if (res != ENGINE_RESULT_OK) {
        if (overlay->view != NULL) {
            engine_result_ignore(editor_view_destroy(overlay->view));
        }
        engine_result_ignore(allocator_free(allocator, overlay, sizeof(EditorOverlay)));
        return res;
    }
    *out_overlay = overlay;
    return ENGINE_RESULT_OK;
}

EngineResult editor_overlay_destroy(EditorOverlay *overlay)
{
    if (overlay == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *alloc = overlay->allocator;
    if (overlay->view != NULL) {
        engine_result_ignore(editor_view_destroy(overlay->view));
    }
    return allocator_free(alloc, overlay, sizeof(EditorOverlay));
}

bool editor_overlay_is_active(const EditorOverlay *overlay) { return (overlay != NULL) && overlay->is_active; }
void editor_overlay_set_active(EditorOverlay *overlay, bool active) { if (overlay != NULL) { overlay->is_active = active; } }
void editor_overlay_toggle(EditorOverlay *overlay) { if (overlay != NULL) { overlay->is_active = !overlay->is_active; } }

static bool handle_editor_keys(EditorOverlay *overlay, uint32_t scancode)
{
    if (scancode == PLATFORM_SCANCODE_F2) {
        EditorMode next = (overlay->context.mode == EDITOR_MODE_2D) ? EDITOR_MODE_3D : EDITOR_MODE_2D;
        engine_result_ignore(editor_context_set_mode(&overlay->context, next));
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_SPACE) {
        engine_result_ignore(editor_context_set_play_state(&overlay->context, !overlay->context.is_playing));
        return true;
    }
    if (scancode >= PLATFORM_SCANCODE_1 && scancode <= PLATFORM_SCANCODE_4) {
        engine_result_ignore(editor_context_set_tool(&overlay->context, (EditorTool)(scancode - PLATFORM_SCANCODE_1)));
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_DELETE) {
        engine_result_ignore(editor_context_remove_entity(&overlay->context));
        engine_result_ignore(editor_context_clear_selection(&overlay->context));
        return true;
    }
    if (scancode == EDITOR_SCANCODE_KEY_N) {
        engine_result_ignore(editor_context_add_entity(&overlay->context));
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_S) {
        engine_result_ignore(editor_context_set_dirty(&overlay->context, false));
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_UP) {
        uint32_t curr_idx = overlay->context.has_selection ? overlay->context.selected_entity.slot_index : EDITOR_OVERLAY_DEFAULT_SELECT;
        uint32_t next_idx = (curr_idx > EDITOR_OVERLAY_MIN_SELECT) ? (curr_idx - EDITOR_OVERLAY_STEP) : EDITOR_OVERLAY_MIN_SELECT;
        Handle h = resource_handle_make(next_idx, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&overlay->context, h));
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_DOWN) {
        uint32_t curr_idx = overlay->context.has_selection ? overlay->context.selected_entity.slot_index : EDITOR_OVERLAY_DEFAULT_SELECT;
        uint32_t next_idx = (curr_idx + EDITOR_OVERLAY_STEP < overlay->context.entity_count) ? (curr_idx + EDITOR_OVERLAY_STEP) : curr_idx;
        Handle h = resource_handle_make(next_idx, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&overlay->context, h));
        return true;
    }
    return false;
}

bool editor_overlay_handle_key_down(EditorOverlay *overlay, uint32_t scancode)
{
    if (overlay == NULL) {
        return false;
    }
    if (scancode == PLATFORM_SCANCODE_F1 || scancode == PLATFORM_SCANCODE_TAB) {
        editor_overlay_toggle(overlay);
        return true;
    }
    if (overlay->is_active) {
        return handle_editor_keys(overlay, scancode);
    }
    return false;
}

EngineResult editor_overlay_render(
    EditorOverlay *overlay,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height)
{
    if (overlay == NULL || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!overlay->is_active) {
        return ENGINE_RESULT_OK;
    }
    if (width != overlay->width || height != overlay->height) {
        overlay->width = width;
        overlay->height = height;
        engine_result_ignore(editor_view_resize(overlay->view, width, height));
    }
    return editor_view_render(overlay->view, &overlay->context, pixels, width, height);
}

void editor_overlay_handle_mouse_motion(
    EditorOverlay *overlay,
    float mouse_x,
    float mouse_y)
{
    if (overlay != NULL) {
        if (overlay->is_active && overlay->context.is_mouse_down) {
            if (mouse_x >= EDITOR_OVERLAY_VP_MIN_X && mouse_x <= EDITOR_OVERLAY_VP_MAX_X &&
                mouse_y >= EDITOR_OVERLAY_VP_MIN_Y && mouse_y <= EDITOR_OVERLAY_VP_MAX_Y) {
                if (overlay->context.tool == EDITOR_TOOL_TRANSLATE && overlay->context.has_selection) {
                    overlay->context.is_scene_dirty = true;
                }
            }
        }
        editor_context_set_mouse_pos(&overlay->context, mouse_x, mouse_y);
    }
}

static bool handle_left_click(EditorOverlay *overlay, float mx, float my)
{
    if (my < EDITOR_OVERLAY_TB_HEIGHT) {
        if (mx >= EDITOR_OVERLAY_LAYOUT_MIN_X && mx <= EDITOR_OVERLAY_LAYOUT_MAX_X) {
            overlay->layout_preset = editor_layout_next_preset(overlay->layout_preset);
            return true;
        }
        if (mx >= EDITOR_OVERLAY_MODE_MIN_X && mx <= EDITOR_OVERLAY_MODE_MAX_X) {
            EditorMode next = (overlay->context.mode == EDITOR_MODE_2D) ? EDITOR_MODE_3D : EDITOR_MODE_2D;
            engine_result_ignore(editor_context_set_mode(&overlay->context, next));
            return true;
        }
        float mid_x = (float)overlay->width * EDITOR_OVERLAY_HALF_RATIO;
        if (mx >= mid_x - EDITOR_OVERLAY_PLAY_HALF_WIDTH && mx <= mid_x + EDITOR_OVERLAY_PLAY_HALF_WIDTH) {
            engine_result_ignore(editor_context_set_play_state(&overlay->context, !overlay->context.is_playing));
            return true;
        }
        uint32_t next_tool = ((uint32_t)overlay->context.tool + EDITOR_OVERLAY_STEP) % EDITOR_OVERLAY_TOTAL_TOOLS;
        engine_result_ignore(editor_context_set_tool(&overlay->context, (EditorTool)next_tool));
        return true;
    }
    if (mx <= EDITOR_OVERLAY_HIER_MAX_X && my >= EDITOR_OVERLAY_HIER_MIN_Y && my < (float)overlay->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        if (mx >= EDITOR_OVERLAY_CREATE_MIN_X && mx <= EDITOR_OVERLAY_CREATE_MAX_X && my <= EDITOR_OVERLAY_CREATE_MAX_Y) {
            engine_result_ignore(editor_context_add_entity(&overlay->context));
            return true;
        }
        if (my > EDITOR_OVERLAY_CREATE_MAX_Y) {
            uint32_t row = (uint32_t)((my - EDITOR_OVERLAY_CREATE_MAX_Y) / EDITOR_OVERLAY_HIER_ROW_H);
            if (row < overlay->context.entity_count) {
                Handle h = resource_handle_make(row, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
                engine_result_ignore(editor_context_select_entity(&overlay->context, h));
                return true;
            }
        }
    }
    if (my >= (float)overlay->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        Handle h = resource_handle_make(EDITOR_OVERLAY_ASSET_SPECIAL_ID, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&overlay->context, h));
        return true;
    }
    if (mx >= EDITOR_OVERLAY_VP_MIN_X && mx <= (float)overlay->width - EDITOR_OVERLAY_INSP_WIDTH_PAD && my >= EDITOR_OVERLAY_VP_MIN_Y && my < (float)overlay->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        Handle h = resource_handle_make(EDITOR_OVERLAY_ENTITY_PLAYER, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&overlay->context, h));
        return true;
    }
    return false;
}

bool editor_overlay_handle_mouse_button(
    EditorOverlay *overlay,
    uint32_t button,
    bool is_down,
    float mouse_x,
    float mouse_y)
{
    if (overlay == NULL || !overlay->is_active) {
        return false;
    }
    editor_context_set_mouse_pos(&overlay->context, mouse_x, mouse_y);
    editor_context_set_mouse_down(&overlay->context, is_down);
    if (!is_down) {
        return false;
    }
    if (button == (uint32_t)PLATFORM_MOUSE_BUTTON_RIGHT) {
        if (mouse_y >= (float)overlay->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
            engine_result_ignore(editor_context_menu_open(&overlay->context_menu, mouse_x, mouse_y));
            return true;
        }
        return false;
    }
    if (button != (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT) {
        return false;
    }
    if (editor_context_menu_is_open(&overlay->context_menu)) {
        engine_result_ignore(editor_context_menu_close(&overlay->context_menu));
        return true;
    }
    return handle_left_click(overlay, mouse_x, mouse_y);
}

EditorContext *editor_overlay_get_context(EditorOverlay *overlay) { return (overlay != NULL) ? &overlay->context : NULL; }
EditorContextMenu *editor_overlay_get_context_menu(EditorOverlay *overlay) { return (overlay != NULL) ? &overlay->context_menu : NULL; }
EditorAssetBrowser *editor_overlay_get_asset_browser(EditorOverlay *overlay) { return (overlay != NULL) ? &overlay->asset_browser : NULL; }
EditorAttributeEditor *editor_overlay_get_attribute_editor(EditorOverlay *overlay) { return (overlay != NULL) ? &overlay->attr_editor : NULL; }
EditorLayoutPreset editor_overlay_get_layout_preset(const EditorOverlay *overlay) { return (overlay != NULL) ? overlay->layout_preset : EDITOR_LAYOUT_2_BY_3; }
void editor_overlay_set_layout_preset(EditorOverlay *overlay, EditorLayoutPreset preset) { if (overlay != NULL) { overlay->layout_preset = preset; } }
