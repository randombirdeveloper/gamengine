#include "framework/test_runner.h"
#include "framework/test_sanitizer_probe.h"
#include "test_suites_dungeon.h"

int main(int argc, char **argv)
{
    if (argc > 1 && test_sanitizer_probe_execute(argv[1])) {
        return 0;
    }

    TestRunner runner = {0};

    test_runner_init(&runner);

    test_suites_dungeon_register(&runner);

    return test_runner_execute(&runner, argc, argv);
}
