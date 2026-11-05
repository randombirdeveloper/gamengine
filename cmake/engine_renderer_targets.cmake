add_library(engine_rhi STATIC
    src/renderer/rhi/rhi_readback.h
    src/renderer/rhi/rhi_readback.c
    src/renderer/rhi/rhi_uniforms.h
    src/renderer/rhi/rhi_uniforms.c
    src/renderer/rhi/rhi_defs.h
    src/renderer/rhi/rhi_types.h
    src/renderer/rhi/rhi_types.c
    src/renderer/rhi/rhi_cmd_list.h
    src/renderer/rhi/rhi_cmd_list.c
    src/renderer/rhi/rhi_device.h
    src/renderer/rhi/rhi_device.c
)

add_dependencies(engine_rhi compliance_audit)

target_link_libraries(engine_rhi
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_mock_rhi STATIC
    src/renderer/backend_mock_rhi/mock_rhi_texture_io.h
    src/renderer/backend_mock_rhi/mock_rhi_texture_io.c
    src/renderer/backend_mock_rhi/mock_rhi_defs.h
    src/renderer/backend_mock_rhi/mock_rhi_resources.h
    src/renderer/backend_mock_rhi/mock_rhi_resources.c
    src/renderer/backend_mock_rhi/mock_rhi_recorder.h
    src/renderer/backend_mock_rhi/mock_rhi_recorder.c
    src/renderer/backend_mock_rhi/mock_rhi_device.h
    src/renderer/backend_mock_rhi/mock_rhi_device.c
)

add_dependencies(engine_backend_mock_rhi compliance_audit)

target_link_libraries(engine_backend_mock_rhi
    PUBLIC
        engine_rhi
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_sdl_gpu STATIC
    src/renderer/backend_sdl_gpu/sdl_gpu_readback.h
    src/renderer/backend_sdl_gpu/sdl_gpu_readback.c
    src/renderer/backend_sdl_gpu/sdl_gpu_upload_ops.h
    src/renderer/backend_sdl_gpu/sdl_gpu_upload_ops.c
    src/renderer/backend_sdl_gpu/sdl_gpu_framebuffer_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_framebuffer.h
    src/renderer/backend_sdl_gpu/sdl_gpu_framebuffer.c
    src/renderer/backend_sdl_gpu/sdl_gpu_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h
    src/renderer/backend_sdl_gpu/sdl_gpu_format_mapping.c
    src/renderer/backend_sdl_gpu/sdl_gpu_state_mapping.h
    src/renderer/backend_sdl_gpu/sdl_gpu_state_mapping.c
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline.h
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline.c
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.h
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline_cache.c
    src/renderer/backend_sdl_gpu/sdl_gpu_resources.h
    src/renderer/backend_sdl_gpu/sdl_gpu_resources.c
    src/renderer/backend_sdl_gpu/sdl_gpu_swapchain.h
    src/renderer/backend_sdl_gpu/sdl_gpu_swapchain.c
    src/renderer/backend_sdl_gpu/sdl_gpu_transfer_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_transfer.h
    src/renderer/backend_sdl_gpu/sdl_gpu_transfer.c
    src/renderer/backend_sdl_gpu/sdl_gpu_cmd_executor_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_cmd_executor.h
    src/renderer/backend_sdl_gpu/sdl_gpu_cmd_executor.c
    src/renderer/backend_sdl_gpu/sdl_gpu_retirement_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_retirement.h
    src/renderer/backend_sdl_gpu/sdl_gpu_retirement.c
    src/renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle.h
    src/renderer/backend_sdl_gpu/sdl_gpu_frame_lifecycle.c
    src/renderer/backend_sdl_gpu/sdl_gpu_device.h
    src/renderer/backend_sdl_gpu/sdl_gpu_device.c
    src/renderer/backend_sdl_gpu/sdl_gpu_backend_factory_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_backend_factory.h
    src/renderer/backend_sdl_gpu/sdl_gpu_backend_factory.c
    src/renderer/backend_sdl_gpu/sdl_gpu_upload_ring_defs.h
    src/renderer/backend_sdl_gpu/sdl_gpu_upload_ring.h
    src/renderer/backend_sdl_gpu/sdl_gpu_upload_ring.c
)

add_dependencies(engine_backend_sdl_gpu compliance_audit)

target_link_libraries(engine_backend_sdl_gpu
    PUBLIC
        engine_rhi
        engine_foundation
        engine_platform_input_audio
        SDL3::SDL3
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_renderer_core STATIC
    src/renderer/core/camera_defs.h
    src/renderer/core/camera_system.h
    src/renderer/core/camera_system.c
    src/renderer/core/render_defs.h
    src/renderer/core/material_cache.h
    src/renderer/core/material_cache.c
    src/renderer/core/render_queue.h
    src/renderer/core/render_queue.c
    src/renderer/core/render_graph.h
    src/renderer/core/render_graph.c
    src/renderer/core/framebuffer_present_pass_defs.h
    src/renderer/core/framebuffer_present_pass.h
    src/renderer/core/framebuffer_present_pass.c
    src/renderer/core/render_interpolation_defs.h
    src/renderer/core/render_interpolation.h
    src/renderer/core/render_interpolation.c
)

add_dependencies(engine_renderer_core compliance_audit)

target_link_libraries(engine_renderer_core
    PUBLIC
        engine_ecs
        engine_rhi
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_passes_2d STATIC
    src/renderer/passes_2d/passes_2d_defs.h
    src/renderer/passes_2d/sprite_component.h
    src/renderer/passes_2d/sprite_component.c
    src/renderer/passes_2d/sprite_batch_pass.h
    src/renderer/passes_2d/sprite_batch_pass.c
    src/renderer/passes_2d/tilemap_component.h
    src/renderer/passes_2d/tilemap_component.c
    src/renderer/passes_2d/tilemap_pass.h
    src/renderer/passes_2d/tilemap_pass.c
    src/renderer/passes_2d/debug_2d_pass_defs.h
    src/renderer/passes_2d/debug_2d_pass.h
    src/renderer/passes_2d/debug_2d_pass.c
    src/renderer/passes_2d/sprite_animator_defs.h
    src/renderer/passes_2d/sprite_animator.h
    src/renderer/passes_2d/sprite_animator.c
    src/renderer/passes_2d/camera_controller_2d_defs.h
    src/renderer/passes_2d/camera_controller_2d.h
    src/renderer/passes_2d/camera_controller_2d.c
)

add_dependencies(engine_passes_2d compliance_audit)

target_link_libraries(engine_passes_2d
    PUBLIC
        engine_renderer_core
        engine_assets
        engine_rhi
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_ui STATIC
    src/ui/bitmap_font_defs.h
    src/ui/bitmap_font.h
    src/ui/bitmap_font.c
    src/ui/bitmap_font_unicode_defs.h
    src/ui/bitmap_font_unicode.h
    src/ui/bitmap_font_unicode.c
    src/ui/ui_defs.h
    src/ui/ui_font_cache_defs.h
    src/ui/ui_font_cache.h
    src/ui/ui_font_cache.c
    src/ui/ui_text_shaper.h
    src/ui/ui_text_shaper.c
    src/ui/ui_layout.h
    src/ui/ui_layout.c
    src/ui/ui_widget_tree.h
    src/ui/ui_widget_tree.c
    src/ui/ui_widget_text_layout.c
    src/ui/ui_render_pass.h
    src/ui/ui_render_pass.c
)

add_dependencies(engine_ui compliance_audit)

target_link_libraries(engine_ui
    PUBLIC
        engine_renderer_core
        engine_passes_2d
        engine_assets
        engine_data
        engine_rhi
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_passes_3d STATIC
    src/renderer/passes_3d/decal_pass_defs.h
    src/renderer/passes_3d/decal_pass.h
    src/renderer/passes_3d/decal_pass.c
    src/renderer/passes_3d/skinned_mesh_pass_defs.h
    src/renderer/passes_3d/skinned_mesh_pass.h
    src/renderer/passes_3d/skinned_mesh_pass.c
    src/renderer/passes_3d/tracer_pass_defs.h
    src/renderer/passes_3d/tracer_pass.h
    src/renderer/passes_3d/tracer_pass.c
    src/renderer/passes_3d/mesh_gpu.h
    src/renderer/passes_3d/mesh_gpu.c
    src/renderer/passes_3d/mesh_pipeline_defs.h
    src/renderer/passes_3d/mesh_pipeline.h
    src/renderer/passes_3d/mesh_pipeline.c
    src/renderer/passes_3d/passes_3d_defs.h
    src/renderer/passes_3d/mesh_3d_component.h
    src/renderer/passes_3d/mesh_3d_component.c
    src/renderer/passes_3d/light_3d_component.h
    src/renderer/passes_3d/light_3d_component.c
    src/renderer/passes_3d/shadow_depth_pass.h
    src/renderer/passes_3d/shadow_depth_pass.c
    src/renderer/passes_3d/forward_lit_pass.h
    src/renderer/passes_3d/forward_lit_pass.c
    src/renderer/passes_3d/skybox_pass.h
    src/renderer/passes_3d/skybox_pass.c
    src/renderer/passes_3d/debug_3d_pass.h
    src/renderer/passes_3d/debug_3d_pass.c
    src/renderer/passes_3d/camera_controller_3d.h
    src/renderer/passes_3d/camera_controller_3d.c
)

add_dependencies(engine_passes_3d compliance_audit)

target_link_libraries(engine_passes_3d
    PUBLIC
        engine_renderer_core
        engine_assets
        engine_scene
        engine_rhi
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_render_extract STATIC
    src/renderer/core/render_extract_system_defs.h
    src/renderer/core/render_extract_system.h
    src/renderer/core/render_extract_system.c
)

add_dependencies(engine_render_extract compliance_audit)

target_link_libraries(engine_render_extract
    PUBLIC
        engine_passes_2d
        engine_passes_3d
        engine_ecs
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)


add_library(engine_sw3d STATIC
    src/renderer/sw3d/sw3d_defs.h
    src/renderer/sw3d/sw3d_clip.h
    src/renderer/sw3d/sw3d_clip.c
    src/renderer/sw3d/sw3d_target.h
    src/renderer/sw3d/sw3d_target.c
    src/renderer/sw3d/sw3d_raster.h
    src/renderer/sw3d/sw3d_raster.c
)

add_dependencies(engine_sw3d compliance_audit)

target_link_libraries(engine_sw3d
    PUBLIC
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
