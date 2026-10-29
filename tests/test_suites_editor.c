#include "test_suites_editor.h"
#include "editor/test_editor_camera.h"
#include "editor/test_editor_context.h"
#include "editor/test_editor_dockspace.h"
#include "editor/test_editor_gizmo.h"
#include "editor/test_editor_grid.h"
#include "editor/test_editor_history.h"
#include "editor/test_editor_panel_assets.h"
#include "editor/test_editor_panel_console.h"
#include "editor/test_editor_panel_hierarchy.h"
#include "editor/test_editor_panel_inspector.h"
#include "editor/test_editor_picker.h"
#include "editor/test_editor_font.h"
#include "editor/test_editor_panels_draw.h"
#include "editor/test_editor_view.h"
#include "editor/test_editor_overlay.h"
#include "editor/test_editor_item_palette.h"
#include "editor/test_editor_menu_bar.h"
#include "editor/test_editor_dialog_proj.h"
#include "editor/test_editor_theme.h"
#include "editor/test_editor_layout_presets.h"
#include "editor/test_editor_asset_browser.h"
#include "editor/test_editor_context_menu.h"
#include "editor/test_editor_attribute_editor.h"
#include "editor/test_editor_component_modal.h"
#include "editor/test_editor_physics_debug.h"
#include "editor/test_editor_tile_painter.h"
#include "editor/test_editor_camera_preview.h"
#include "editor/test_editor_sim_controller.h"
#include "editor/test_editor_profiler_hud.h"
#include "editor/test_editor_drag_drop.h"
#include "editor/test_editor_camera_controller.h"
#include "editor/test_editor_build.h"
#include "editor/test_editor_app.h"
#include "editor/test_editor_main.h"

void test_suites_editor_register(TestRunner *runner)
{
    test_editor_context_register_suite(runner);
    test_editor_history_register_suite(runner);
    test_editor_dockspace_register_suite(runner);
    test_editor_camera_register_suite(runner);
    test_editor_gizmo_register_suite(runner);
    test_editor_picker_register_suite(runner);
    test_editor_grid_register_suite(runner);
    test_editor_panel_hierarchy_register_suite(runner);
    test_editor_panel_inspector_register_suite(runner);
    test_editor_panel_assets_register_suite(runner);
    test_editor_panel_console_register_suite(runner);
    test_editor_font_register_suite(runner);
    test_editor_panels_draw_register_suite(runner);
    test_editor_view_register_suite(runner);
    test_editor_overlay_register_suite(runner);
    test_editor_item_palette_register_suite(runner);
    test_editor_menu_bar_register_suite(runner);
    test_editor_dialog_proj_register_suite(runner);
    test_editor_theme_register_suite(runner);
    test_editor_layout_presets_register_suite(runner);
    test_editor_asset_browser_register_suite(runner);
    test_editor_context_menu_register_suite(runner);
    test_editor_attribute_editor_register_suite(runner);
    test_editor_component_modal_register_suite(runner);
    test_editor_physics_debug_register_suite(runner);
    test_editor_tile_painter_register_suite(runner);
    test_editor_camera_preview_register_suite(runner);
    test_editor_sim_controller_register_suite(runner);
    test_editor_profiler_hud_register_suite(runner);
    test_editor_drag_drop_register_suite(runner);
    test_editor_camera_controller_register_suite(runner);
    test_editor_build_register_suite(runner);
    test_editor_app_register_suite(runner);
    test_editor_main_register_suite(runner);
}
