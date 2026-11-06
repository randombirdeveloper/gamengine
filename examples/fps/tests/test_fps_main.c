#include "framework/test_runner.h"
#include "framework/test_sanitizer_probe.h"
#include "test_suites_fps_combat.h"
#include "test_suites_fps_runtime.h"
#include "test_suites_fps_view.h"
#include "test_suites_fps_world.h"

int main(int argc, char **argv)
{
    if (argc > 1 && test_sanitizer_probe_execute(argv[1])) {
        return 0;
    }

    TestRunner runner = {0};

    test_runner_init(&runner);

    test_suites_fps_runtime_register(&runner);
    test_suites_fps_combat_register(&runner);
    test_suites_fps_world_register(&runner);
    test_suites_fps_view_register(&runner);

    return test_runner_execute(&runner, argc, argv);
}
