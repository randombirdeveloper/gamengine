# FPS Q09 Real Decal Normal-Height Shader and Clipped Receiver Footprint Validation

Date: 5 November 2026. Implementation milestone Q09 (D14 / R12).

## Implemented and verified

- Dedicated decal shader (`data/shaders/fps_decal.vert.glsl` and `data/shaders/fps_decal.frag.glsl`, compiled to SPIR-V `data/shaders/spirv/fps_decal.vert.spv` and `data/shaders/spirv/fps_decal.frag.spv`):
  - Vertex shader consumes 4 `Vertex3D` attributes (`position`, `normal`, `uv0`, `tangent`), transforms normals via inverse-transpose (`transpose(inverse(mat3(object_data.model)))`), orthogonalizes tangent via Gram-Schmidt, and derives `world_bitangent = normalize(cross(n, t)) * in_tangent.w`.
  - Fragment shader binds both `albedo` (`set = 2, binding = 0`) and tangent-space `normal_height` (`set = 2, binding = 1`), decodes tangent-space XY normal slope and height/cavity channel (`nh.a`), computes quadratic cavity occlusion (`1.0 - 0.55 * cavity_depth^2`) and tangent-space directional rim relief (`0.65 * dot(perturbed_normal - n, rim_light)`), and discards transparent border fragments (`alpha < 0.001`).
- Dual-sampler RHI decal pipeline and pass contract (`mesh_pipeline_create_decals` and `decal_pass_record`):
  - `mesh_pipeline_create_decals` declares `MESH_PIPELINE_DECAL_SAMPLERS = 2U` on the fragment shader and `MESH_PIPELINE_DECAL_ATTRIBUTES = 4U` (`position`, `normal`, `uv0`, `tangent`) with depth test enabled, depth write disabled (`LESS_OR_EQUAL`), and alpha blending (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`).
  - `decal_pass_record` binds `context->sampler` to both sampler slot `0` and sampler slot `1`, binds `material_albedos[slot]` to texture slot `0`, and binds `material_normals[slot]` (with `default_normal` / `flat_normal_texture` fallback) to texture slot `1`.
- Polygon and triangle-level receiver footprint clipping (`src/game/fps_decal_geometry.c`):
  - Implemented Sutherland-Hodgman 3D polygon + UV clipping (`fps_decal_clip_polygon_to_bounds`) against all 6 receiver local bounds planes with face-depth rejection, preserving exact UV scale (`[0, 1]`) across clipped edges instead of shrinking or sliding an unclipped quad.
  - Implemented triangle mesh edge clipping (`fps_decal_clip_polygon_to_triangle`) against the 3 inward half-planes of an arbitrary 3D receiver triangle.
  - Implemented refrigerator shelf and compartment sub-bounds clipping (`fps_decal_resolve_fridge_subbounds`) so interior fridge impacts (`FPS_HOSPITAL_PROP_FRIDGE`, `session == 1`) clip cleanly at shelf dividers and compartment walls without overhanging across bays.
  - Implemented world-space polygon vertex transformation (`fps_decal_transform_polygon_to_world`) and inverse-transpose + Gram-Schmidt frame transformation (`fps_decal_transform_frame_to_world`) across receiver rotation and non-uniform scale.
- Dynamic clipped polygon vertex/index upload (`FpsImpactPool`, `FpsGpuView`, `decal_pass_record`):
  - `FpsImpactPool` stores receiver-local clipped polygon vertices and UVs (`local_vertices`, `uvs`, `vertex_count`) and updates `world_vertices`, `world_normal`, `tangent`, and `bitangent` across moving/rotating door and fridge leaves (`fps_impact_pool_update`).
  - `decal_pass_record` triangulates each clipped convex polygon (`3..8` vertices) as a triangle fan into `decal_staging_vertices` and `decal_staging_indices` and uploads once per frame to `decal_vb` and `decal_ib`, replacing the legacy UV-less cube buffer.
- Controlled real-hardware SDL_GPU ROI verification (`renderer.sdl_gpu_readback` -> `decal_normal_height_and_clipped_polygon_gpu_roi`):
  - Renders an identical uniform-albedo decal (`0xFF808080`) on a real `SdlGpuDevice` with normal/height OFF (`flat_normal_tex = 0xFFFF7F7F`) vs normal/height ON (`relief_normal_tex` and the 3 shipped normal/height assets `@assets://textures/fps_decal_concrete_norm.tex`, `fps_decal_metal_norm.tex`, `fps_decal_wood_norm.tex`) at both perpendicular (close) and oblique surface orientations.
  - Confirms non-zero pixel ROI relief (`diff_pixels >= 64`, `brighter_pixels > 0`, `darker_pixels > 0`, `max_delta >= 12`), mutually distinct pixel digests across concrete, metal, and wood normal/height maps, and `0` overhang pixels in the clipped-off receiver boundary margin (`x in [23..30]`).

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build (including `glslang` SPIR-V compilation of `fps_decal.vert.spv` and `fps_decal.frag.spv`): passed with 0 warnings and 0 errors (`-Werror`).
- Focused `game.fps_decal_geometry`: 10 cases, 92 assertions, all passed.
- Focused `game.fps_impact_pool`: 9 cases, 107 assertions, all passed.
- Focused `renderer.decal_pass`: 5 cases, 84 assertions, all passed.
- Focused `renderer.mesh_pipeline`: 1 case, 8 assertions, all passed.
- Focused `renderer.sdl_gpu_readback`: 2 cases, 411 assertions, all passed.
- Focused `fps_gpu_frame`: 1 case, 12 assertions, all passed.
- Focused `fps_gpu_view`: 3 cases, 18779 assertions, all passed.
- Full CTest suite: 382 suites, 1092 cases, 659348 assertions, 100% passed, 0 failures, 0 leaked bytes.
- Editor executable `--self-test`: 12/12 passed, exit code 0.

## Q09 result

Q09 code, shader, RHI layout, polygon/triangle footprint clipping, and real-hardware SDL_GPU normal/height ON vs OFF ROI verification gates pass. Proceed to Q10.

