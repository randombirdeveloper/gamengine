add_library(engine_script STATIC
    src/script/script_defs.h
    src/script/script_context.h
    src/script/script_context.c
    src/script/script_bindings.h
    src/script/script_bindings.c
)

add_dependencies(engine_script compliance_audit)

target_link_libraries(engine_script
    PUBLIC
        engine_foundation
        engine_math
    PRIVATE
        engine_strict_c17_flags
)
