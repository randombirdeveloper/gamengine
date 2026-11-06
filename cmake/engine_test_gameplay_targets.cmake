target_sources(engine_test_runner PRIVATE
    tests/test_suites_gameplay.h
    tests/test_suites_gameplay.c
    tests/gameplay/test_character_controller_defs.h
    tests/gameplay/test_character_controller.h
    tests/gameplay/test_character_controller.c
    tests/gameplay/test_inventory_system_defs.h
    tests/gameplay/test_inventory_system.h
    tests/gameplay/test_inventory_system.c
    tests/gameplay/test_gameplay_api_defs.h
    tests/gameplay/test_gameplay_api.h
    tests/gameplay/test_gameplay_api.c
    tests/gameplay/test_game_save_manager_defs.h
    tests/gameplay/test_game_save_manager.h
    tests/gameplay/test_game_save_manager.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_gameplay
)
