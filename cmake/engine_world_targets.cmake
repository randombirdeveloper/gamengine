add_library(engine_math STATIC
    src/math/math_defs.h
    src/math/scalar_ops.h
    src/math/scalar_ops.c
    src/math/random_pcg.h
    src/math/random_pcg.c
    src/math/vec2.h
    src/math/vec2.c
    src/math/vec3.h
    src/math/vec3.c
    src/math/vec4.h
    src/math/vec4.c
    src/math/quat.h
    src/math/quat.c
    src/math/mat4.h
    src/math/mat4.c
    src/math/aabb3.h
    src/math/aabb3.c
    src/math/ray3.h
    src/math/ray3.c
    src/math/frustum.h
    src/math/frustum.c
    src/math/transform3d.h
    src/math/transform3d.c
    src/math/transform2d_adapter.h
    src/math/transform2d_adapter.c
)

add_dependencies(engine_math compliance_audit)

target_link_libraries(engine_math
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_ecs STATIC
    src/ecs/ecs_defs.h
    src/ecs/ecs_entity_pool.h
    src/ecs/ecs_entity_pool.c
    src/ecs/ecs_sparse_set.h
    src/ecs/ecs_sparse_set.c
    src/ecs/ecs_world.h
    src/ecs/ecs_world.c
    src/ecs/ecs_query.h
    src/ecs/ecs_query.c
    src/ecs/ecs_command_buffer.h
    src/ecs/ecs_command_buffer.c
    src/ecs/ecs_scheduler.h
    src/ecs/ecs_scheduler.c
)

add_dependencies(engine_ecs compliance_audit)

target_link_libraries(engine_ecs
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_scene STATIC
    src/scene/scene_defs.h
    src/scene/property_reflection.h
    src/scene/property_reflection.c
    src/scene/scene_hierarchy.h
    src/scene/scene_hierarchy.c
    src/scene/scene_serializer.h
    src/scene/scene_serializer.c
    src/scene/scene_manager.h
    src/scene/scene_manager.c
)

add_dependencies(engine_scene compliance_audit)

target_link_libraries(engine_scene
    PUBLIC
        engine_ecs
        engine_math
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
