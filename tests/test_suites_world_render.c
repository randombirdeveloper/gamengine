#include "test_suites_world_render.h"
#include "renderer/rhi/test_rhi_readback.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_texture_io.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_readback.h"
#include "assets/test_asset_loader_table.h"
#include "assets/test_asset_manifest.h"
#include "assets/test_asset_registry.h"
#include "assets/test_asset_hot_reload_watcher.h"
#include "assets/test_loader_animation_clip.h"
#include "assets/test_loader_audio_wav.h"
#include "assets/test_loader_font_atlas.h"
#include "assets/test_loader_raw_binary.h"
#include "assets/test_loader_shader.h"
#include "assets/test_loader_sprite_atlas.h"
#include "assets/test_loader_texture.h"
#include "assets/test_loader_tilemap.h"
#include "assets/test_mesh_3d_types.h"
#include "assets/test_loader_mesh_3d.h"
#include "assets/test_loader_material_3d.h"
#include "assets/test_loader_cubemap.h"
#include "assets/test_mesh_obj_loader.h"
#include "assets/test_asset_cooker.h"
#include "assets/test_loader_skeleton.h"
#include "assets/test_loader_skinned_mesh.h"
#include "assets/test_loader_skeletal_clip.h"
#include "debug/test_profiler_overlay.h"
#include "debug/test_crash_handler.h"
#include "debug/test_replay_semantic.h"
#include "debug/test_replay_player.h"
#include "debug/test_replay_recorder.h"
#include "debug/test_telemetry_tracker.h"
#include "ecs/test_ecs_command_buffer.h"
#include "ecs/test_ecs_entity_pool.h"
#include "ecs/test_ecs_query.h"
#include "ecs/test_ecs_scheduler.h"
#include "ecs/test_ecs_transform_system.h"
#include "ecs/test_ecs_sparse_set.h"
#include "ecs/test_ecs_world.h"
#include "integration/test_corrupt_data_resilience.h"
#include "integration/test_3d_expansion_zero_regression.h"
#include "integration/test_ecs_scene_asset_roundtrip.h"
#include "integration/test_headless_platform_input_audio.h"
#include "integration/test_headless_rhi_render_graph.h"
#include "integration/test_scale_100k_ecs_50k_sprites.h"
#include "integration/test_vertical_slice_data_validation.h"
#include "integration/test_vfs_config_i18n_pipeline.h"
#include "physics/common/test_collision_layers.h"
#include "physics/common/test_raycast_hit.h"
#include "physics/common/test_physics_ecs_bridge.h"
#include "physics/physics_2d/test_broadphase_grid_2d.h"
#include "physics/physics_2d/test_collider_2d_component.h"
#include "physics/physics_2d/test_narrowphase_2d.h"
#include "physics/physics_2d/test_solver_2d.h"
#include "physics/physics_2d/test_world_2d.h"
#include "physics/physics_3d/test_collider_3d_component.h"
#include "physics/physics_3d/test_broadphase_bvh_3d.h"
#include "physics/physics_3d/test_narrowphase_3d.h"
#include "physics/physics_3d/test_solver_3d.h"
#include "physics/physics_3d/test_world_3d.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_device.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_recorder.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_resources.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_device.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_cmd_executor.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_transfer.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_retirement.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_frame_lifecycle.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_framebuffer.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ops.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_backend_factory.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_upload_ring.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_format_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline_cache.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_resources.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_state_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_swapchain.h"
#include "renderer/core/test_camera_system.h"
#include "renderer/core/test_material_cache.h"
#include "renderer/core/test_render_graph.h"
#include "renderer/core/test_render_extract_system.h"
#include "renderer/core/test_render_interpolation.h"
#include "renderer/core/test_render_queue.h"
#include "renderer/core/test_framebuffer_present_pass.h"
#include "renderer/passes_2d/test_camera_controller_2d.h"
#include "renderer/passes_2d/test_debug_2d_pass.h"
#include "renderer/passes_2d/test_sprite_animator.h"
#include "renderer/passes_2d/test_sprite_batch_pass.h"
#include "renderer/passes_2d/test_sprite_component.h"
#include "renderer/passes_2d/test_tilemap_component.h"
#include "renderer/passes_2d/test_tilemap_pass.h"
#include "renderer/passes_3d/test_mesh_3d_component.h"
#include "renderer/passes_3d/test_light_3d_component.h"
#include "renderer/passes_3d/test_shadow_depth_pass.h"
#include "renderer/passes_3d/test_forward_lit_pass.h"
#include "renderer/passes_3d/test_skybox_pass.h"
#include "renderer/passes_3d/test_debug_3d_pass.h"
#include "renderer/passes_3d/test_camera_controller_3d.h"
#include "renderer/passes_3d/test_mesh_gpu.h"
#include "renderer/passes_3d/test_mesh_pipeline.h"
#include "renderer/passes_3d/test_decal_pass.h"
#include "renderer/passes_3d/test_tracer_pass.h"
#include "renderer/passes_3d/test_skinned_mesh_pass.h"
#include "renderer/rhi/test_rhi_uniforms.h"
#include "renderer/sw3d/test_sw3d_clip.h"
#include "renderer/sw3d/test_sw3d_target.h"
#include "renderer/sw3d/test_sw3d_raster.h"
#include "renderer/rhi/test_rhi_cmd_list.h"
#include "renderer/rhi/test_rhi_device.h"
#include "renderer/rhi/test_rhi_types.h"
#include "scene/test_property_reflection.h"
#include "scene/test_scene_hierarchy.h"
#include "scene/test_scene_manager.h"
#include "scene/test_scene_prefab_spawner.h"
#include "scene/test_scene_commands.h"
#include "scene/test_scene_template.h"
#include "scene/test_scene_json_loader.h"
#include "scene/test_scene_json_reader.h"
#include "scene/test_scene_validation_report.h"
#include "scene/test_scene_opaque_component_store.h"
#include "scene/test_scene_migration_registry.h"
#include "scene/test_scene_json_writer.h"
#include "debug/test_in_game_console.h"
#include "integration/test_full_engine_runtime_loop.h"
#include "scene/test_scene_serializer.h"
#include "ui/test_ui_layout.h"
#include "ui/test_ui_render_pass.h"
#include "ui/test_ui_font_cache.h"
#include "ui/test_ui_text_shaper.h"
#include "ui/test_ui_widget_tree.h"
#include "ui/test_ui_widget_text_layout.h"
#include "ui/test_bitmap_font.h"
#include "ui/test_bitmap_font_unicode.h"

void test_suites_world_render_register(TestRunner *runner)
{
    test_rhi_readback_register_suite(runner);
    test_mock_rhi_texture_io_register_suite(runner);
    test_sdl_gpu_readback_register_suite(runner);
    test_ecs_entity_pool_register_suite(runner);
    test_ecs_sparse_set_register_suite(runner);
    test_ecs_world_register_suite(runner);
    test_ecs_query_register_suite(runner);
    test_ecs_command_buffer_register_suite(runner);
    test_ecs_scheduler_register_suite(runner);
    test_ecs_transform_system_register_suite(runner);

    test_scene_hierarchy_register_suite(runner);
    test_property_reflection_register_suite(runner);
    test_scene_serializer_register_suite(runner);
    test_scene_manager_register_suite(runner);
    test_scene_prefab_spawner_register_suite(runner);
    test_scene_commands_register_suite(runner);
    test_scene_template_register_suite(runner);
    test_scene_json_loader_register_suite(runner);
    test_scene_json_reader_register_suite(runner);
    test_scene_validation_report_register_suite(runner);
    test_scene_opaque_component_store_register_suite(runner);
    test_scene_migration_registry_register_suite(runner);
    test_scene_json_writer_register_suite(runner);

    test_asset_manifest_register_suite(runner);
    test_asset_loader_table_register_suite(runner);
    test_loader_raw_binary_register_suite(runner);
    test_loader_audio_wav_register_suite(runner);
    test_loader_texture_register_suite(runner);
    test_loader_shader_register_suite(runner);
    test_loader_font_atlas_register_suite(runner);
    test_loader_sprite_atlas_register_suite(runner);
    test_loader_tilemap_register_suite(runner);
    test_loader_animation_clip_register_suite(runner);
    test_mesh_3d_types_register_suite(runner);
    test_loader_mesh_3d_register_suite(runner);
    test_loader_material_3d_register_suite(runner);
    test_loader_cubemap_register_suite(runner);
    test_mesh_obj_loader_register_suite(runner);
    test_asset_cooker_register_suite(runner);
    test_loader_skeleton_register_suite(runner);
    test_loader_skinned_mesh_register_suite(runner);
    test_loader_skeletal_clip_register_suite(runner);
    test_asset_registry_register_suite(runner);
    test_asset_hot_reload_watcher_register_suite(runner);

    test_vfs_config_i18n_pipeline_register_suite(runner);
    test_headless_platform_input_audio_register_suite(runner);
    test_ecs_scene_asset_roundtrip_register_suite(runner);
    test_headless_rhi_render_graph_register_suite(runner);
    test_vertical_slice_data_validation_register_suite(runner);
    test_scale_100k_ecs_50k_sprites_register_suite(runner);
    test_corrupt_data_resilience_register_suite(runner);
    test_3d_expansion_zero_regression_register_suite(runner);

    test_rhi_types_register_suite(runner);
    test_rhi_cmd_list_register_suite(runner);
    test_rhi_device_register_suite(runner);

    test_mock_rhi_resources_register_suite(runner);
    test_mock_rhi_recorder_register_suite(runner);
    test_mock_rhi_device_register_suite(runner);

    test_sdl_gpu_format_mapping_register_suite(runner);
    test_sdl_gpu_state_mapping_register_suite(runner);
    test_sdl_gpu_pipeline_register_suite(runner);
    test_sdl_gpu_pipeline_cache_register_suite(runner);
    test_sdl_gpu_swapchain_register_suite(runner);
    test_sdl_gpu_resources_register_suite(runner);
    test_sdl_gpu_device_register_suite(runner);
    test_sdl_gpu_cmd_executor_register_suite(runner);
    test_sdl_gpu_transfer_register_suite(runner);
    test_sdl_gpu_retirement_register_suite(runner);
    test_sdl_gpu_frame_lifecycle_register_suite(runner);
    test_sdl_gpu_framebuffer_register_suite(runner);
    test_sdl_gpu_upload_ops_register_suite(runner);
    test_sdl_gpu_backend_factory_register_suite(runner);
    test_sdl_gpu_upload_ring_register_suite(runner);

    test_camera_system_register_suite(runner);
    test_material_cache_register_suite(runner);
    test_render_queue_register_suite(runner);
    test_render_graph_register_suite(runner);
    test_render_extract_system_register_suite(runner);
    test_render_interpolation_register_suite(runner);
    test_framebuffer_present_pass_register_suite(runner);

    test_sprite_component_register_suite(runner);
    test_sprite_batch_pass_register_suite(runner);
    test_tilemap_component_register_suite(runner);
    test_tilemap_pass_register_suite(runner);
    test_debug_2d_pass_register_suite(runner);
    test_sprite_animator_register_suite(runner);
    test_camera_controller_2d_register_suite(runner);
    test_mesh_3d_component_register_suite(runner);
    test_light_3d_component_register_suite(runner);
    test_shadow_depth_pass_register_suite(runner);
    test_forward_lit_pass_register_suite(runner);
    test_skybox_pass_register_suite(runner);
    test_debug_3d_pass_register_suite(runner);
    test_camera_controller_3d_register_suite(runner);
    test_mesh_gpu_register_suite(runner);
    test_mesh_pipeline_register_suite(runner);
    test_decal_pass_register_suite(runner);
    test_tracer_pass_register_suite(runner);
    test_skinned_mesh_pass_register_suite(runner);
    test_rhi_uniforms_register_suite(runner);
    test_sw3d_clip_register_suite(runner);
    test_sw3d_target_register_suite(runner);
    test_sw3d_raster_register_suite(runner);

    test_collision_layers_register_suite(runner);
    test_raycast_hit_register_suite(runner);
    test_physics_ecs_bridge_register_suite(runner);
    test_collider_2d_component_register_suite(runner);
    test_broadphase_grid_2d_register_suite(runner);
    test_narrowphase_2d_register_suite(runner);
    test_solver_2d_register_suite(runner);
    test_world_2d_register_suite(runner);
    test_collider_3d_component_register_suite(runner);
    test_broadphase_bvh_3d_register_suite(runner);
    test_narrowphase_3d_register_suite(runner);
    test_solver_3d_register_suite(runner);
    test_world_3d_register_suite(runner);

    test_ui_font_cache_register_suite(runner);
    test_ui_text_shaper_register_suite(runner);
    test_ui_layout_register_suite(runner);
    test_ui_widget_tree_register_suite(runner);
    test_ui_widget_text_layout_register_suite(runner);
    test_ui_render_pass_register_suite(runner);
    test_bitmap_font_register_suite(runner);
    test_bitmap_font_unicode_register_suite(runner);

    test_telemetry_tracker_register_suite(runner);
    test_profiler_overlay_register_suite(runner);
    test_in_game_console_register_suite(runner);
    test_crash_handler_register_suite(runner);
    test_replay_semantic_register_suite(runner);
    test_replay_recorder_register_suite(runner);
    test_replay_player_register_suite(runner);
    test_full_engine_runtime_loop_register_suite(runner);
}
