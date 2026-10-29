add_library(engine_editor STATIC
    src/editor/editor_defs.h
    src/editor/editor_context.h
    src/editor/editor_context.c
    src/editor/editor_history.h
    src/editor/editor_history.c
    src/editor/editor_dockspace.h
    src/editor/editor_dockspace.c
    src/editor/editor_camera.h
    src/editor/editor_camera.c
    src/editor/editor_gizmo.h
    src/editor/editor_gizmo.c
    src/editor/editor_picker.h
    src/editor/editor_picker.c
    src/editor/editor_grid.h
    src/editor/editor_grid.c
    src/editor/editor_panel_hierarchy.h
    src/editor/editor_panel_hierarchy.c
    src/editor/editor_panel_inspector.h
    src/editor/editor_panel_inspector.c
    src/editor/editor_panel_assets.h
    src/editor/editor_panel_assets.c
    src/editor/editor_panel_console.h
    src/editor/editor_panel_console.c
    src/editor/editor_font_defs.h
    src/editor/editor_font.h
    src/editor/editor_font.c
    src/editor/editor_panels_draw_defs.h
    src/editor/editor_panels_draw.h
    src/editor/editor_panels_draw.c
    src/editor/editor_view_defs.h
    src/editor/editor_view.h
    src/editor/editor_view.c
    src/editor/editor_overlay_defs.h
    src/editor/editor_overlay.h
    src/editor/editor_overlay.c
    src/editor/editor_item_palette_defs.h
    src/editor/editor_item_palette.h
    src/editor/editor_item_palette.c
    src/editor/editor_menu_bar_defs.h
    src/editor/editor_menu_bar.h
    src/editor/editor_menu_bar.c
    src/editor/editor_dialog_proj_defs.h
    src/editor/editor_dialog_proj.h
    src/editor/editor_dialog_proj.c
    src/editor/editor_theme_defs.h
    src/editor/editor_theme.h
    src/editor/editor_theme.c
    src/editor/editor_layout_presets_defs.h
    src/editor/editor_layout_presets.h
    src/editor/editor_layout_presets.c
    src/editor/editor_asset_browser_defs.h
    src/editor/editor_asset_browser.h
    src/editor/editor_asset_browser.c
    src/editor/editor_context_menu_defs.h
    src/editor/editor_context_menu.h
    src/editor/editor_context_menu.c
    src/editor/editor_attribute_editor_defs.h
    src/editor/editor_attribute_editor.h
    src/editor/editor_attribute_editor.c
    src/editor/editor_component_modal_defs.h
    src/editor/editor_component_modal.h
    src/editor/editor_component_modal.c
    src/editor/editor_physics_debug_defs.h
    src/editor/editor_physics_debug.h
    src/editor/editor_physics_debug.c
    src/editor/editor_tile_painter_defs.h
    src/editor/editor_tile_painter.h
    src/editor/editor_tile_painter.c
    src/editor/editor_camera_preview_defs.h
    src/editor/editor_camera_preview.h
    src/editor/editor_camera_preview.c
    src/editor/editor_sim_controller_defs.h
    src/editor/editor_sim_controller.h
    src/editor/editor_sim_controller.c
    src/editor/editor_profiler_hud_defs.h
    src/editor/editor_profiler_hud.h
    src/editor/editor_profiler_hud.c
    src/editor/editor_drag_drop_defs.h
    src/editor/editor_drag_drop.h
    src/editor/editor_drag_drop.c
    src/editor/editor_camera_controller_defs.h
    src/editor/editor_camera_controller.h
    src/editor/editor_camera_controller.c
    src/editor/editor_build_defs.h
    src/editor/editor_build.h
    src/editor/editor_build.c
    src/editor/editor_app_defs.h
    src/editor/editor_app.h
    src/editor/editor_app.c
)

add_dependencies(engine_editor compliance_audit)

target_link_libraries(engine_editor
    PUBLIC
        engine_foundation
        engine_math
        engine_ecs
        engine_scene
        engine_project
        engine_ui
        engine_platform_input_audio
    PRIVATE
        engine_strict_c17_flags
)

add_executable(engine_editor_app
    src/editor/editor_main.h
    src/editor/editor_main.c
)

set_target_properties(engine_editor_app PROPERTIES
    OUTPUT_NAME "engine_editor"
)

add_dependencies(engine_editor_app compliance_audit)

target_link_libraries(engine_editor_app
    PRIVATE
        engine_editor
        engine_blueprint
        engine_script
        engine_gameplay
        engine_orchestration
        engine_passes_2d
        engine_passes_3d
        engine_renderer_core
        engine_physics_3d
        engine_physics_2d
        engine_physics_common
        engine_assets
        engine_scene
        engine_ecs
        engine_math
        engine_backend_sdl3
        engine_platform_input_audio
        engine_data
        engine_foundation
        engine_strict_c17_flags
)

if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET engine_editor_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:engine_editor_app>
    )
endif()
