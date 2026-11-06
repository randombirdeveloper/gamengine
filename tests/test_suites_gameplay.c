#include "test_suites_gameplay.h"
#include "gameplay/test_character_controller.h"
#include "gameplay/test_game_save_manager.h"
#include "gameplay/test_gameplay_api.h"
#include "gameplay/test_inventory_system.h"

void test_suites_gameplay_register(TestRunner *runner)
{
    test_character_controller_register_suite(runner);
    test_inventory_system_register_suite(runner);
    test_gameplay_api_register_suite(runner);
    test_game_save_manager_register_suite(runner);
}
