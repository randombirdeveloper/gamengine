# Data Schema 04: `SDL_GPU` Shader Pipeline & Unified Uniform Binding Contract

## 1. Cross-Platform Shader Manifest (`data/manifests/shaders.manifest`)

`SDL_GPUDevice` runs natively across Vulkan (`SPIR-V`), Direct3D 12 (`DXIL`), and Metal (`MSL`). `src/assets/loader_shader.c` selects the binary blob matching `rhi_device_query_supported_shader_formats()` from a declarative shader manifest—ensuring zero platform-specific shader paths in C17 source code:

```ini
[shader.sprite_batch_vs]
stage = "vertex"
spirv_uri = "@shaders://spirv/sprite_batch.vert.spv"
dxil_uri = "@shaders://dxil/sprite_batch.vert.dxil"
msl_uri = "@shaders://msl/sprite_batch.vert.msl"
entry_point = "main_vs"
uniform_buffer_count = 1
storage_buffer_count = 0
sampler_count = 0

[shader.sprite_batch_fs]
stage = "fragment"
spirv_uri = "@shaders://spirv/sprite_batch.frag.spv"
dxil_uri = "@shaders://dxil/sprite_batch.frag.dxil"
msl_uri = "@shaders://msl/sprite_batch.frag.msl"
entry_point = "main_fs"
uniform_buffer_count = 0
storage_buffer_count = 0
sampler_count = 1

[shader.mesh_forward_pbr_vs]
stage = "vertex"
spirv_uri = "@shaders://spirv/mesh_forward_pbr.vert.spv"
dxil_uri = "@shaders://dxil/mesh_forward_pbr.vert.dxil"
msl_uri = "@shaders://msl/mesh_forward_pbr.vert.msl"
entry_point = "main_vs"
uniform_buffer_count = 2
storage_buffer_count = 0
sampler_count = 0
```

---

## 2. Canonical GPU Uniform Buffer Binding Slots (Shared Across 2D & 3D)

To guarantee that 2D passes (`SpriteBatchPass`, `TilemapPass`, `UiCanvasPass`) and Phase-8 3D passes (`StaticMeshOpaquePass`, `ForwardLitPass`) interoperate cleanly inside `RenderGraph`, every graphics shader adheres to a fixed uniform slot convention defined in `src/renderer/rhi/rhi_defs.h`:

| Uniform Slot | Constant Macro (`rhi_defs.h`) | C17 Struct Layout (`std140` 16-Byte Aligned) | Consumers |
| :--- | :--- | :--- | :--- |
| **Vertex Slot `0`** | `RHI_UBO_SLOT_CAMERA_FRAME` | `Mat4 view`, `Mat4 proj`, `Mat4 view_proj`, `Vec4 cam_pos_time` | **ALL** 2D World, 3D World & Screen UI Passes |
| **Vertex Slot `1`** | `RHI_UBO_SLOT_OBJECT_DRAW` | `Mat4 model_to_world`, `Mat4 normal_matrix`, `Vec4 custom_params` | 3D Static Meshes, Chunk Offsets, Gizmos |
| **Fragment Slot `0`** | `RHI_UBO_SLOT_SCENE_LIGHTING` | Ambient RGB, Directional Light Dir/Color/ShadowMat, Point Light Count | 3D `ForwardLitPass` & Optional Lit 2.5D Sprites |
| **Fragment Slot `1`** | `RHI_UBO_SLOT_MATERIAL_PARAMS` | Base Color Tint, Roughness, Metallic, Emissive, Alpha Cutoff | 3D PBR Materials & UI SDF Text Parameters |

---

## 3. Standardized Vertex Layout Contracts

All vertex layouts are constructed declaratively via `RhiVertexLayoutDesc` arrays so `RhiDevice` contains zero hardcoded vertex formats:

### Layout A: `Vertex2DSprite` (`36` bytes per vertex, or `64` bytes per instanced quad)

| Location | Attribute Name | `RhiVertexFormat` | Offset | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `0` | `world_position` | `RHI_VERTEX_FORMAT_FLOAT3` | `0` | Transformed `(x, y, z_depth)` in 3D world space! |
| `1` | `uv_layer` | `RHI_VERTEX_FORMAT_FLOAT3` | `12` | `(u, v, array_slice_index)` supporting `2D_ARRAY` atlases |
| `2` | `color_rgba8` | `RHI_VERTEX_FORMAT_UBYTE4_NORM` | `24` | Packed linear/sRGB vertex tint & alpha |

*(Notice Location `0` is already `FLOAT3` `(x, y, z_depth)`, allowing 2D sprites to participate directly in hardware depth-buffer testing alongside 3D meshes!)*

### Layout B: `Vertex2DUiGlyph` (`24` bytes per vertex)

| Location | Attribute Name | `RhiVertexFormat` | Offset | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `0` | `screen_pos_z` | `RHI_VERTEX_FORMAT_FLOAT3` | `0` | Anchored High-DPI canvas `(x, y, panel_z)` |
| `1` | `atlas_uv` | `RHI_VERTEX_FORMAT_FLOAT2` | `12` | Unicode SDF / bitmap font atlas UV |
| `2` | `tint_rgba8` | `RHI_VERTEX_FORMAT_UBYTE4_NORM` | `20` | Text / 9-slice widget color |

### Layout C: Phase-8 `Vertex3DStaticMesh` (`48` bytes per vertex)

| Location | Attribute Name | `RhiVertexFormat` | Offset | Purpose |
| :--- | :--- | :--- | :--- | :--- |
| `0` | `local_position` | `RHI_VERTEX_FORMAT_FLOAT3` | `0` | Local mesh XYZ coordinates |
| `1` | `local_normal` | `RHI_VERTEX_FORMAT_FLOAT3` | `12` | Unit surface normal |
| `2` | `local_tangent` | `RHI_VERTEX_FORMAT_FLOAT4` | `24` | Unit tangent XYZ + handedness sign `W` |
| `3` | `texcoord_0` | `RHI_VERTEX_FORMAT_FLOAT2` | `40` | Primary PBR material UV |
