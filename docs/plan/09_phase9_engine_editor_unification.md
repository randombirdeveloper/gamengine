# Phase 9 Tasklist: Engine and Editor Unification (One Runtime, One Scene, One Renderer)

## Phase 9 Objective

Make the WPF Editor (`editor/`) a thin front end over the real C17 engine (`engine.dll`). The editor must not own a second scene model, a second renderer, or a second game simulation. Scene Tab, Game Tab, Inspector, Hierarchy, Undo/Redo, Play mode, and the standalone build must all run on the same engine code, so what the editor shows is by construction what the shipped game does.

---

## 1. Diagnosis: Why Engine and Editor Are Not Connected

| # | Finding | Evidence |
| :--- | :--- | :--- |
| D1 | The editor never loads the engine. | `GameEngine.Editor.csproj` has no native reference. The only `DllImport` in `editor/` targets `user32.dll` (`NativeViewportService`). Nothing calls `engine.dll`. |
| D2 | `engine.dll` exists but has no consumer. | `cmake/engine_dll_targets.cmake` exports `engine_app_*` and `game_module_*`. No C# or C caller outside tests. `game_module_register` is called only inside `game_module.c`. |
| D3 | "Run" only spawns a separate OS process. | `EngineRunner.StartGame` starts `engine_app.exe --scene <path>` in its own window. There is no handle, no frame, no state exchange. |
| D4 | "Live Sync" talks to nobody. | `LiveSyncService` is a Named Pipe server (`GameEngineLiveSync`). Grep over `src/` finds no pipe client. Packets are dropped. |
| D5 | Window embedding is dead code. | `NativeViewportService.EmbedWindow` has zero callers and the engine never exposes a child HWND. |
| D6 | The editor owns a parallel scene model. | `editor/Models/*.cs` (Entity, Scene, 14+ components) and `SceneSerializer` JSON DTOs duplicate `EcsWorld`, `ComponentDescriptor`, `scene_serializer`, and `docs/schemas/03`. |
| D7 | The editor owns a parallel renderer. | `ViewportRenderer`, `Mesh3DRenderer`, `GizmoRenderer`, `TilemapRenderer`, `CameraPreviewRenderer`, `ViewportPostProcess`, `ParticleRenderer` draw with WPF primitives instead of engine passes. |
| D8 | The editor owns a parallel game. | `GameSimulationRunner`, `GameSimulationRenderer`, `GameSimulationHudRenderer`, `DungeonSimulationHandler`, `DungeonLevelBuilder` re-implement `src/game/*`. Parity is imitation, not identity. This is why the preview feels foreign. |
| D9 | The engine's running game ignores the engine's own architecture. | `src/game/*` includes zero `ecs/`, `scene/`, `renderer/`, `physics/`, or `assets/` headers. `EngineApp` hard-codes `DungeonGame` and presents a software pixel buffer. ECS, Scene, RHI, and Physics are exercised only by tests. |
| D10 | Scene loading is a substring guesser. | `dungeon_scene_bridge.c` scans for keys (`Name`, `Tag`, `PosX`, ...) and infers roles from names (`Hero`, `Wall`, `Chest`, `Enemy_`). Components, scripts, tilemaps, and the Mario scene are silently ignored. |
| D11 | Two editors exist natively. | `src/editor/*` (34 modules, `engine_editor.exe`, `EditorOverlay`, `--editor`) duplicates the WPF editor. Neither reuses the other. Only a subset of `src/editor` is genuine headless editor logic. |
| D12 | Three scene formats and duplicate scene files. | C# JSON DTO, engine `scene_serializer`, and the bridge's ad-hoc scan. `data/scenes/` holds byte-identical copies (`main`, `dungeon_crawl`, `editor_autosave`, 26119 bytes each). |
| D13 | Build and project paths are not shared. | `BuildService` only runs `ninja engine_app` and copies the exe. `engine.dll` is not part of the editor build. Standalone launch passes `@scenes://` with `cwd=workspaceRoot`, and `game_project/data` is a separate tree. |
| D14 | Project memory overstates reality. | `PROJECT_MEMORY.md` claims "Real-Time Live IPC Sync" and "100% pixel-perfect parity". Both are false under D4 and D8. |

Root cause: the editor was grown as a self-contained C# application and the engine as a self-contained C application, joined only by a process launch and a text file. No ABI, no shared state, and no shared renderer were ever defined between them.

---

## 2. Target Architecture

```mermaid
flowchart TD
    UI["WPF Views: Hierarchy, Inspector, Console, Assets, Viewport control"]
    HOSTCS["EngineHost (C#): SafeHandle, LibraryImport, blittable structs"]
    ABI["engine_host C ABI (src/host)"]
    ECORE["Editor core (src/editor headless): history, camera, picker, gizmo, grid"]
    SCENE["EcsWorld + SceneManager + scene_serializer"]
    RUNTIME["GameModule runtime: Generic2D, Dungeon"]
    RENDER["Renderer passes over RhiDevice (software offscreen backend)"]
    PHYS["Physics2D/3D + gameplay + audio"]
    VFS["VFS mounts + config + i18n"]
    UI --> HOSTCS --> ABI
    ABI --> ECORE --> SCENE
    ABI --> RUNTIME --> SCENE
    RUNTIME --> PHYS
    ABI --> RENDER
    SCENE --> RENDER
    SCENE --> VFS
    STANDALONE["engine_app.exe (standalone)"] --> RUNTIME
    STANDALONE --> RENDER
```

### Binding Design Decisions

1. **In-process hosting**: the editor loads `engine.dll` in-process. Out-of-process pipes are rejected because they would recreate D3/D4.
2. **Single owner of state**: the engine's `EcsWorld` is the only scene state. C# holds handles (`Handle` 64-bit) and cached read-only projections, never authoritative data.
3. **Reflection-driven editing**: components register `ComponentReflectionDesc` (name, fields, types, ranges, enum options, `LOCALE_KEY_*`). The Inspector is generated from the catalog returned over the ABI. Adding an engine component never needs C# changes.
4. **Commands in C**: every mutation goes through `SceneCommands` plus `EditorHistory`. Undo/Redo lives in C.
5. **Frames come from the engine**: viewports are engine-rendered pixel buffers (BGRA) blitted into a `WriteableBitmap`. Scene view, Game view, and Camera PIP are three host views.
6. **Offscreen renderer**: a `SoftwareRhiBackend` implements the existing `RhiDevice` VTable (Liskov-compatible with SDL_GPU and Mock). A GPU render-target backend can replace it later with no ABI change.
7. **One scene format**: `docs/schemas/03_asset_manifest_and_scene_format.md` is canonical, read and written only by `scene_serializer`. The C# JSON DTOs are deleted.
8. **Games are modules**: `EngineApp` selects a `GameModule` from the project manifest. Dungeon becomes one module. A generic 2D module plays any ECS scene (including Mario).
9. **Threading**: the engine is ticked on the UI thread (`CompositionTarget.Rendering`, 60 Hz fixed-step accumulator). No cross-thread engine calls, so no locks.
10. **Fail loudly**: if `engine.dll` is missing or the ABI version mismatches, the editor shows an error dialog and does not start. No placeholder or fallback path exists.
11. **ABI hygiene**: opaque `EngineHost *`, blittable POD structs, UTF-8 `const char *` with explicit lengths, `EngineResult` return codes, one `host_abi_version()` handshake, log delivered through a single registered callback. No SDL3 types cross the ABI (RULE-05).

---

## 3. Milestones

| Milestone | Tasks | User-visible outcome |
| :--- | :--- | :--- |
| **M1 Connected** | P9-T01..T04 | Editor starts only with a live engine. Console shows engine log lines and ABI version. |
| **M2 One Scene** | P9-T05..T08 | Hierarchy and Inspector read and write the engine's ECS. Undo/Redo and save/load are engine-side. |
| **M3 One Renderer** | P9-T09..T11 | Scene and Game tabs show engine-rendered frames, gizmos, picking, and PIP. |
| **M4 One Game** | P9-T12..T15 | Play/Pause/Step/Stop run engine code. Dungeon and Mario scenes both play. C# simulation is deleted. |
| **M5 One Pipeline** | P9-T16..T21 | Standalone, build, and editor share project paths and modules. Native overlay editor removed. Docs and memory corrected. |

---

## Track A: Native Bridge Foundation (Owner: `ROLE-CORE`)

- [x] **`P9-T01` Build integration: editor builds and ships the engine**
  - **Deliverables**:
    - `GameEngine.Editor.csproj` pre-build target that runs `ninja -C build/ninja-debug engine` and copies `engine.dll` plus `SDL3.dll` next to `GameEngine.Editor.exe`.
    - `cmake/engine_dll_targets.cmake`: static `libgcc` and `winpthread` linking so the DLL loads without MinGW on `PATH`.
    - `scripts/build_all.ps1` (engine, tests, editor, in order).
  - **Dependencies**: none.
  - **Exit**: a clean checkout builds editor and engine with one command. `DumpBin` shows no MinGW runtime dependency.

- [x] **`P9-T02` `src/host` core ABI: lifecycle, tick, log, version**
  - **Deliverables**: `src/host/host_defs.h`, `engine_host.h/.c`, `host_log.h/.c`.
  - **Surface**: `host_abi_version`, `host_create(config, out_host)`, `host_destroy`, `host_tick(delta)`, `host_set_log_callback`, `host_last_error`.
  - **Dependencies**: `P9-T01`.
  - **Mandatory Tests**: `tests/host/test_engine_host.c`, `test_host_log.c` (Mock platform, `TrackingAllocator` zero-leak, `FailingAllocator` OOM sweep on `host_create`).

- [x] **`P9-T03` C# `EngineHost` interop layer**
  - **Deliverables**: `editor/Interop/EngineHost.cs`, `NativeMethods.cs` (`LibraryImport`), `HostStructs.cs`, `EngineHostException.cs`.
  - **Scope**: `SafeHandle` ownership, UTF-8 marshalling helpers, `EngineResult` to exception mapping, ABI version check.
  - **Dependencies**: `P9-T02`.
  - **Mandatory Tests**: new `editor.tests/` project loading the real `engine.dll`: create, tick, destroy, double-destroy safe, wrong-version rejected.

- [x] **`P9-T04` Hard startup gate and log bridge**
  - **Deliverables**: `App.xaml.cs` startup creates the host before any window. Failure shows `StudioDialog` (text via host `i18n`) and exits. Engine log callback feeds `ConsoleView`.
  - **Dependencies**: `P9-T03`.
  - **Exit**: deleting `engine.dll` produces a clear error, not a half-working editor.

---

## Track B: Single Scene Truth (Owner: `ROLE-WORLD`)

- [ ] **`P9-T05` Canonical scene format in `scene_serializer`**
  - **Deliverables**: JSON text reader/writer in `src/scene` (split into `scene_json_reader.c/.h`, `scene_json_writer.c/.h`, shared `scene_json_defs.h`), aligned to `docs/schemas/03`.
  - **Scope**: stable component names, entity ids, parent links, unknown-component preservation (round-trip never drops data). Migration tool converts existing `main.scene` and `dungeon_crawl.scene`.
  - **Dependencies**: none.
  - **Mandatory Tests**: golden files, round-trip equality, malformed input, OOM sweep.

- [x] **`P9-T06` `host_scene` and `host_entity`**
  - **Deliverables**: `src/host/host_scene.h/.c` (new, load, save, snapshot, restore through VFS URIs), `host_entity.h/.c` (create, destroy, rename, reparent, duplicate, transform get/set, add/remove component), `host_history.h/.c` (undo, redo, can_undo, history list) over `SceneCommands` and `EditorHistory`.
  - **Dependencies**: `P9-T02`, `P9-T05`.
  - **Mandatory Tests**: undo/redo parity, handle staleness (generation mismatch rejected), leak audit.

- [x] **`P9-T07` `host_reflect`: component catalog and field access**
  - **Deliverables**: `src/host/host_reflect.h/.c`, `host_field_defs.h`. Registers every editor-visible component (Transform, Sprite, Collider2D/3D, RigidBody, Light, Camera, AudioSource, Script, Particle, Tilemap, plus game components) with `ComponentReflectionDesc`.
  - **Surface**: `host_component_count`, `host_component_desc`, `host_field_get`, `host_field_set` (typed, range-clamped, undoable), `host_change_poll` (dirty entity ids per tick, replaces LiveSync).
  - **Dependencies**: `P9-T06`.
  - **Mandatory Tests**: every registered field round-trips, out-of-range clamps, unknown id returns `ENGINE_RESULT_ERR_NOT_FOUND`.

- [x] **`P9-T08` Rebind Hierarchy, Inspector, MCP, Prefabs, Templates to the host**
  - **Deliverables**: `EntityViewModel` (handle plus projection refreshed from `host_change_poll`), generated Inspector from the catalog, MCP executors calling the host ABI, prefab and template creation as engine-side scene fragments.
  - **Delete**: `Models/Component.cs`, `AdditionalComponents.cs`, `DungeonComponents.cs`, `GameplayComponents.cs`, `Scene.cs`, `Entity.cs` (data parts), `SceneSerializer.cs`, `SceneOperationService.cs`, `HistoryService.cs`, `EditorCommands.cs`, `SelectionService.cs`, `ComponentEditorBuilder.cs`, `AdvancedComponentBuilder.cs`, `LiveSyncService.cs`.
  - **Dependencies**: `P9-T03`, `P9-T07`.
  - **Exit**: grep shows no C# class that stores authoritative transform or component data.

---

## Track C: One Renderer (Owner: `ROLE-RENDER`)

- [ ] **`P9-T09` Offscreen `SoftwareRhiBackend`**
  - **Deliverables**: `src/renderer/backend_software/` (`software_rhi_backend.h/.c`, `software_raster.h/.c`, `software_rhi_defs.h`). Implements the full `RhiDevice` VTable used by `SpriteBatchPass`, `TilemapPass`, `Debug2DPass`, `Debug3DPass`, and `UiRenderPass`, writing into a caller-owned BGRA buffer.
  - **Scope**: clear, textured and flat quads, lines, triangles (3D debug), scissor, alpha blend. Dungeon pixel-art renderer is ported onto passes as part of `P9-T14`.
  - **Dependencies**: Phase 5 and Phase 6 modules.
  - **Mandatory Tests**: `tests/renderer/backend_software/*` with golden pixel hashes (deterministic), VTable conformance suite shared with `MockRhi` and `SdlGpu` (Liskov).

- [x] **`P9-T10` `host_viewport`: Scene, Game, PIP views**
  - **Deliverables**: `src/host/host_viewport.h/.c`, `host_viewport_input.h/.c`, `host_overlay.h/.c`.
  - **Surface**: `host_view_create(kind, w, h)`, `host_view_resize`, `host_view_render(out HostFrame)`, `host_view_input(event)`, `host_pick(view, x, y)`, `host_set_tool`, `host_set_projection`.
  - **Reuses**: `EditorCamera`, `EditorCameraController`, `EditorPicker`, `EditorGizmo`, `EditorGrid`, `EditorPhysicsDebug`, `EditorTilePainter`, `EditorCameraPreview`.
  - **Dependencies**: `P9-T06`, `P9-T09`.
  - **Mandatory Tests**: pick-then-select, gizmo drag changes transform and is undoable, resize reallocation leak audit.

- [x] **`P9-T11` `EngineViewportControl` replaces WPF drawing**
  - **Deliverables**: `editor/Views/EngineViewportControl.cs` (`WriteableBitmap`, per-frame `host_view_render`, mouse and key events forwarded as normalized `HostInputEvent`). Context menu and drag-and-drop spawning call `host_entity`.
  - **Delete**: `ViewportRenderer`, `Mesh3DRenderer`, `GizmoRenderer`, `TilemapRenderer`, `CameraPreviewRenderer`, `ViewportPostProcess`, `ParticleRenderer`, `NavMeshRenderer`, `ViewportPicker`, and the drawing half of `ViewportView.xaml.cs`.
  - **Dependencies**: `P9-T10`, `P9-T08`.
  - **Exit**: no `Canvas`, `DrawingContext`, or `Shape` rendering of scene content remains in `editor/Views`.

---

## Track D: One Game Runtime (Owner: `ROLE-GAMEPLAY`)

- [x] **`P9-T12` `host_play`: Play, Pause, Step, Stop**
  - **Deliverables**: `src/host/host_play.h/.c`. Play snapshots the scene through `scene_serializer`; Stop restores it. Fixed 60 Hz `TimeAccumulator`; Step runs exactly one tick. Input comes from `HostInputEvent` through `MockPlatformBackend` event injection into `InputManager`.
  - **Dependencies**: `P9-T06`, `P9-T10`.
  - **Mandatory Tests**: play-stop restores a byte-identical scene, deterministic step count, replay of recorded input gives identical frame hashes (`ReplayRecorder`).

- [ ] **`P9-T13` Generic 2D runtime `GameModule`**
  - **Deliverables**: `src/gameplay/generic2d_module.h/.c` plus supporting systems. ECS transforms, `physics_ecs_bridge_step_2d`, `CharacterController`, sprite and tilemap extraction, camera follow, collision triggers.
  - **Scope**: any scene using standard components plays without game-specific code. The Mario template becomes playable here.
  - **Dependencies**: `P9-T12`, `P9-T09`.
  - **Mandatory Tests**: headless run of `mario_platformer.scene` for N ticks ends with deterministic player position and coin count.

- [ ] **`P9-T14` Dungeon becomes a `GameModule` on ECS components**
  - **Deliverables**: `src/game/dungeon_module.h/.c` registered through `game_module_register`. Dungeon concepts (player, enemy, chest, wall, portal, pickup, torch) become reflected ECS components. Procedural floors generate entities, so generated levels are editable scenes. `EngineApp` chooses the module from the project manifest instead of hard-coding `DungeonGame`.
  - **Delete**: `dungeon_scene_bridge.c/.h/_defs.h` and its tests (name-guessing parser).
  - **Dependencies**: `P9-T13`, `P9-T07`.
  - **Mandatory Tests**: load `dungeon_crawl.scene`, simulate N ticks, compare against pre-migration golden state; every entity in the scene is honored (none silently dropped).

- [ ] **`P9-T15` Remove the C# game simulation and move generators engine-side**
  - **Deliverables**: Mario and Dungeon level generators implemented in C as scene generators behind `host_scene_generate(kind, seed)`. MCP `scene_generate_*` tools call it.
  - **Delete**: `GameSimulationRunner`, `GameSimulationRenderer`, `GameSimulationHudRenderer`, `GameSimulationModels`, `DungeonSimulationHandler`, `DungeonLevelBuilder`, `MarioPlatformerBuilder`, `SceneTemplateService` data builders.
  - **Dependencies**: `P9-T14`.
  - **Exit**: Game tab frames come exclusively from `host_view_render` in play mode.

---

## Track E: One Pipeline (Owner: `ROLE-TOOLS`)

- [ ] **`P9-T16` Project-rooted VFS and standalone launch**
  - [x] **`P9-T16a` Rooted runtime launch**: `engine_app --project <root> [--scene <uri>]` re-roots project VFS mounts; `EngineRunner` always passes the selected workspace root; CLI and mount regression tests cover the contract.
  - [ ] **`P9-T16b` Legacy cleanup**: duplicate scene copies, `NativeViewportService` and dead named-pipe code are removed after their remaining callers are migrated.
  - **Deliverables**: `engine_app --project <root> [--scene <uri>]` re-roots `@scenes`, `@assets`, `@config`, `@user` mounts at the project folder. `EngineRunner` uses it. Duplicate scene copies removed from `data/scenes/`. `NativeViewportService` and the dead named-pipe code are deleted.
  - **Dependencies**: `P9-T16a`: none. `P9-T16b`: `P9-T05`.
  - **Mandatory Tests**: CLI parsing in `test_engine_run_options`; rooted disk plus headless overlay behavior in `test_engine_bootstrap_mounts`.

- [ ] **`P9-T17` Build and export reuse the same runtime**
  - **Deliverables**: `BuildService` packages `engine_app.exe`, `engine.dll`, `SDL3.dll`, the project game module, and a cooked `.pak` from the same scene files the editor edits. No separate scene synchronisation step (`main.scene` and `editor_autosave.scene` copies disappear).
  - **Dependencies**: `P9-T16`, `P9-T14`.

- [x] **`P9-T18` Documentation and memory correction**
  - **Deliverables**: new `docs/architecture/10_editor_engine_host_abi.md`; update `PROJECT_MEMORY.md` (remove false claims, add `src/host` domain, new metrics); add Phase 9 row to `docs/plan/00_master_roadmap_and_roles.md`.
  - **Dependencies**: all.

---

## Track F: Native Editor Consolidation (Owner: `ROLE-TOOLS`)

- [ ] **`P9-T19` Split `src/editor` into headless core and removed overlay UI**
  - **Keep (headless, exposed through host)**: `editor_context`, `editor_history`, `editor_camera`, `editor_camera_controller`, `editor_gizmo`, `editor_picker`, `editor_grid`, `editor_drag_drop`, `editor_sim_controller`, `editor_physics_debug`, `editor_tile_painter`, `editor_camera_preview`, `editor_build`.
  - **Remove**: `editor_app`, `editor_main`, `editor_overlay`, `editor_view`, `editor_font`, `editor_panels_draw`, `editor_menu_bar`, `editor_project_dialog`, `editor_theme`, `editor_layout_presets`, `editor_asset_browser`, `editor_context_menu`, `editor_attribute_editor`, `editor_component_modal`, `editor_profiler_hud`, `editor_item_palette`, `editor_dockspace`, `editor_panel_*`, the `--editor` flag, and the `engine_editor.exe` target, with their mirrored tests.
  - **Dependencies**: `P9-T11`.
  - **Exit**: one editor UI exists (WPF). `engine_app` has no editor overlay.

---

## Track G: Verification and Gates (Owner: `ROLE-QA`)

- [ ] **`P9-T20` End-to-end parity tests**
  - **Deliverables**: `engine_app --headless --dump-frame <n> <path>` writes the frame hash. Test harness loads the same scene in the host (Game view, N ticks) and in standalone and asserts equal hashes. C# integration tests drive create entity, set transform, undo, save, load, play, stop through the real `engine.dll`.
  - **Dependencies**: `P9-T15`, `P9-T16`.
  - **Exit**: parity is a failing test, not a claim.

- [x] **`P9-T21` Compliance extension and sanitizer pass**
  - **Deliverables**: `verify_compliance.ps1` also checks `editor/` for the 300-line cap and zero comments. Editor user-facing strings resolve through host `i18n` (`LOCALE_KEY_*`). Full `ninja-asan-ubsan` test run, plus a native-call stress run (10k host create/destroy cycles) reports zero leaked bytes.
  - **Dependencies**: all.

---

## Dependency Graph

```mermaid
flowchart LR
    T01 --> T02 --> T03 --> T04
    T05 --> T06
    T02 --> T06 --> T07 --> T08
    T03 --> T08
    T09 --> T10
    T06 --> T10 --> T11
    T08 --> T11
    T06 --> T12
    T10 --> T12 --> T13 --> T14 --> T15
    T09 --> T13
    T07 --> T14
    T05 --> T16 --> T17
    T14 --> T17
    T11 --> T19
    T15 --> T20
    T16 --> T20
    T20 --> T21
    T19 --> T21
    T17 --> T18
```

---

## Definition of Done for Phase 9

1. Deleting `engine.dll` makes the editor refuse to start; no placeholder path remains.
2. Grep of `editor/` finds no authoritative scene data classes, no scene-content drawing code, and no game-simulation code.
3. Moving an entity in the Scene tab, editing a value in the Inspector, and pressing Play all execute engine functions. Undo/Redo is engine-side.
4. Game tab frame hash equals standalone `engine_app` frame hash for the same scene and tick count (`P9-T20`).
5. Both `dungeon_crawl.scene` and `mario_platformer.scene` play in the editor and standalone.
6. Every new C module is under 300 lines with a 1:1 test, zero comments, zero magic literals, allocator-injected, SDL3-free (outside backends).
7. `ninja` build: 0 warnings; `ctest`: 100 percent pass, 0 leaked bytes, ASan and UBSan clean; `verify_compliance.ps1`: 0 violations.

---

## Risks and Mitigations

| Risk | Mitigation |
| :--- | :--- |
| Software RHI cannot match Dungeon pixel-art look | Port Dungeon draw routines onto passes with golden-hash tests before removing the old path (`P9-T14` gates deletion). |
| WPF blit cost at high resolution | Dirty-rect and resolution scale factor from `@config`; `WriteableBitmap` back-buffer pointer written directly. |
| Large C# deletions break MCP tools | `P9-T08` rebinds MCP first; deletion happens only when MCP tests pass against the host. |
| MinGW DLL loading from .NET | Static runtime linking in `P9-T01`, verified by a loader smoke test in `P9-T03`. |
| Plan size | Milestones M1 to M3 deliver a connected editor on their own. M4 and M5 can ship incrementally. |
