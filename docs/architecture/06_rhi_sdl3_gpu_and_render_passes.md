# Architecture 06: Render Hardware Interface (`RhiDevice`), `SDL_GPU` Backend & Render Passes

## 1. Why `RhiDevice` + `SDL_GPU` (Never Raw `SDL_Renderer`)

SDL3 ships with the modern, cross-platform **`SDL_GPU`** API (`<SDL3/SDL_gpu.h>`), providing explicit command buffers, graphics/compute pipelines, vertex/index buffers, uniform/storage bindings, depth-stencil attachments, and SPIR-V / DXIL / MSL shader execution over Vulkan, Direct3D 12, and Metal.

By wrapping `SDL_GPU` behind our engine-owned **`RhiDevice` VTable** (`src/renderer/rhi/`), we achieve two decisive architectural wins:

1. **Headless Deterministic Testing (`backend_mock_rhi`)**: Every render pass, sprite batcher, camera frustum culler, UI text renderer, and future 3D mesh pass is unit-tested in CI without a physical GPU or monitor by recording and asserting submitted `RhiCommand` streams!
2. **True 2D-to-3D Pipeline Continuity**: 2D sprites and 3D PBR meshes submit vertices, shaders, textures, and `CameraFrameUniforms` (`Mat4 view_projection`) to the **exact same RHI**!

---

## 2. RHI Resource & Command Architecture (`src/renderer/rhi/`)

```mermaid
flowchart TB
    RG["RenderGraph Executor (renderer/core/render_graph)"]
    P2D["2D Passes: SpriteBatchPass | TilemapPass | UiCanvasPass | Debug2DPass"]
    P3D["3D Extension Passes: DepthPrepass | ShadowPass | StaticMeshPass | ForwardLitPass"]
    RQ["64-Bit Sort-Key RenderQueue (Pass | Layer | Pipeline | Material | Depth)"]
    RHI["RhiDevice VTable Interface (renderer/rhi/rhi_device.h)"]
    SDL["SdlGpuBackend (renderer/backend_sdl_gpu/)"]
    MOCK["MockRhiBackend (renderer/backend_mock_rhi/)"]

    P2D --> RQ
    P3D --> RQ
    RQ --> RG
    RG --> RHI
    RHI --> SDL
    RHI --> MOCK
```

### Core RHI Handle Types & Descriptors (`rhi_types.h`)

- `RhiBufferHandle`: Vertex, Index, Uniform, and Transfer staging buffers.
- `RhiTextureHandle`: 2D textures, 2D texture arrays (ideal for bleeding-free 2D tilemaps & sprite batching!), cubemaps (3D skyboxes/IBL), and depth-stencil targets (`D32_FLOAT`, `D24_UNORM_S8_UINT`).
- `RhiSamplerHandle`: Nearest-pixel (crisp 2D pixel art), bilinear, trilinear, and anisotropic samplers configured via `@config://renderer.cfg`.
- `RhiShaderHandle`: Loaded from `@shaders://` manifest entries selecting SPIR-V, DXIL, or MSL blobs matched to `rhi_device_get_shader_format_mask()`.
- `RhiPipelineHandle`: Immutable graphics pipeline state object combining `RhiVertexLayoutDesc`, topology, rasterizer cull/fill mode, depth-test/write state (`depth_compare_op`), and blend state.

---

## 3. 64-Bit Render Sort Key (`src/renderer/core/render_queue.h`)

Every draw packet produces a deterministic `uint64_t` sort key sorted via linear radix/quicksort in `FrameArena` to minimize GPU state switches while preserving exact transparency and layer ordering:

| Bits | Field | Purpose in 2D Mode | Purpose in 3D Mode |
| :--- | :--- | :--- | :--- |
| `63..56` | `RenderLayerId` | Background, World, Foreground, Screen UI | Skybox, Opaque World, Transparent, HUD UI |
| `55..54` | `TranslucencyOrder` | Opaque (`0`) vs Alpha-Blended (`1`) | Opaque Front-to-Back vs Blended Back-to-Front |
| `53..38` | `DepthOrPipeline` | Quantized `Z` layer / Y-sort order (blended) | Pipeline ID (opaque) or Back-to-Front Depth (blended) |
| `37..16` | `MaterialOrAtlasId` | Groups identical sprite atlas textures into 1 draw call | Groups identical 3D material/texture bindings |
| `15..0` | `SequenceTieBreak` | Deterministic spawn/submission tie-breaker | Submesh / instance stability tie-breaker |

---

## 4. Phase-1 2D Render Passes (`src/renderer/passes_2d/`)

1. **`SpriteBatchPass` (`sprite_batch_pass.h` / `.c`)**:
   - Extracts visible entities holding `(Transform3DComponent, Sprite2DComponent)` whose `AABB3` intersects `CameraFrameUniforms.world_frustum`.
   - Transforms quad corners (or uploads per-instance `SpriteInstanceGpuData`) into a persistent ring of dynamic `RhiBufferHandle` frames, batching consecutive sprites sharing the same `MaterialOrAtlasId` into a single `rhi_cmd_draw_indexed` call!
2. **`TilemapPass` (`tilemap_pass.h` / `.c`)**:
   - Divides large 2D tilemaps into configurable spatial chunks (`chunk_width_tiles` x `chunk_height_tiles` from config), frustum-culling offscreen chunks in `O(visible_chunks)` and sampling from `2D Texture Array` or padded atlas slices to eliminate UV seam bleeding.
3. **`UiCanvasPass` (`ui/ui_render_pass.h` / `.c`)**:
   - Renders resolution-independent anchored UI panels, 9-slice borders, and UTF-8 shaped SDF/bitmap font glyphs using a dedicated screen-space orthographic `Mat4` projection—remaining 100% unchanged when the underlying game world switches from 2D to 3D!
4. **`Debug2DPass` (`debug_2d_pass.h` / `.c`)**:
   - Batches wireframe collider outlines, velocity vectors, `AABB3` boxes, and raycast hits (toggled via config/input action).

---

## 5. Zero-Friction 3D Pass Plug-In Seam (`src/renderer/passes_3d/`)

Because `RenderGraph` executes an ordered array of `RenderPassVTable` nodes (`prepare`, `execute`, `resize_attachments`), adding 3D rendering in Phase 8 requires **zero changes** to `RhiDevice`, `CameraSystem`, `RenderQueue`, `SpriteBatchPass`, or `UiCanvasPass`:

- Register `ShadowDepthPass` -> `StaticMeshOpaquePass` (depth-test `LESS_EQUAL`, depth-write `true`, `Vertex3D` layout: `pos_vec3`, `normal_vec3`, `tangent_vec4`, `uv_vec2`) -> `Transparent3DPass` -> existing `SpriteBatchPass` (for world billboards!) -> existing `UiCanvasPass`!
