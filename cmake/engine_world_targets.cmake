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
    src/math/transform3d_defs.h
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
    src/ecs/ecs_transform_system_defs.h
    src/ecs/ecs_transform_system.h
    src/ecs/ecs_transform_system.c
)

add_dependencies(engine_ecs compliance_audit)

target_link_libraries(engine_ecs
    PUBLIC
        engine_math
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
    src/scene/scene_prefab_spawner_defs.h
    src/scene/scene_prefab_spawner.h
    src/scene/scene_prefab_spawner.c
    src/scene/scene_commands_defs.h
    src/scene/scene_commands.h
    src/scene/scene_commands.c
    src/scene/scene_template_defs.h
    src/scene/scene_template.h
    src/scene/scene_template.c
    src/scene/scene_json_loader_defs.h
    src/scene/scene_json_loader.h
    src/scene/scene_json_loader.c
    src/scene/scene_json_reader_defs.h
    src/scene/scene_json_reader.h
    src/scene/scene_json_reader.c
    src/scene/scene_validation_report_defs.h
    src/scene/scene_validation_report.h
    src/scene/scene_validation_report.c
    src/scene/scene_opaque_component_store_defs.h
    src/scene/scene_opaque_component_store.h
    src/scene/scene_opaque_component_store.c
    src/scene/scene_migration_registry_defs.h
    src/scene/scene_migration_registry.h
    src/scene/scene_migration_registry.c
    src/scene/scene_json_writer_defs.h
    src/scene/scene_json_writer.h
    src/scene/scene_json_writer.c
)

add_dependencies(engine_scene compliance_audit)

target_link_libraries(engine_scene
    PUBLIC
        engine_physics_2d
        engine_renderer_core
        engine_passes_2d
        engine_passes_3d
        engine_ecs
        engine_math
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_assets STATIC
    src/assets/asset_defs.h
    src/assets/asset_loader_table.h
    src/assets/asset_loader_table.c
    src/assets/asset_manifest.h
    src/assets/asset_manifest.c
    src/assets/asset_registry.h
    src/assets/asset_registry.c
    src/assets/asset_hot_reload_watcher_defs.h
    src/assets/asset_hot_reload_watcher.h
    src/assets/asset_hot_reload_watcher.c
    src/assets/loader_raw_binary.h
    src/assets/loader_raw_binary.c
    src/assets/loader_audio_wav.h
    src/assets/loader_audio_wav.c
    src/assets/loader_texture_defs.h
    src/assets/loader_texture.h
    src/assets/loader_texture.c
    src/assets/loader_shader_defs.h
    src/assets/loader_shader.h
    src/assets/loader_shader.c
    src/assets/loader_font_atlas_defs.h
    src/assets/loader_font_atlas.h
    src/assets/loader_font_atlas.c
    src/assets/loader_sprite_atlas_defs.h
    src/assets/loader_sprite_atlas.h
    src/assets/loader_sprite_atlas.c
    src/assets/loader_tilemap_defs.h
    src/assets/loader_tilemap.h
    src/assets/loader_tilemap.c
    src/assets/loader_animation_clip_defs.h
    src/assets/loader_animation_clip.h
    src/assets/loader_animation_clip.c
    src/assets/mesh_3d_defs.h
    src/assets/mesh_3d_types.h
    src/assets/mesh_3d_types.c
    src/assets/loader_mesh_3d.h
    src/assets/loader_mesh_3d.c
    src/assets/loader_material_3d.h
    src/assets/loader_material_3d.c
    src/assets/loader_cubemap.h
    src/assets/loader_cubemap.c
    src/assets/mesh_obj_defs.h
    src/assets/mesh_obj_loader.h
    src/assets/mesh_obj_loader.c
    src/assets/asset_cooker_defs.h
    src/assets/asset_cooker.h
    src/assets/asset_cooker.c
    src/assets/skeletal_types.h
    src/assets/loader_skeleton_defs.h
    src/assets/loader_skeleton.h
    src/assets/loader_skeleton.c
    src/assets/loader_skinned_mesh_defs.h
    src/assets/loader_skinned_mesh.h
    src/assets/loader_skinned_mesh.c
    src/assets/loader_skeletal_clip_defs.h
    src/assets/loader_skeletal_clip.h
    src/assets/loader_skeletal_clip.c
)

add_dependencies(engine_assets compliance_audit)

target_link_libraries(engine_assets
    PUBLIC
        engine_math
        engine_rhi
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_physics_common STATIC
    src/physics/common/physics_common_defs.h
    src/physics/common/collision_layers.h
    src/physics/common/collision_layers.c
    src/physics/common/raycast_hit.h
    src/physics/common/raycast_hit.c
)

add_dependencies(engine_physics_common compliance_audit)

target_link_libraries(engine_physics_common
    PUBLIC
        engine_ecs
        engine_math
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_physics_2d STATIC
    src/physics/physics_2d/physics_2d_defs.h
    src/physics/physics_2d/collider_2d_component.h
    src/physics/physics_2d/collider_2d_component.c
    src/physics/physics_2d/broadphase_grid_2d.h
    src/physics/physics_2d/broadphase_grid_2d.c
    src/physics/physics_2d/narrowphase_2d.h
    src/physics/physics_2d/narrowphase_2d.c
    src/physics/physics_2d/solver_2d.h
    src/physics/physics_2d/solver_2d.c
    src/physics/physics_2d/world_2d.h
    src/physics/physics_2d/world_2d.c
)

add_dependencies(engine_physics_2d compliance_audit)

target_link_libraries(engine_physics_2d
    PUBLIC
        engine_physics_common
        engine_ecs
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_physics_3d STATIC
    src/physics/physics_3d/physics_3d_defs.h
    src/physics/physics_3d/collider_3d_component.h
    src/physics/physics_3d/collider_3d_component.c
    src/physics/physics_3d/broadphase_bvh_3d.h
    src/physics/physics_3d/broadphase_bvh_3d.c
    src/physics/physics_3d/narrowphase_3d.h
    src/physics/physics_3d/narrowphase_3d.c
    src/physics/physics_3d/solver_3d.h
    src/physics/physics_3d/solver_3d.c
    src/physics/physics_3d/world_3d.h
    src/physics/physics_3d/world_3d.c
)

add_dependencies(engine_physics_3d compliance_audit)

target_link_libraries(engine_physics_3d
    PUBLIC
        engine_physics_common
        engine_ecs
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_physics_bridge STATIC
    src/physics/common/physics_ecs_bridge_defs.h
    src/physics/common/physics_ecs_bridge.h
    src/physics/common/physics_ecs_bridge.c
)

add_dependencies(engine_physics_bridge compliance_audit)

target_link_libraries(engine_physics_bridge
    PUBLIC
        engine_physics_2d
        engine_physics_3d
        engine_ecs
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
