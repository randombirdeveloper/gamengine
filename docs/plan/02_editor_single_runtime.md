# Editor Single Runtime

## 1. Overview and Scope

Phase B establishes the WPF desktop editor as the single official authoring interface. The C# layer is strictly restricted to UI presentation and safe interop over the C Host ABI.

## 2. Host ABI v2 Specification

The public Host ABI replaces direct pointer exposure of EcsWorld, SceneManager, or EditorHistory with generation-checked 64-bit handles.

Public functions:
- `host_create`, `host_project_open`, `host_project_close`
- `host_tick`
- `host_scene_load`, `host_scene_save`, `host_scene_validate`
- `host_entity_create`, `host_entity_destroy`, `host_entity_duplicate`, `host_entity_reparent`
- `host_component_add`, `host_component_remove`
- `host_field_get`, `host_field_set`
- `host_history_undo`, `host_history_redo`
- `host_play_start`, `host_play_pause`, `host_play_step`, `host_play_stop`
- `host_view_create`, `host_view_resize`, `host_view_render`, `host_view_destroy`
- `host_pick`
- `host_input_submit`
- `host_change_poll`
- `host_last_error`
- `host_metrics_read`

Rules:
- All cross-boundary entity and resource references use 64-bit generational handles.
- String inputs require pointer plus explicit UTF-8 byte length.
- Internal engine pointers remain strictly opaque.

## 3. Single Scene and Undo Authority

- The scene hierarchy in the editor tree derives directly from engine ECS snapshots.
- Inspector panels generate controls dynamically from reflection descriptors.
- Modifications dispatch discrete SceneCommands into engine history.
- Undo and redo buffers reside entirely within the engine runtime.
- Entering Play mode captures a memory snapshot of the active edit scene.
- Exiting Play mode restores the edit scene to an exact byte-equivalent state.
- MCP scene tools invoke identical Host ABI endpoints.
- C# maintains zero authoritative transform or component state.

## 4. Offscreen Viewport and Single Renderer

Viewport rendering pipeline:
1. WPF user interaction dispatches HostInputEvent.
2. Host ABI passes events to engine input context.
3. Scene or editor camera controller updates perspective.
4. RenderGraph executes offscreen pass into backbuffer target.
5. HostFrame metadata and BGRA pixels transfer to WPF WriteableBitmap.

Supported offscreen operations:
- Target color and depth clear.
- Flat and textured triangle rasterization.
- Screen space lines and wireframe grids.
- Scissor rectangles and alpha blending.
- 2D sprite, tilemap, UI, and debug passes.
- 3D static mesh and transform gizmo rendering.
- Fast BGRA memory readback.

Rules:
- Scene View, Game View, and Camera Preview share the identical RenderGraph.
- Canvas-based WPF rendering implementations are eliminated.

## 5. Elimination of Duplicate Systems

Systems targeted for removal after parity verification:
- C# game simulation loops.
- C# Dungeon and FPS behavior duplicates.
- C# software scene renderers.
- Unused named-pipe IPC sync channels.
- In-engine native overlay editor UI.
- Legacy `engine_editor.exe` binary.
- Redundant C# scene serializers and history stacks.

Preserved headless engine modules:
- EditorCamera and viewport controllers.
- Gizmo math and raycast picking.
- Grid generators and tilemap painting logic.
- Physics debug wireframe extractors.
- Build orchestration pipelines.

## 6. Acceptance Criteria

- Editor fails gracefully if engine native DLL is missing.
- Scene View and standalone produce identical frame hashes for matching ticks.
- Inspector property edits update engine ECS state instantaneously.
- Undo and redo operate deterministically before and after scene save.
- Play and Stop cycles leave zero lingering runtime state in edit scenes.
- Zero duplicate simulation or renderer code remains in editor codebase.
