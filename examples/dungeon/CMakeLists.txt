add_library(example_dungeon SHARED
    src/game/dungeon_armor_defs.h
    src/game/dungeon_armor.h
    src/game/dungeon_armor.c
    src/game/dungeon_bow_defs.h
    src/game/dungeon_bow.h
    src/game/dungeon_bow.c
    src/game/dungeon_chest_defs.h
    src/game/dungeon_chest.h
    src/game/dungeon_chest.c
    src/game/dungeon_combat_defs.h
    src/game/dungeon_combat.h
    src/game/dungeon_combat.c
    src/game/dungeon_defs.h
    src/game/dungeon_enemy.h
    src/game/dungeon_enemy.c
    src/game/dungeon_floor_defs.h
    src/game/dungeon_floor.h
    src/game/dungeon_floor.c
    src/game/dungeon_game.h
    src/game/dungeon_game.c
    src/game/dungeon_game_module_defs.h
    src/game/dungeon_game_module.h
    src/game/dungeon_game_module.c
    src/game/dungeon_game_module_entry_defs.h
    src/game/dungeon_game_module_entry.h
    src/game/dungeon_game_module_entry.c
    src/game/dungeon_gen.h
    src/game/dungeon_gen.c
    src/game/dungeon_inventory.h
    src/game/dungeon_inventory.c
    src/game/dungeon_lighting_defs.h
    src/game/dungeon_lighting.h
    src/game/dungeon_lighting.c
    src/game/dungeon_loot_defs.h
    src/game/dungeon_loot.h
    src/game/dungeon_loot.c
    src/game/dungeon_matrix.h
    src/game/dungeon_matrix.c
    src/game/dungeon_menu_defs.h
    src/game/dungeon_menu.h
    src/game/dungeon_menu.c
    src/game/dungeon_minimap.h
    src/game/dungeon_minimap.c
    src/game/dungeon_particles_defs.h
    src/game/dungeon_particles.h
    src/game/dungeon_particles.c
    src/game/dungeon_player.h
    src/game/dungeon_player.c
    src/game/dungeon_projectile_defs.h
    src/game/dungeon_projectile.h
    src/game/dungeon_projectile.c
    src/game/dungeon_renderer.h
    src/game/dungeon_renderer.c
    src/game/dungeon_save_defs.h
    src/game/dungeon_save.h
    src/game/dungeon_save.c
    src/game/dungeon_scene_bridge_defs.h
    src/game/dungeon_scene_bridge.h
    src/game/dungeon_scene_bridge.c
    src/game/dungeon_shake_defs.h
    src/game/dungeon_shake.h
    src/game/dungeon_shake.c
    src/game/dungeon_slash_defs.h
    src/game/dungeon_slash.h
    src/game/dungeon_slash.c
    src/game/dungeon_sprite_defs.h
    src/game/dungeon_sprite.h
    src/game/dungeon_sprite.c
    src/game/dungeon_text_defs.h
    src/game/dungeon_text.h
    src/game/dungeon_text.c
    src/game/dungeon_tile.h
    src/game/dungeon_tile.c
    src/game/dungeon_trap_defs.h
    src/game/dungeon_trap.h
    src/game/dungeon_trap.c
    src/game/dungeon_ui_defs.h
    src/game/dungeon_ui.h
    src/game/dungeon_ui.c
    src/game/dungeon_view_defs.h
    src/game/dungeon_view.h
    src/game/dungeon_view.c
    src/game/dungeon_wall_defs.h
    src/game/dungeon_wall.h
    src/game/dungeon_wall.c
    src/game/dungeon_weapon.h
    src/game/dungeon_weapon.c
)

add_dependencies(example_dungeon compliance_audit example_isolation_audit)

target_compile_definitions(example_dungeon PRIVATE ENGINE_BUILD_DYNAMIC_GAME_MODULE=1)

set_target_properties(example_dungeon PROPERTIES
    OUTPUT_NAME "example_dungeon"
    PREFIX ""
)

target_include_directories(example_dungeon
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(example_dungeon
    PUBLIC
        engine
    PRIVATE
        engine_strict_c17_flags
)

if(MINGW)
    target_link_options(example_dungeon PRIVATE -static-libgcc -Wl,--export-all-symbols)
endif()

add_executable(example_dungeon_test_runner
    tests/test_dungeon_main.c
    tests/test_suites_dungeon.h
    tests/test_suites_dungeon.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_runner.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_assertions.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_sanitizer_probe.c
    ${CMAKE_SOURCE_DIR}/tests/fixtures/fixture_memory.c
    ${CMAKE_SOURCE_DIR}/tests/fixtures/fixture_vfs_config.c
    tests/game/test_dungeon_armor_defs.h
    tests/game/test_dungeon_armor.h
    tests/game/test_dungeon_armor.c
    tests/game/test_dungeon_bow_defs.h
    tests/game/test_dungeon_bow.h
    tests/game/test_dungeon_bow.c
    tests/game/test_dungeon_chest_defs.h
    tests/game/test_dungeon_chest.h
    tests/game/test_dungeon_chest.c
    tests/game/test_dungeon_combat_defs.h
    tests/game/test_dungeon_combat.h
    tests/game/test_dungeon_combat.c
    tests/game/test_dungeon_enemy_defs.h
    tests/game/test_dungeon_enemy.h
    tests/game/test_dungeon_enemy.c
    tests/game/test_dungeon_floor_defs.h
    tests/game/test_dungeon_floor.h
    tests/game/test_dungeon_floor.c
    tests/game/test_dungeon_game_defs.h
    tests/game/test_dungeon_game.h
    tests/game/test_dungeon_game.c
    tests/game/test_dungeon_game_module_defs.h
    tests/game/test_dungeon_game_module.h
    tests/game/test_dungeon_game_module.c
    tests/game/test_dungeon_game_module_entry_defs.h
    tests/game/test_dungeon_game_module_entry.h
    tests/game/test_dungeon_game_module_entry.c
    tests/game/test_dungeon_gen_defs.h
    tests/game/test_dungeon_gen.h
    tests/game/test_dungeon_gen.c
    tests/game/test_dungeon_inventory_defs.h
    tests/game/test_dungeon_inventory.h
    tests/game/test_dungeon_inventory.c
    tests/game/test_dungeon_lighting_defs.h
    tests/game/test_dungeon_lighting.h
    tests/game/test_dungeon_lighting.c
    tests/game/test_dungeon_loot_defs.h
    tests/game/test_dungeon_loot.h
    tests/game/test_dungeon_loot.c
    tests/game/test_dungeon_matrix_defs.h
    tests/game/test_dungeon_matrix.h
    tests/game/test_dungeon_matrix.c
    tests/game/test_dungeon_menu_defs.h
    tests/game/test_dungeon_menu.h
    tests/game/test_dungeon_menu.c
    tests/game/test_dungeon_minimap_defs.h
    tests/game/test_dungeon_minimap.h
    tests/game/test_dungeon_minimap.c
    tests/game/test_dungeon_particles_defs.h
    tests/game/test_dungeon_particles.h
    tests/game/test_dungeon_particles.c
    tests/game/test_dungeon_player_defs.h
    tests/game/test_dungeon_player.h
    tests/game/test_dungeon_player.c
    tests/game/test_dungeon_projectile_defs.h
    tests/game/test_dungeon_projectile.h
    tests/game/test_dungeon_projectile.c
    tests/game/test_dungeon_renderer_defs.h
    tests/game/test_dungeon_renderer.h
    tests/game/test_dungeon_renderer.c
    tests/game/test_dungeon_save_defs.h
    tests/game/test_dungeon_save.h
    tests/game/test_dungeon_save.c
    tests/game/test_dungeon_scene_bridge_defs.h
    tests/game/test_dungeon_scene_bridge.h
    tests/game/test_dungeon_scene_bridge.c
    tests/game/test_dungeon_shake_defs.h
    tests/game/test_dungeon_shake.h
    tests/game/test_dungeon_shake.c
    tests/game/test_dungeon_slash_defs.h
    tests/game/test_dungeon_slash.h
    tests/game/test_dungeon_slash.c
    tests/game/test_dungeon_sprite_defs.h
    tests/game/test_dungeon_sprite.h
    tests/game/test_dungeon_sprite.c
    tests/game/test_dungeon_text_defs.h
    tests/game/test_dungeon_text.h
    tests/game/test_dungeon_text.c
    tests/game/test_dungeon_tile_defs.h
    tests/game/test_dungeon_tile.h
    tests/game/test_dungeon_tile.c
    tests/game/test_dungeon_trap_defs.h
    tests/game/test_dungeon_trap.h
    tests/game/test_dungeon_trap.c
    tests/game/test_dungeon_ui_defs.h
    tests/game/test_dungeon_ui.h
    tests/game/test_dungeon_ui.c
    tests/game/test_dungeon_view_defs.h
    tests/game/test_dungeon_view.h
    tests/game/test_dungeon_view.c
    tests/game/test_dungeon_wall_defs.h
    tests/game/test_dungeon_wall.h
    tests/game/test_dungeon_wall.c
    tests/game/test_dungeon_weapon_defs.h
    tests/game/test_dungeon_weapon.h
    tests/game/test_dungeon_weapon.c
)

target_include_directories(example_dungeon_test_runner
    PRIVATE
        "${CMAKE_SOURCE_DIR}/tests"
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests"
)

target_compile_definitions(example_dungeon_test_runner PRIVATE ENGINE_TEST_RUNNER=1)

target_link_libraries(example_dungeon_test_runner
    PRIVATE
        example_dungeon
        engine
        engine_strict_c17_flags
)

if(WIN32)
    add_custom_command(TARGET example_dungeon_test_runner POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:engine>
            $<TARGET_FILE_DIR:example_dungeon_test_runner>
    )
    if(TARGET SDL3::SDL3-shared)
        add_custom_command(TARGET example_dungeon_test_runner POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3-shared>
                $<TARGET_FILE_DIR:example_dungeon_test_runner>
        )
    endif()
endif()

add_test(
    NAME example_dungeon_unit_tests
    COMMAND example_dungeon_test_runner
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

set_tests_properties(example_dungeon_unit_tests PROPERTIES
    ENVIRONMENT "PATH=$<TARGET_FILE_DIR:engine>\;$ENV{PATH}"
)
