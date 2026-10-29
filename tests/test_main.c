#include "audio/backend_mock/test_mock_audio_backend.h"
#include "audio/backend_sdl3/test_sdl3_audio_backend.h"
#include "audio/test_audio_backend.h"
#include "audio/test_audio_engine.h"
#include "audio/test_audio_mixer.h"
#include "audio/test_audio_spatial3d.h"
#include "config/test_config_lexer.h"
#include "config/test_config_number.h"
#include "config/test_config_parser.h"
#include "config/test_config_schema.h"
#include "config/test_config_store.h"
#include "config/test_config_watcher.h"
#include "containers/test_dense_array.h"
#include "containers/test_handle.h"
#include "containers/test_hash_table.h"
#include "containers/test_ring_buffer.h"
#include "containers/test_slot_map.h"
#include "containers/test_string_intern.h"
#include "ecs/test_ecs_entity_pool.h"
#include "ecs/test_ecs_sparse_set.h"
#include "ecs/test_ecs_world.h"
#include "ecs/test_ecs_query.h"
#include "ecs/test_ecs_command_buffer.h"
#include "ecs/test_ecs_scheduler.h"
#include "scene/test_scene_hierarchy.h"
#include "scene/test_property_reflection.h"
#include "scene/test_scene_serializer.h"
#include "scene/test_scene_manager.h"
#include "assets/test_asset_manifest.h"
#include "assets/test_asset_loader_table.h"
#include "assets/test_loader_raw_binary.h"
#include "assets/test_loader_audio_wav.h"
#include "assets/test_loader_texture.h"
#include "assets/test_loader_shader.h"
#include "assets/test_loader_font_atlas.h"
#include "assets/test_asset_registry.h"
#include "core/test_clock_source.h"
#include "core/test_engine_app.h"
#include "core/test_engine_result.h"
#include "core/test_hash_fnv1a.h"
#include "core/test_string_view.h"
#include "core/test_time_accumulator.h"
#include "framework/test_runner.h"
#include "i18n/test_i18n_catalog.h"
#include "i18n/test_i18n_context.h"
#include "i18n/test_i18n_formatter.h"
#include "i18n/test_i18n_manifest.h"
#include "i18n/test_i18n_plural.h"
#include "i18n/test_i18n_utf8.h"
#include "input/test_input_action_map.h"
#include "input/test_input_binding_loader.h"
#include "input/test_input_device_state.h"
#include "input/test_input_manager.h"
#include "integration/test_headless_platform_input_audio.h"
#include "integration/test_vfs_config_i18n_pipeline.h"
#include "integration/test_ecs_scene_asset_roundtrip.h"
#include "integration/test_headless_rhi_render_graph.h"
#include "log/test_log_context.h"
#include "log/test_log_sink_memory.h"
#include "log/test_log_sink_vfs.h"
#include "math/test_random_pcg.h"
#include "math/test_scalar_ops.h"
#include "math/test_vec2.h"
#include "math/test_vec3.h"
#include "math/test_vec4.h"
#include "math/test_quat.h"
#include "math/test_mat4.h"
#include "math/test_aabb3.h"
#include "math/test_ray3.h"
#include "math/test_frustum.h"
#include "math/test_transform3d.h"
#include "math/test_transform2d_adapter.h"
#include "memory/test_allocator.h"
#include "memory/test_failing_allocator.h"
#include "memory/test_frame_arena.h"
#include "memory/test_freelist_allocator.h"
#include "memory/test_linear_arena.h"
#include "memory/test_os_memory_backend.h"
#include "memory/test_pool_allocator.h"
#include "memory/test_tracking_allocator.h"
#include "platform/backend_mock/test_mock_platform_backend.h"
#include "platform/backend_sdl3/test_sdl3_event_translator.h"
#include "platform/backend_sdl3/test_sdl3_platform_backend.h"
#include "platform/test_platform_events.h"
#include "platform/test_platform_window.h"
#include "vfs/test_vfs_archive_format.h"
#include "vfs/test_vfs_backend.h"
#include "vfs/test_vfs_backend_archive.h"
#include "vfs/test_vfs_backend_mock.h"
#include "vfs/test_vfs_backend_os.h"
#include "vfs/test_vfs_context.h"
#include "vfs/test_vfs_path.h"
#include "renderer/rhi/test_rhi_types.h"
#include "renderer/rhi/test_rhi_cmd_list.h"
#include "renderer/rhi/test_rhi_device.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_resources.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_recorder.h"
#include "renderer/backend_mock_rhi/test_mock_rhi_device.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_format_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_state_mapping.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_pipeline_cache.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_swapchain.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_resources.h"
#include "renderer/backend_sdl_gpu/test_sdl_gpu_device.h"
#include "renderer/core/test_camera_system.h"
#include "renderer/core/test_material_cache.h"
#include "renderer/core/test_render_queue.h"
#include "renderer/core/test_render_graph.h"
#include "assets/test_loader_sprite_atlas.h"
#include "assets/test_loader_tilemap.h"
#include "assets/test_loader_animation_clip.h"
#include "renderer/passes_2d/test_sprite_component.h"
#include "renderer/passes_2d/test_sprite_batch_pass.h"
#include "renderer/passes_2d/test_tilemap_component.h"
#include "renderer/passes_2d/test_tilemap_pass.h"
#include "renderer/passes_2d/test_debug_2d_pass.h"
#include "renderer/passes_2d/test_sprite_animator.h"
#include "renderer/passes_2d/test_camera_controller_2d.h"
#include "physics/common/test_collision_layers.h"
#include "physics/common/test_raycast_hit.h"
#include "physics/physics_2d/test_collider_2d_component.h"
#include "physics/physics_2d/test_broadphase_grid_2d.h"
#include "physics/physics_2d/test_narrowphase_2d.h"
#include "physics/physics_2d/test_solver_2d.h"
#include "physics/physics_2d/test_world_2d.h"
#include "ui/test_ui_text_shaper.h"
#include "ui/test_ui_layout.h"
#include "ui/test_ui_widget_tree.h"
#include "ui/test_ui_render_pass.h"
#include "debug/test_telemetry_tracker.h"
#include "debug/test_profiler_overlay.h"

int main(int argc, char **argv)
{
    TestRunner runner = {0};

    test_runner_init(&runner);

    test_engine_result_register_suite(&runner);
    test_string_view_register_suite(&runner);
    test_hash_fnv1a_register_suite(&runner);
    test_clock_source_register_suite(&runner);
    test_time_accumulator_register_suite(&runner);
    test_engine_app_register_suite(&runner);

    test_scalar_ops_register_suite(&runner);
    test_random_pcg_register_suite(&runner);
    test_vec2_register_suite(&runner);
    test_vec3_register_suite(&runner);
    test_vec4_register_suite(&runner);
    test_quat_register_suite(&runner);
    test_mat4_register_suite(&runner);
    test_aabb3_register_suite(&runner);
    test_ray3_register_suite(&runner);
    test_frustum_register_suite(&runner);
    test_transform3d_register_suite(&runner);
    test_transform2d_adapter_register_suite(&runner);
    test_ecs_entity_pool_register_suite(&runner);
    test_ecs_sparse_set_register_suite(&runner);
    test_ecs_world_register_suite(&runner);
    test_ecs_query_register_suite(&runner);
    test_ecs_command_buffer_register_suite(&runner);
    test_ecs_scheduler_register_suite(&runner);
    test_scene_hierarchy_register_suite(&runner);
    test_property_reflection_register_suite(&runner);
    test_scene_serializer_register_suite(&runner);
    test_scene_manager_register_suite(&runner);
    test_asset_manifest_register_suite(&runner);
    test_asset_loader_table_register_suite(&runner);
    test_loader_raw_binary_register_suite(&runner);
    test_loader_audio_wav_register_suite(&runner);
    test_loader_texture_register_suite(&runner);
    test_loader_shader_register_suite(&runner);
    test_loader_font_atlas_register_suite(&runner);
    test_loader_sprite_atlas_register_suite(&runner);
    test_loader_tilemap_register_suite(&runner);
    test_loader_animation_clip_register_suite(&runner);
    test_asset_registry_register_suite(&runner);

    test_allocator_register_suite(&runner);
    test_os_memory_backend_register_suite(&runner);
    test_tracking_allocator_register_suite(&runner);
    test_failing_allocator_register_suite(&runner);
    test_linear_arena_register_suite(&runner);
    test_frame_arena_register_suite(&runner);
    test_pool_allocator_register_suite(&runner);
    test_freelist_allocator_register_suite(&runner);

    test_handle_register_suite(&runner);
    test_dense_array_register_suite(&runner);
    test_slot_map_register_suite(&runner);
    test_hash_table_register_suite(&runner);
    test_string_intern_register_suite(&runner);
    test_ring_buffer_register_suite(&runner);

    test_vfs_path_register_suite(&runner);
    test_vfs_backend_register_suite(&runner);
    test_vfs_context_register_suite(&runner);
    test_vfs_backend_mock_register_suite(&runner);
    test_vfs_backend_os_register_suite(&runner);
    test_vfs_archive_format_register_suite(&runner);
    test_vfs_backend_archive_register_suite(&runner);

    test_config_lexer_register_suite(&runner);
    test_config_number_register_suite(&runner);
    test_config_store_register_suite(&runner);
    test_config_parser_register_suite(&runner);
    test_config_schema_register_suite(&runner);
    test_config_watcher_register_suite(&runner);

    test_i18n_utf8_register_suite(&runner);
    test_i18n_plural_register_suite(&runner);
    test_i18n_formatter_register_suite(&runner);
    test_i18n_catalog_register_suite(&runner);
    test_i18n_manifest_register_suite(&runner);
    test_i18n_context_register_suite(&runner);

    test_log_context_register_suite(&runner);
    test_log_sink_memory_register_suite(&runner);
    test_log_sink_vfs_register_suite(&runner);

    test_platform_events_register_suite(&runner);
    test_platform_window_register_suite(&runner);
    test_sdl3_event_translator_register_suite(&runner);
    test_sdl3_platform_backend_register_suite(&runner);
    test_mock_platform_backend_register_suite(&runner);

    test_input_device_state_register_suite(&runner);
    test_input_action_map_register_suite(&runner);
    test_input_binding_loader_register_suite(&runner);
    test_input_manager_register_suite(&runner);

    test_audio_backend_register_suite(&runner);
    test_mock_audio_backend_register_suite(&runner);
    test_sdl3_audio_backend_register_suite(&runner);
    test_audio_mixer_register_suite(&runner);
    test_audio_spatial3d_register_suite(&runner);
    test_audio_engine_register_suite(&runner);

    test_vfs_config_i18n_pipeline_register_suite(&runner);
    test_headless_platform_input_audio_register_suite(&runner);
    test_ecs_scene_asset_roundtrip_register_suite(&runner);

    test_rhi_types_register_suite(&runner);
    test_rhi_cmd_list_register_suite(&runner);
    test_rhi_device_register_suite(&runner);

    test_mock_rhi_resources_register_suite(&runner);
    test_mock_rhi_recorder_register_suite(&runner);
    test_mock_rhi_device_register_suite(&runner);

    test_sdl_gpu_format_mapping_register_suite(&runner);
    test_sdl_gpu_state_mapping_register_suite(&runner);
    test_sdl_gpu_pipeline_register_suite(&runner);
    test_sdl_gpu_pipeline_cache_register_suite(&runner);
    test_sdl_gpu_swapchain_register_suite(&runner);
    test_sdl_gpu_resources_register_suite(&runner);
    test_sdl_gpu_device_register_suite(&runner);
    test_camera_system_register_suite(&runner);
    test_material_cache_register_suite(&runner);
    test_render_queue_register_suite(&runner);
    test_render_graph_register_suite(&runner);
    test_sprite_component_register_suite(&runner);
    test_sprite_batch_pass_register_suite(&runner);
    test_tilemap_component_register_suite(&runner);
    test_tilemap_pass_register_suite(&runner);
    test_debug_2d_pass_register_suite(&runner);
    test_sprite_animator_register_suite(&runner);
    test_camera_controller_2d_register_suite(&runner);
    test_collision_layers_register_suite(&runner);
    test_raycast_hit_register_suite(&runner);
    test_collider_2d_component_register_suite(&runner);
    test_broadphase_grid_2d_register_suite(&runner);
    test_narrowphase_2d_register_suite(&runner);
    test_solver_2d_register_suite(&runner);
    test_world_2d_register_suite(&runner);
    test_headless_rhi_render_graph_register_suite(&runner);
    test_ui_text_shaper_register_suite(&runner);
    test_ui_layout_register_suite(&runner);
    test_ui_widget_tree_register_suite(&runner);
    test_ui_render_pass_register_suite(&runner);
    test_telemetry_tracker_register_suite(&runner);
    test_profiler_overlay_register_suite(&runner);

    return test_runner_execute(&runner, argc, argv);
}
