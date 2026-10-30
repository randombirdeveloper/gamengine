add_library(engine_blueprint STATIC
    src/blueprint/blueprint_defs.h
    src/blueprint/blueprint_node.h
    src/blueprint/blueprint_node.c
    src/blueprint/blueprint_graph.h
    src/blueprint/blueprint_graph.c
    src/blueprint/blueprint_compiler.h
    src/blueprint/blueprint_compiler.c
    src/blueprint/blueprint_vm.h
    src/blueprint/blueprint_vm.c
    src/blueprint/blueprint_serializer_defs.h
    src/blueprint/blueprint_serializer.h
    src/blueprint/blueprint_serializer.c
)

add_dependencies(engine_blueprint compliance_audit)

target_link_libraries(engine_blueprint
    PUBLIC
        engine_foundation
        engine_math
    PRIVATE
        engine_strict_c17_flags
)
