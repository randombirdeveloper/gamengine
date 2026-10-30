target_sources(engine_test_runner PRIVATE
    tests/test_suites_blueprint.h
    tests/test_suites_blueprint.c
    tests/blueprint/test_blueprint_node_defs.h
    tests/blueprint/test_blueprint_node.h
    tests/blueprint/test_blueprint_node.c
    tests/blueprint/test_blueprint_graph_defs.h
    tests/blueprint/test_blueprint_graph.h
    tests/blueprint/test_blueprint_graph.c
    tests/blueprint/test_blueprint_compiler_defs.h
    tests/blueprint/test_blueprint_compiler.h
    tests/blueprint/test_blueprint_compiler.c
    tests/blueprint/test_blueprint_vm_defs.h
    tests/blueprint/test_blueprint_vm.h
    tests/blueprint/test_blueprint_vm.c
    tests/blueprint/test_blueprint_serializer_defs.h
    tests/blueprint/test_blueprint_serializer.h
    tests/blueprint/test_blueprint_serializer.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_blueprint
)
