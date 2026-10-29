# Phase 5 Tasklist: Render Hardware Interface (`RhiDevice`), `SDL_GPU` & Unified Render Core

## Phase 5 Objective

Implement the dimension-agnostic GPU rendering backbone: `RhiDevice` VTable abstraction, headless command-recording `MockRhiBackend`, production SDL3 `SDL_GPUDevice` backend, shader/texture asset loaders, unified Orthographic + Perspective `CameraSystem`, 64-bit `RenderQueue`, and modular `RenderGraph` pass scheduler.

---

## Track A — Responsibility: `ROLE-RENDER` (RHI, `SDL_GPU`, Camera & Render Core Engineer)

- [x] **`P5-T01` — `RhiDevice` VTable, Resource Handles & Declarative Pipeline Descriptors**
  - **Deliverables**:
    - `src/renderer/rhi/rhi_defs.h`
    - `src/renderer/rhi/rhi_types.h` & `.c`
    - `src/renderer/rhi/rhi_cmd_list.h` & `.c`
    - `src/renderer/rhi/rhi_device.h` & `.c`
  - **Dependencies**: `P1-T09`, `P3-T02`.
  - **Responsibility Scope**: Define backend-neutral GPU descriptors (`RhiBufferDesc`, `RhiTextureDesc` supporting `2D`, `2D_ARRAY`, `CUBE`, and `DEPTH_STENCIL`, `RhiSamplerDesc`, `RhiShaderDesc`, `RhiVertexLayoutDesc`, `RhiGraphicsPipelineDesc`, `RhiRenderPassDesc`) and typed generation handles. Zero `<SDL3/...>` includes!
  - **Mandatory Tests**: `tests/renderer/rhi/test_rhi_types.h` & `.c`.

- [x] **`P5-T02` — Headless Command-Recording `MockRhiBackend`**
  - **Deliverables**:
    - `src/renderer/backend_mock_rhi/mock_rhi_defs.h`
    - `src/renderer/backend_mock_rhi/mock_rhi_recorder.h` & `.c`
    - `src/renderer/backend_mock_rhi/mock_rhi_device.h` & `.c`
  - **Dependencies**: `P5-T01`.
  - **Responsibility Scope**: Implement `RhiDeviceVTable` purely in memory (`TrackingAllocator`-backed), recording every resource creation/destruction, render pass clear color/depth, pipeline bind, uniform upload, and indexed draw call for exact unit-test assertions, plus configurable device-failure injection.
  - **Mandatory Tests**: `tests/renderer/backend_mock_rhi/test_mock_rhi_device.h` & `.c` (resource leak detection if a texture/buffer handle is left undestroyed at shutdown!).

- [x] **`P5-T03` — Production SDL3 `SDL_GPUDevice` Backend (`backend_sdl_gpu`)**
  - **Deliverables**:
    - `src/renderer/backend_sdl_gpu/sdl_gpu_defs.h`
    - `src/renderer/backend_sdl_gpu/sdl_gpu_resources.h` & `.c`
    - `src/renderer/backend_sdl_gpu/sdl_gpu_pipeline.h` & `.c`
    - `src/renderer/backend_sdl_gpu/sdl_gpu_swapchain.h` & `.c`
    - `src/renderer/backend_sdl_gpu/sdl_gpu_device.h` & `.c`
  - **Dependencies**: `P1-T03`, `P3-T03`, `P5-T01`.
  - **Responsibility Scope**: Wrap `SDL_CreateGPUDevice`, swapchain resize & present modes (`VSYNC`, `IMMEDIATE`, `MAILBOX` from `@config://renderer.cfg`), transfer-buffer staging uploads, depth-stencil target resizing, and command buffer submission strictly behind `RhiDeviceVTable`.
  - **Mandatory Tests**: `tests/renderer/backend_sdl_gpu/test_sdl_gpu_format_mapping.h` & `.c` (descriptor translation unit tests runnable headlessly).

- [x] **`P5-T04` — Unified Orthographic & Perspective `CameraSystem` + Screen-to-World `Ray3`**
  - **Deliverables**:
    - `src/renderer/core/camera_defs.h`
    - `src/renderer/core/camera_system.h` & `.c`
  - **Dependencies**: `P4-T02`, `P4-T03`.
  - **Responsibility Scope**: Build `CameraFrameUniforms` (`view`, `projection`, `view_projection`, `inverse_view_projection`, `Frustum`) from `(Transform3DComponent, CameraComponent)` for both `CAMERA_PROJECTION_ORTHOGRAPHIC` (2D pixel-perfect / fixed-vertical-units / zoom) and `CAMERA_PROJECTION_PERSPECTIVE` (3D FOV), plus unified `camera_unproject_screen_to_ray3`.
  - **Mandatory Tests**: `tests/renderer/core/test_camera_system.h` & `.c` (verifying 2D ortho picking on `Z` layers AND 3D perspective ray divergence).

- [x] **`P5-T05` — Material State Cache, 64-Bit `RenderQueue` & Modular `RenderGraph`**
  - **Deliverables**:
    - `src/renderer/core/material_cache.h` & `.c`
    - `src/renderer/core/render_queue.h` & `.c`
    - `src/renderer/core/render_graph.h` & `.c`
  - **Dependencies**: `P5-T02`, `P5-T04`.
  - **Responsibility Scope**: Deduplicate pipeline/sampler/shader state combinations; sort 64-bit draw keys (`Layer | Translucency | Depth/Pipeline | Material | TieBreak`) inside `FrameArena`; execute registered `RenderPassVTable` nodes (`2D` passes now, `3D` passes later) in deterministic topological order.
  - **Mandatory Tests**: `tests/renderer/core/test_material_cache.c`, `test_render_queue.c`, `test_render_graph.c` (with `.h` pairs).

---

## Track B — Responsibility: `ROLE-WORLD` (GPU Asset Loaders Integration)

- [x] **`P5-T06` — Texture, Multi-Backend Shader & Font Atlas Asset Loaders**
  - **Deliverables**:
    - `src/assets/loader_texture.h` & `.c`
    - `src/assets/loader_shader.h` & `.c`
    - `src/assets/loader_font_atlas.h` & `.c`
  - **Dependencies**: `P4-T06`, `P5-T02`.
  - **Responsibility Scope**: Register `AssetLoaderVTable` plugins uploading decoded RGBA/compressed textures and platform-matched `SPIR-V`/`DXIL`/`MSL` shader blobs from VFS `@assets://` and `@shaders://` manifests into `RhiDevice` handles, including Unicode glyph metrics for `i18n` text rendering.
  - **Mandatory Tests**: `tests/assets/test_loader_texture.c`, `test_loader_shader.c`, `test_loader_font_atlas.c` (with `.h` pairs using `MockRhiBackend`).

---

## Track C — Responsibility: `ROLE-QA` (Headless RHI Pipeline Verification)

- [ ] **`P5-T07` — Headless `RenderGraph` + `CameraSystem` + `AssetRegistry` Integration Suite**
  - **Deliverables**: `tests/integration/test_headless_rhi_render_graph.h` & `.c`.
  - **Dependencies**: `P5-T05`, `P5-T06`.
  - **Responsibility Scope**: Execute multi-frame headless render passes over `MockRhiBackend`, verify sort-key batching stability, verify camera frustum culling drops out-of-frustum `AABB3` items, test hot-reload of a shader asset, and confirm `0` leaked CPU bytes and `0` leaked GPU handles.
