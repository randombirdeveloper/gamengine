#include "test_suites_host.h"
#include "host/test_engine_host.h"
#include "host/test_host_entity.h"
#include "host/test_host_history.h"
#include "host/test_host_log.h"
#include "host/test_host_reflect.h"
#include "host/test_host_scene.h"
#include "host/test_host_viewport.h"
#include "host/test_host_play.h"
#include "host/test_host_internal.h"

void test_suites_host_register(TestRunner *runner)
{
    test_engine_host_register_suite(runner);
    test_host_log_register_suite(runner);
    test_host_scene_register_suite(runner);
    test_host_entity_register_suite(runner);
    test_host_history_register_suite(runner);
    test_host_reflect_register_suite(runner);
    test_host_viewport_register_suite(runner);
    test_host_play_register_suite(runner);
    test_host_internal_register_suite(runner);
}
