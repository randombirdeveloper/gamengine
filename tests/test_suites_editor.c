#include "test_suites_editor.h"
#include "editor/test_editor_context.h"
#include "editor/test_editor_dockspace.h"
#include "editor/test_editor_history.h"

void test_suites_editor_register(TestRunner *runner)
{
    test_editor_context_register_suite(runner);
    test_editor_history_register_suite(runner);
    test_editor_dockspace_register_suite(runner);
}
