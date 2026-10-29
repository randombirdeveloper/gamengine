#include "test_suites_script.h"
#include "script/test_script_bindings.h"
#include "script/test_script_context.h"

void test_suites_script_register(TestRunner *runner)
{
    test_script_context_register_suite(runner);
    test_script_bindings_register_suite(runner);
}
