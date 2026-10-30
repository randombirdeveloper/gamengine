#include "test_suites_blueprint.h"
#include "blueprint/test_blueprint_compiler.h"
#include "blueprint/test_blueprint_graph.h"
#include "blueprint/test_blueprint_node.h"
#include "blueprint/test_blueprint_serializer.h"
#include "blueprint/test_blueprint_vm.h"

void test_suites_blueprint_register(TestRunner *runner)
{
    test_blueprint_node_register_suite(runner);
    test_blueprint_graph_register_suite(runner);
    test_blueprint_compiler_register_suite(runner);
    test_blueprint_vm_register_suite(runner);
    test_blueprint_serializer_register_suite(runner);
}
