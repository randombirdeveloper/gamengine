add_library(example_dungeon_module STATIC
    examples/dungeon/src/game/dungeon_defs.h
    examples/dungeon/src/game/dungeon_tile.h
    examples/dungeon/src/game/dungeon_tile.c
    examples/dungeon/src/game/dungeon_matrix.h
    examples/dungeon/src/game/dungeon_matrix.c
    examples/dungeon/src/game/dungeon_gen.h
    examples/dungeon/src/game/dungeon_gen.c
    examples/dungeon/src/game/dungeon_weapon.h
    examples/dungeon/src/game/dungeon_weapon.c
    examples/dungeon/src/game/dungeon_inventory.h
    examples/dungeon/src/game/dungeon_inventory.c
    examples/dungeon/src/game/dungeon_enemy.h
    examples/dungeon/src/game/dungeon_enemy.c
    examples/dungeon/src/game/dungeon_player.h
    examples/dungeon/src/game/dungeon_player.c
    examples/dungeon/src/game/dungeon_minimap.h
    examples/dungeon/src/game/dungeon_minimap.c
    examples/dungeon/src/game/dungeon_game.h
    examples/dungeon/src/game/dungeon_game.c
    examples/dungeon/src/game/dungeon_renderer.h
    examples/dungeon/src/game/dungeon_renderer.c
    examples/dungeon/src/game/dungeon_sprite_defs.h
    examples/dungeon/src/game/dungeon_sprite.h
    examples/dungeon/src/game/dungeon_sprite.c
    examples/dungeon/src/game/dungeon_menu_defs.h
    examples/dungeon/src/game/dungeon_menu.h
    examples/dungeon/src/game/dungeon_menu.c
    examples/dungeon/src/game/dungeon_ui_defs.h
    examples/dungeon/src/game/dungeon_ui.h
    examples/dungeon/src/game/dungeon_ui.c
    examples/dungeon/src/game/dungeon_view_defs.h
    examples/dungeon/src/game/dungeon_view.h
    examples/dungeon/src/game/dungeon_view.c
    examples/dungeon/src/game/dungeon_shake_defs.h
    examples/dungeon/src/game/dungeon_shake.h
    examples/dungeon/src/game/dungeon_shake.c
    examples/dungeon/src/game/dungeon_particles_defs.h
    examples/dungeon/src/game/dungeon_particles.h
    examples/dungeon/src/game/dungeon_particles.c
    examples/dungeon/src/game/dungeon_text_defs.h
    examples/dungeon/src/game/dungeon_text.h
    examples/dungeon/src/game/dungeon_text.c
    examples/dungeon/src/game/dungeon_projectile_defs.h
    examples/dungeon/src/game/dungeon_projectile.h
    examples/dungeon/src/game/dungeon_projectile.c
    examples/dungeon/src/game/dungeon_lighting_defs.h
    examples/dungeon/src/game/dungeon_lighting.h
    examples/dungeon/src/game/dungeon_lighting.c
    examples/dungeon/src/game/dungeon_floor_defs.h
    examples/dungeon/src/game/dungeon_floor.h
    examples/dungeon/src/game/dungeon_floor.c
    examples/dungeon/src/game/dungeon_save_defs.h
    examples/dungeon/src/game/dungeon_save.h
    examples/dungeon/src/game/dungeon_save.c
    examples/dungeon/src/game/dungeon_trap_defs.h
    examples/dungeon/src/game/dungeon_trap.h
    examples/dungeon/src/game/dungeon_trap.c
    examples/dungeon/src/game/dungeon_combat_defs.h
    examples/dungeon/src/game/dungeon_combat.h
    examples/dungeon/src/game/dungeon_combat.c
    examples/dungeon/src/game/dungeon_slash_defs.h
    examples/dungeon/src/game/dungeon_slash.h
    examples/dungeon/src/game/dungeon_slash.c
    examples/dungeon/src/game/dungeon_wall_defs.h
    examples/dungeon/src/game/dungeon_wall.h
    examples/dungeon/src/game/dungeon_wall.c
    examples/dungeon/src/game/dungeon_armor_defs.h
    examples/dungeon/src/game/dungeon_armor.h
    examples/dungeon/src/game/dungeon_armor.c
    examples/dungeon/src/game/dungeon_chest_defs.h
    examples/dungeon/src/game/dungeon_chest.h
    examples/dungeon/src/game/dungeon_chest.c
    examples/dungeon/src/game/dungeon_loot_defs.h
    examples/dungeon/src/game/dungeon_loot.h
    examples/dungeon/src/game/dungeon_loot.c
    examples/dungeon/src/game/dungeon_bow_defs.h
    examples/dungeon/src/game/dungeon_bow.h
    examples/dungeon/src/game/dungeon_bow.c
    examples/dungeon/src/game/dungeon_scene_bridge_defs.h
    examples/dungeon/src/game/dungeon_scene_bridge.h
    examples/dungeon/src/game/dungeon_scene_bridge.c
    examples/dungeon/src/game/dungeon_game_module_defs.h
    examples/dungeon/src/game/dungeon_game_module.h
    examples/dungeon/src/game/dungeon_game_module.c
)

add_library(example_fps_module STATIC)

include("${CMAKE_CURRENT_LIST_DIR}/engine_fps_runtime_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/engine_fps_combat_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/engine_fps_world_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/engine_fps_view_sources.cmake")

add_library(engine_game STATIC
    src/game/game_registry_defs.h
    src/game/game_registry.h
    src/game/game_registry.c
)

add_dependencies(example_dungeon_module compliance_audit example_isolation_audit)
add_dependencies(example_fps_module compliance_audit example_isolation_audit)
add_dependencies(engine_game compliance_audit)

target_include_directories(example_dungeon_module
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/examples/dungeon/src"
)

target_include_directories(example_fps_module
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_SOURCE_DIR}/examples/fps/src"
)

target_include_directories(engine_game
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
    PRIVATE
        "${CMAKE_SOURCE_DIR}/examples/fps/src"
        "${CMAKE_SOURCE_DIR}/examples/dungeon/src"
)

set(ENGINE_EXAMPLE_DEPENDENCIES
    engine_debug
    engine_ui
    engine_scene
    engine_ecs
    engine_animation
    engine_passes_3d
    engine_sw3d
    engine_passes_2d
    engine_renderer_core
    engine_platform_input_audio
    engine_math
    engine_data
    engine_foundation
)

target_link_libraries(example_dungeon_module
    PUBLIC
        ${ENGINE_EXAMPLE_DEPENDENCIES}
    PRIVATE
        engine_strict_c17_flags
)

target_link_libraries(example_fps_module
    PUBLIC
        ${ENGINE_EXAMPLE_DEPENDENCIES}
    PRIVATE
        engine_strict_c17_flags
)

target_link_libraries(engine_game
    PUBLIC
        example_dungeon_module
        example_fps_module
    PRIVATE
        engine_strict_c17_flags
)
