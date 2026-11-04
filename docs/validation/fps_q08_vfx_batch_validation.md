# FPS Q08 Real VFX Geometry and Batch Validation

Date: 5 November 2026. Implementation milestone Q08 (D13 / R11).

## Implemented and verified

- Real 2D quad geometry (D13 / R11): Replaced cube vertex/index buffer with a dedicated 2D quad mesh (4 vertices, 6 indices, zero depth thickness) in FpsGpuView (quad_mesh) uploaded via upload_quad in fps_gpu_assets. Flashes and particles use camera-facing billboards on this planar quad, eliminating solid 3D box appearance.
- Bounded ribbon vertex/instance batching for tracers: Replaced per-element uniform push and per-element draw calls in tracer_pass with dynamic ribbon batching into tracer_vertex_buffer and static pre-indexed tracer_index_buffer. All active tracers (up to 128) are generated into world-space camera-facing ribbons and dispatched in a single batched indexed draw call (rhi_cmd_draw_indexed).
- Alpha and additive pipeline separation (R11): Added mesh_pipeline_create_alpha_effects for alpha-blended transparent materials (SRC_ALPHA, ONE_MINUS_SRC_ALPHA, depth test enabled, depth write disabled). Tracers bind the additive pipeline (SRC_ALPHA, ONE) while flashes and particles bind alpha_pipeline, guaranteeing correct optical characteristics.
- Shader texture alpha cutout and smooth blend (D13): Updated data/shaders/fps_mesh.frag.glsl and recompiled SPIR-V to consume texture(albedo, uv).a * surface_color.a with discard threshold for invisible fragments. Flashes render with authentic circular alpha contour without box borders or near-wall clipping artifacts.
- Muzzle socket attachment across recoil and movement (Q06 to Q08): Implemented fps_muzzle_effects_sync_muzzle in fps_muzzle_effects, called every frame from fps_gpu_frame with the current animated weapon muzzle world socket (from fps_weapon_pose_resolve). Muzzle flash stays firmly locked to the animated weapon barrel without detaching during fire recoil, bobbing, or rotation.
- Pellet hit endpoint clamping: Verified that bullet tracers end exactly at the surface hit position (from hitscan query or cover contact) rather than passing through walls or obstacles.
- Shotgun multi-pellet parity: Verified that shotgun blast produces exactly 1 muzzle flash and 8 distinct active tracers all sharing identical shot ID, with endpoints distributed by recoil and spread pattern.
- Draw and upload telemetry: Added TracerPassStats tracking tracer_draw_count, flash_draw_count, particle_draw_count, total_draw_count, upload_count, and vertex_upload_bytes. Verified that 8 shotgun pellets produce tracer_draw_count = 1 and upload_count = 1.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with warnings treated as fatal errors (-Werror /WX).
- Focused renderer.tracer_pass: 6 cases, 95 assertions, all passed.
- Focused fps_muzzle_effects: 12 cases, 244 assertions, all passed.
- Focused fps_gpu_frame: 1 case, 12 assertions, all passed.
- Focused fps_gpu_view: 3 cases, 18775 assertions, all passed.
- Focused fps_gpu_assets: 1 case, 13 assertions, all passed.
- Focused fps_gpu_draw: 1 case, 22 assertions, all passed.
- Focused renderer.mesh_pipeline: 1 case, 6 assertions, all passed.
- Full CTest suite: 100% tests passed, 0 failures, 0 leaks.
- Editor executable --self-test: 12/12 passed, exit code 0.

## Q08 result

Q08 code, tests, and verification gates pass. Real 2D quad geometry, bounded tracer ribbon batching (1 draw call per batch), alpha/additive pipeline separation, shader texture alpha cutout, and animated muzzle socket tracking are fully verified. Proceed to Q09.

