#include "editor/editor_overlay.h"
#include <stddef.h>
#include "editor/editor_defs.h"
#include "memory/memory_defs.h"
#include "platform/platform_defs.h"

struct EditorOverlay {
    Allocator *allocator;
    EditorContext context;
    EditorView *view;
    EditorMenuBar menu_bar;
    EditorDragDrop drag_drop;
    EditorCamera camera;
    EditorCameraController cam_ctrl;
    EditorBuild game_builder;
    EditorContextMenu context_menu;
    EditorAssetBrowser asset_browser;
    EditorAttributeEditor attr_editor;
    EditorProjectDialog project_dialog;
    EditorComponentModal comp_modal;
    EditorLayoutPreset layout_preset;
    bool is_active;
    uint32_t width;
    uint32_t height;
};
static EngineResult init_overlay_subsystems(EditorOverlay *o, Allocator *alloc, uint32_t w, uint32_t h)
{
    EngineResult res = editor_context_init(&o->context, alloc);
    if (res == ENGINE_RESULT_OK) { res = editor_view_create(alloc, w, h, &o->view); }
    if (res == ENGINE_RESULT_OK) { res = editor_menu_bar_init(&o->menu_bar); }
    if (res == ENGINE_RESULT_OK) { res = editor_drag_drop_init(&o->drag_drop); }
    if (res == ENGINE_RESULT_OK) { res = editor_camera_init(&o->camera, EDITOR_MODE_3D); }
    if (res == ENGINE_RESULT_OK) { res = editor_camera_controller_init(&o->cam_ctrl, &o->camera); }
    if (res == ENGINE_RESULT_OK) { res = editor_build_init(&o->game_builder); }
    if (res == ENGINE_RESULT_OK) { res = editor_context_menu_init(&o->context_menu); }
    if (res == ENGINE_RESULT_OK) { res = editor_asset_browser_init(&o->asset_browser); }
    if (res == ENGINE_RESULT_OK) { res = editor_attr_editor_init(&o->attr_editor); }
    if (res == ENGINE_RESULT_OK) { res = editor_dialog_proj_init(&o->project_dialog); }
    if (res == ENGINE_RESULT_OK) { res = editor_component_modal_init(&o->comp_modal); }
    return res;
}
EngineResult editor_overlay_create(Allocator *alloc, uint32_t w, uint32_t h, EditorOverlay **out_o)
{
    if (alloc == NULL || out_o == NULL || w == EDITOR_U32_ZERO || h == EDITOR_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_o = NULL;
    EditorOverlay *o = NULL;
    EngineResult res = allocator_alloc_zeroed(alloc, sizeof(EditorOverlay), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&o);
    if (res != ENGINE_RESULT_OK) { return res; }
    o->allocator = alloc;
    o->width = w;
    o->height = h;
    o->layout_preset = EDITOR_LAYOUT_2_BY_3;
    res = init_overlay_subsystems(o, alloc, w, h);
    if (res != ENGINE_RESULT_OK) {
        if (o->view != NULL) { engine_result_ignore(editor_view_destroy(o->view)); }
        engine_result_ignore(allocator_free(alloc, o, sizeof(EditorOverlay)));
        return res;
    }
    *out_o = o;
    return ENGINE_RESULT_OK;
}

EngineResult editor_overlay_destroy(EditorOverlay *overlay)
{
    if (overlay == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *alloc = overlay->allocator;
    if (overlay->view != NULL) { engine_result_ignore(editor_view_destroy(overlay->view)); }
    return allocator_free(alloc, overlay, sizeof(EditorOverlay));
}
bool editor_overlay_is_active(const EditorOverlay *o) { return (o != NULL) && o->is_active; }
void editor_overlay_set_active(EditorOverlay *o, bool a) { if (o != NULL) { o->is_active = a; } }
void editor_overlay_toggle(EditorOverlay *o) { if (o != NULL) { o->is_active = !o->is_active; } }
static bool handle_nav_keys(EditorOverlay *o, uint32_t scancode)
{
    if (scancode == PLATFORM_SCANCODE_UP || scancode == PLATFORM_SCANCODE_DOWN) {
        uint32_t cur = o->context.has_selection ? o->context.selected_entity.slot_index : EDITOR_OVERLAY_DEFAULT_SELECT;
        uint32_t nxt = (scancode == PLATFORM_SCANCODE_UP) ?
            ((cur > EDITOR_OVERLAY_MIN_SELECT) ? (cur - EDITOR_OVERLAY_STEP) : EDITOR_OVERLAY_MIN_SELECT) :
            ((cur + EDITOR_OVERLAY_STEP < o->context.entity_count) ? (cur + EDITOR_OVERLAY_STEP) : cur);
        return editor_context_select_entity(&o->context, resource_handle_make(nxt, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY)) == ENGINE_RESULT_OK;
    }
    return false;
}

static bool handle_editor_keys(EditorOverlay *o, uint32_t scancode)
{
    if (scancode == PLATFORM_SCANCODE_F2) {
        engine_result_ignore(editor_camera_controller_toggle_mode(&o->cam_ctrl));
        o->context.mode = o->camera.mode;
        return true;
    }
    if (scancode == PLATFORM_SCANCODE_SPACE) { return editor_context_set_play_state(&o->context, !o->context.is_playing) == ENGINE_RESULT_OK; }
    if (scancode >= PLATFORM_SCANCODE_1 && scancode <= PLATFORM_SCANCODE_4) {
        return editor_context_set_tool(&o->context, (EditorTool)(scancode - PLATFORM_SCANCODE_1)) == ENGINE_RESULT_OK;
    }
    if (scancode == PLATFORM_SCANCODE_DELETE) {
        engine_result_ignore(editor_context_remove_entity(&o->context));
        return editor_context_clear_selection(&o->context) == ENGINE_RESULT_OK;
    }
    if (scancode == EDITOR_SCANCODE_KEY_N) { return editor_context_add_entity(&o->context) == ENGINE_RESULT_OK; }
    if (scancode == PLATFORM_SCANCODE_S) { return editor_context_set_dirty(&o->context, false) == ENGINE_RESULT_OK; }
    if (scancode == EDITOR_SCANCODE_KEY_B) { return editor_build_open_dialog(&o->game_builder) == ENGINE_RESULT_OK; }
    if (scancode == EDITOR_SCANCODE_KEY_F && o->context.has_selection) {
        Vec3 target = { (float)o->context.selected_entity.slot_index, EDITOR_F32_ZERO, EDITOR_F32_ZERO };
        return editor_camera_controller_focus(&o->cam_ctrl, target) == ENGINE_RESULT_OK;
    }
    if (scancode == EDITOR_SCANCODE_KEY_H) { return editor_camera_controller_reset(&o->cam_ctrl) == ENGINE_RESULT_OK; }
    return handle_nav_keys(o, scancode);
}

bool editor_overlay_handle_key_down(EditorOverlay *overlay, uint32_t scancode)
{
    if (overlay == NULL) { return false; }
    if (scancode == PLATFORM_SCANCODE_F1 || scancode == PLATFORM_SCANCODE_TAB) {
        editor_overlay_toggle(overlay);
        return true;
    }
    return overlay->is_active ? handle_editor_keys(overlay, scancode) : false;
}

EngineResult editor_overlay_render(EditorOverlay *o, uint32_t *pixels, uint32_t width, uint32_t height)
{
    if (o == NULL || pixels == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!o->is_active) { return ENGINE_RESULT_OK; }
    if (width != o->width || height != o->height) {
        o->width = width;
        o->height = height;
        engine_result_ignore(editor_view_resize(o->view, width, height));
    }
    engine_result_ignore(editor_view_render(o->view, &o->context, pixels, width, height));
    engine_result_ignore(editor_menu_bar_render(&o->menu_bar, pixels, width, height, o->context.mouse_x, o->context.mouse_y));
    if (editor_drag_drop_is_active(&o->drag_drop)) {
        engine_result_ignore(editor_drag_drop_render_ghost(&o->drag_drop, pixels, width, height));
    }
    if (editor_build_is_dialog_open(&o->game_builder)) {
        engine_result_ignore(editor_build_render_dialog(&o->game_builder, pixels, width, height));
    }
    return ENGINE_RESULT_OK;
}

void editor_overlay_handle_mouse_motion(EditorOverlay *o, float mouse_x, float mouse_y)
{
    if (o == NULL || !o->is_active) { return; }
    editor_context_set_mouse_pos(&o->context, mouse_x, mouse_y);
    if (editor_camera_controller_is_navigating(&o->cam_ctrl)) {
        engine_result_ignore(editor_camera_controller_mouse_move(&o->cam_ctrl, mouse_x, mouse_y));
    }
    if (editor_drag_drop_is_active(&o->drag_drop)) {
        engine_result_ignore(editor_drag_drop_update(&o->drag_drop, mouse_x, mouse_y));
    }
}
static void dispatch_menu_action(EditorOverlay *o, uint32_t act)
{
    if (act == (uint32_t)MENU_ACTION_FILE_BUILD || act == (uint32_t)MENU_ACTION_BUILD_EXE) {
        engine_result_ignore(editor_build_open_dialog(&o->game_builder));
    } else if (act == (uint32_t)MENU_ACTION_BUILD_RUN) {
        engine_result_ignore(editor_build_execute_all(&o->game_builder));
    } else if (act == (uint32_t)MENU_ACTION_FILE_NEW || act == (uint32_t)MENU_ACTION_FILE_OPEN) {
        engine_result_ignore(editor_dialog_proj_open(&o->project_dialog, (act == (uint32_t)MENU_ACTION_FILE_NEW) ? PROJECT_DIALOG_NEW : PROJECT_DIALOG_OPEN));
    } else if (act == (uint32_t)MENU_ACTION_FILE_SAVE) {
        engine_result_ignore(editor_context_set_dirty(&o->context, false));
    } else if (act == (uint32_t)MENU_ACTION_EDIT_DELETE) {
        engine_result_ignore(editor_context_remove_entity(&o->context));
        engine_result_ignore(editor_context_clear_selection(&o->context));
    } else if (act >= (uint32_t)MENU_ACTION_GAMEOBJ_EMPTY && act <= (uint32_t)MENU_ACTION_ENTITY_LIGHT) {
        engine_result_ignore(editor_context_add_entity(&o->context));
    } else if (act == (uint32_t)MENU_ACTION_COMP_CATALOG) {
        engine_result_ignore(editor_component_modal_open(&o->comp_modal, o->context.mouse_x, o->context.mouse_y));
    } else if (act == (uint32_t)MENU_ACTION_WIN_LAYOUT_2X3 || act == (uint32_t)MENU_ACTION_WIN_LAYOUT_DEF) {
        o->layout_preset = (act == (uint32_t)MENU_ACTION_WIN_LAYOUT_2X3) ? EDITOR_LAYOUT_2_BY_3 : EDITOR_LAYOUT_DEFAULT;
    }
}

static bool handle_left_click(EditorOverlay *o, float mx, float my)
{
    if (my < EDITOR_OVERLAY_MB_HEIGHT) {
        size_t midx = EDITOR_MENU_ZERO_SZ;
        if (editor_menu_bar_hit_test_menu(&o->menu_bar, mx, my, &midx) == ENGINE_RESULT_OK) {
            return editor_menu_bar_toggle_menu(&o->menu_bar, midx) == ENGINE_RESULT_OK;
        }
    }
    if (o->menu_bar.active_menu_index != EDITOR_MENU_NO_ACTIVE) {
        uint32_t act = EDITOR_U32_ZERO;
        if (editor_menu_bar_hit_test_item(&o->menu_bar, mx, my, &act) == ENGINE_RESULT_OK) {
            uint32_t trig = EDITOR_U32_ZERO;
            engine_result_ignore(editor_menu_bar_trigger_action(&o->menu_bar, act, &trig));
            dispatch_menu_action(o, trig);
            return true;
        }
        return editor_menu_bar_close_all(&o->menu_bar) == ENGINE_RESULT_OK;
    }
    if (my < EDITOR_OVERLAY_TB_HEIGHT) {
        if (mx >= EDITOR_OVERLAY_LAYOUT_MIN_X && mx <= EDITOR_OVERLAY_LAYOUT_MAX_X) {
            o->layout_preset = editor_layout_next_preset(o->layout_preset);
            return true;
        }
        float mid_x = (float)o->width * EDITOR_OVERLAY_HALF_RATIO;
        if (mx >= mid_x - EDITOR_OVERLAY_PLAY_HALF_WIDTH && mx <= mid_x + EDITOR_OVERLAY_PLAY_HALF_WIDTH) {
            return editor_context_set_play_state(&o->context, !o->context.is_playing) == ENGINE_RESULT_OK;
        }
        uint32_t next_tool = ((uint32_t)o->context.tool + EDITOR_OVERLAY_STEP) % EDITOR_OVERLAY_TOTAL_TOOLS;
        return editor_context_set_tool(&o->context, (EditorTool)next_tool) == ENGINE_RESULT_OK;
    }
    if (mx >= EDITOR_OVERLAY_MODE_BTN_X0 && mx <= EDITOR_OVERLAY_MODE_BTN_X1 &&
        my >= EDITOR_OVERLAY_MODE_BTN_Y0 && my <= EDITOR_OVERLAY_MODE_BTN_Y1) {
        engine_result_ignore(editor_camera_controller_toggle_mode(&o->cam_ctrl));
        o->context.mode = o->camera.mode;
        return true;
    }
    if (mx <= EDITOR_OVERLAY_HIER_MAX_X && my >= EDITOR_OVERLAY_HIER_MIN_Y && my < (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        uint32_t row = (uint32_t)((my - EDITOR_OVERLAY_CREATE_MAX_Y) / EDITOR_OVERLAY_HIER_ROW_H);
        if (row < o->context.entity_count) {
            Handle h = resource_handle_make(row, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
            engine_result_ignore(editor_context_select_entity(&o->context, h));
            engine_result_ignore(editor_drag_drop_start(&o->drag_drop, DRAG_DROP_TYPE_HIERARCHY, row, EDITOR_OVERLAY_DEFAULT_DRAG_ENT, mx, my));
            return true;
        }
    }
    if (my >= (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        Handle h = resource_handle_make(EDITOR_OVERLAY_ASSET_SPECIAL_ID, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&o->context, h));
        engine_result_ignore(editor_drag_drop_start(&o->drag_drop, DRAG_DROP_TYPE_ASSET, EDITOR_U32_ZERO, EDITOR_OVERLAY_DEFAULT_DRAG_ASSET, mx, my));
        return true;
    }
    if (mx >= EDITOR_OVERLAY_VP_MIN_X && mx <= (float)o->width - EDITOR_OVERLAY_INSP_WIDTH_PAD && my >= EDITOR_OVERLAY_VP_MIN_Y && my < (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
        Handle h = resource_handle_make(EDITOR_OVERLAY_ENTITY_PLAYER, EDITOR_OVERLAY_GEN_ONE, EDITOR_OVERLAY_TYPE_ENTITY);
        engine_result_ignore(editor_context_select_entity(&o->context, h));
        engine_result_ignore(editor_drag_drop_start(&o->drag_drop, DRAG_DROP_TYPE_ENTITY, EDITOR_OVERLAY_ENTITY_PLAYER, EDITOR_OVERLAY_DEFAULT_DRAG_ENT, mx, my));
        return true;
    }
    return false;
}

bool editor_overlay_handle_mouse_button(EditorOverlay *o, uint32_t btn, bool is_down, float mx, float my)
{
    if (o == NULL || !o->is_active) { return false; }
    editor_context_set_mouse_pos(&o->context, mx, my);
    editor_context_set_mouse_down(&o->context, is_down);

    if (editor_build_is_dialog_open(&o->game_builder) && is_down) {
        bool run_game = false;
        if (editor_build_handle_click(&o->game_builder, mx, my, o->width, o->height, &run_game) == ENGINE_RESULT_OK) {
            return true;
        }
    }
    if (!is_down) {
        if (editor_camera_controller_is_navigating(&o->cam_ctrl)) {
            engine_result_ignore(editor_camera_controller_mouse_up(&o->cam_ctrl, btn));
        }
        if (editor_drag_drop_is_active(&o->drag_drop)) {
            if (mx >= EDITOR_OVERLAY_VP_MIN_X && mx <= (float)o->width - EDITOR_OVERLAY_INSP_WIDTH_PAD &&
                my >= EDITOR_OVERLAY_VP_MIN_Y && my < (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
                if (o->drag_drop.type == DRAG_DROP_TYPE_ASSET || o->drag_drop.type == DRAG_DROP_TYPE_PALETTE) {
                    engine_result_ignore(editor_context_add_entity(&o->context));
                }
            }
            uint32_t pid = EDITOR_U32_ZERO;
            EditorDragDropType dt = DRAG_DROP_TYPE_NONE;
            engine_result_ignore(editor_drag_drop_drop(&o->drag_drop, mx, my, DROP_TARGET_VIEWPORT, &pid, &dt));
        }
        return false;
    }
    if (btn == (uint32_t)PLATFORM_MOUSE_BUTTON_RIGHT) {
        if (mx >= EDITOR_OVERLAY_VP_MIN_X && mx <= (float)o->width - EDITOR_OVERLAY_INSP_WIDTH_PAD &&
            my >= EDITOR_OVERLAY_VP_MIN_Y && my < (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
            return editor_camera_controller_mouse_down(&o->cam_ctrl, CAM_CTRL_MOUSE_RIGHT, mx, my, false) == ENGINE_RESULT_OK;
        }
        if (my >= (float)o->height * EDITOR_OVERLAY_MAIN_HEIGHT_RATIO) {
            return editor_context_menu_open(&o->context_menu, mx, my) == ENGINE_RESULT_OK;
        }
        return false;
    }
    if (btn == (uint32_t)PLATFORM_MOUSE_BUTTON_MIDDLE) {
        if (mx >= EDITOR_OVERLAY_VP_MIN_X && mx <= (float)o->width - EDITOR_OVERLAY_INSP_WIDTH_PAD) {
            return editor_camera_controller_mouse_down(&o->cam_ctrl, CAM_CTRL_MOUSE_MIDDLE, mx, my, false) == ENGINE_RESULT_OK;
        }
    }
    if (btn != (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT) { return false; }
    if (editor_context_menu_is_open(&o->context_menu)) {
        return editor_context_menu_close(&o->context_menu) == ENGINE_RESULT_OK;
    }
    return handle_left_click(o, mx, my);
}

EditorContext *editor_overlay_get_context(EditorOverlay *o) { return (o != NULL) ? &o->context : NULL; }
EditorMenuBar *editor_overlay_get_menu_bar(EditorOverlay *o) { return (o != NULL) ? &o->menu_bar : NULL; }
EditorDragDrop *editor_overlay_get_drag_drop(EditorOverlay *o) { return (o != NULL) ? &o->drag_drop : NULL; }
EditorCamera *editor_overlay_get_camera(EditorOverlay *o) { return (o != NULL) ? &o->camera : NULL; }
EditorCameraController *editor_overlay_get_camera_controller(EditorOverlay *o) { return (o != NULL) ? &o->cam_ctrl : NULL; }
EditorBuild *editor_overlay_get_build(EditorOverlay *o) { return (o != NULL) ? &o->game_builder : NULL; }
EditorContextMenu *editor_overlay_get_context_menu(EditorOverlay *o) { return (o != NULL) ? &o->context_menu : NULL; }
EditorAssetBrowser *editor_overlay_get_asset_browser(EditorOverlay *o) { return (o != NULL) ? &o->asset_browser : NULL; }
EditorAttributeEditor *editor_overlay_get_attribute_editor(EditorOverlay *o) { return (o != NULL) ? &o->attr_editor : NULL; }
EditorLayoutPreset editor_overlay_get_layout_preset(const EditorOverlay *o) { return (o != NULL) ? o->layout_preset : EDITOR_LAYOUT_2_BY_3; }
void editor_overlay_set_layout_preset(EditorOverlay *o, EditorLayoutPreset p) { if (o != NULL) { o->layout_preset = p; } }
