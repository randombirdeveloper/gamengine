add_library(engine_game STATIC
    src/game/dungeon_defs.h
    src/game/dungeon_tile.h
    src/game/dungeon_tile.c
    src/game/dungeon_matrix.h
    src/game/dungeon_matrix.c
    src/game/dungeon_gen.h
    src/game/dungeon_gen.c
    src/game/dungeon_weapon.h
    src/game/dungeon_weapon.c
    src/game/dungeon_inventory.h
    src/game/dungeon_inventory.c
    src/game/dungeon_enemy.h
    src/game/dungeon_enemy.c
    src/game/dungeon_player.h
    src/game/dungeon_player.c
    src/game/dungeon_minimap.h
    src/game/dungeon_minimap.c
    src/game/dungeon_game.h
    src/game/dungeon_game.c
    src/game/dungeon_renderer.h
    src/game/dungeon_renderer.c
    src/game/dungeon_font_defs.h
    src/game/dungeon_font.h
    src/game/dungeon_font.c
    src/game/dungeon_sprite_defs.h
    src/game/dungeon_sprite.h
    src/game/dungeon_sprite.c
    src/game/dungeon_menu_defs.h
    src/game/dungeon_menu.h
    src/game/dungeon_menu.c
    src/game/dungeon_ui_defs.h
    src/game/dungeon_ui.h
    src/game/dungeon_ui.c
    src/game/dungeon_view_defs.h
    src/game/dungeon_view.h
    src/game/dungeon_view.c
)

add_dependencies(engine_game compliance_audit)

target_include_directories(engine_game
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(engine_game
    PUBLIC
        engine_passes_2d
        engine_renderer_core
        engine_platform_input_audio
        engine_math
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
