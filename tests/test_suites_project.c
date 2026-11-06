#include "test_suites_project.h"
#include "project/test_project_manager.h"
#include "project/test_project_manifest.h"
#include "project/test_project_manifest_json.h"
#include "project/test_project_manifest_json_reader.h"
#include "project/test_project_manifest_json_writer.h"

void test_suites_project_register(TestRunner *runner)
{
    test_project_manifest_register_suite(runner);
    test_project_manifest_json_register_suite(runner);
    test_project_manifest_json_reader_register_suite(runner);
    test_project_manifest_json_writer_register_suite(runner);
    test_project_manager_register_suite(runner);
}
