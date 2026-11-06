add_library(engine_gameplay STATIC
    src/gameplay/gameplay_defs.h
    src/gameplay/character_controller.h
    src/gameplay/character_controller.c
    src/gameplay/inventory_system.h
    src/gameplay/inventory_system.c
    src/gameplay/gameplay_api_defs.h
    src/gameplay/gameplay_api.h
    src/gameplay/gameplay_api.c
    src/gameplay/game_save_manager_defs.h
    src/gameplay/game_save_manager.h
    src/gameplay/game_save_manager.c
)

add_dependencies(engine_gameplay compliance_audit)

target_link_libraries(engine_gameplay
    PUBLIC
        engine_foundation
        engine_math
        engine_ecs
        engine_data
    PRIVATE
        engine_strict_c17_flags
)
