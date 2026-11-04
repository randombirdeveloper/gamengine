#include "framework/test_runner.h"
#include "framework/test_sanitizer_probe.h"
#include "test_suites_blueprint.h"
#include "test_suites_editor.h"
#include "test_suites_foundation.h"
#include "test_suites_game.h"
#include "test_suites_gameplay.h"
#include "test_suites_animation.h"
#include "test_suites_host.h"
#include "test_suites_project.h"
#include "test_suites_script.h"
#include "test_suites_system.h"
#include "test_suites_world_render.h"

int main(int argc, char **argv)
{
    if (argc > 1 && test_sanitizer_probe_execute(argv[1])) {
        return 0;
    }

    TestRunner runner = {0};

    test_runner_init(&runner);

    test_suites_foundation_register(&runner);
    test_suites_system_register(&runner);
    test_suites_world_render_register(&runner);
    test_suites_animation_register(&runner);
    test_suites_game_register(&runner);
    test_suites_editor_register(&runner);
    test_suites_blueprint_register(&runner);
    test_suites_script_register(&runner);
    test_suites_gameplay_register(&runner);
    test_suites_project_register(&runner);
    test_suites_host_register(&runner);

    return test_runner_execute(&runner, argc, argv);
}
