#include "test_suites_fps_runtime.h"
#include "game/test_fps_audio.h"
#include "game/test_fps_audio_load.h"
#include "game/test_fps_audio_playback.h"
#include "game/test_fps_control_bindings.h"
#include "game/test_fps_encounter.h"
#include "game/test_fps_equipment.h"
#include "game/test_fps_energy.h"
#include "game/test_fps_feedback_events.h"
#include "game/test_fps_game.h"
#include "game/test_fps_game_player.h"
#include "game/test_fps_game_events.h"
#include "game/test_fps_game_interpolation.h"
#include "game/test_fps_game_lifecycle.h"
#include "game/test_fps_game_module.h"
#include "game/test_fps_game_module_entry.h"
#include "game/test_fps_game_module_bootstrap.h"
#include "game/test_fps_game_module_presentation.h"
#include "game/test_fps_input.h"
#include "game/test_fps_objective.h"
#include "game/test_fps_player.h"
#include "game/test_fps_progression.h"
#include "game/test_fps_scenario.h"
#include "game/test_fps_tutorial.h"
#include "integration/test_fps_combined_safety.h"
#include "integration/test_fps_scenarios_combat.h"
#include "integration/test_fps_scenarios_interact.h"
#include "integration/test_fps_scenarios_system.h"

void test_suites_fps_runtime_register(TestRunner *runner)
{
    test_fps_scenario_register_suite(runner);
    test_fps_feedback_events_register_suite(runner);
    test_fps_input_register_suite(runner);
    test_fps_control_bindings_register_suite(runner);
    test_fps_audio_load_register_suite(runner);
    test_fps_game_lifecycle_register_suite(runner);
    test_fps_game_module_bootstrap_register_suite(runner);
    test_fps_game_module_presentation_register_suite(runner);
    test_fps_audio_playback_register_suite(runner);
    test_fps_game_interpolation_register_suite(runner);
    test_fps_game_events_register_suite(runner);
    test_fps_player_register_suite(runner);
    test_fps_energy_register_suite(runner);
    test_fps_equipment_register_suite(runner);
    test_fps_audio_register_suite(runner);
    test_fps_game_register_suite(runner);
    test_fps_game_player_register_suite(runner);
    test_fps_game_module_register_suite(runner);
    test_fps_game_module_entry_register_suite(runner);
    test_fps_objective_register_suite(runner);
    test_fps_encounter_register_suite(runner);
    test_fps_tutorial_register_suite(runner);
    test_fps_progression_register_suite(runner);
    test_fps_combined_safety_register_suite(runner);
    test_fps_scenarios_combat_register_suite(runner);
    test_fps_scenarios_interact_register_suite(runner);
    test_fps_scenarios_system_register_suite(runner);
}
