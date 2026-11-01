# Game Engine Project Memory Bank

## 1. Executive Identity and Architecture

- **Engine Standard**: Pure ISO C17 (`-std=c17`), zero compiler warnings under `-Werror` / `/WX`, zero global mutable state, zero magic literals.
- **Platform & Media**: SDL3 (`SDL_GPU`, `SDL_Events`, `SDL_AudioStream`, `SDL_Window`), strictly encapsulated behind domain abstraction interfaces.
- **Build Executor**: Ninja exclusively, configured via CMake Ninja presets (`CMakePresets.json`).
- **Dimensional Strategy**: 2D-First launch with 100% dimension-agnostic core (`Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `RhiDevice`, `Transform3D`).
- **Subsystem Milestone**: Phases 1 through 18 complete. Full Game Engine Editor, Scripting, Project & Scene Management operational:
  - C# .NET 8 WPF Visual Studio Editor (`GameEngine.Editor`):
    - Modern Grey-White-Dark Studio Theme (Aether Engine / Unity Pro style): Monochromatic palette (#1E1E1E bg, #282828 panels, #202020 headers, #181818 borders, #2C5D88 select, #2196F3 accent), DarkTheme.xaml & SvgIcons.xaml styling all Menus, MenuItems, Popups, ContextMenus, ComboBoxes, CheckBoxes, and TextBoxes with ClearType Display typography.
    - Vector SVG Icon Library & Prefixed Inputs: 26+ resolution-independent vector path geometries (Hand, Move, Rotate, Scale, Rect, Play, Pause, Step, Build, Search, Eye, Lock, Camera, Light, Cube, Folder, File, Script, Image, Audio, Trash, Plus, Reset, Tag, ChevronDown).
    - Top Menu Bar & Segmented Toolbar: 24px header, 40px toolbar with crisp vector SVG tools (Hand Q, Move W, Rotate E, Scale R, Pivot/Global, Play/Pause/Step, Live Sync status badge, Build EXE).
    - Professional Multi-Tool Gizmo Suite & Selection (`GizmoRenderer`, `SelectionService`): Move (W) multi-axis handles, Rotate (E) circular degree ring with angle indicator, Scale (R) axial and uniform boxes, and rubberband Lasso box selection with multi-entity transform dragging.
    - In-Process C17 EngineHost ABI (`src/host`): Direct native DLL loading (`engine.dll`), zero-overhead C-ABI handshake (`HOST_ABI_VERSION = 10000u`), 1:1 bidirectional ECS scene synchronization (`HostSyncService`), unmanaged log routing, native undo/redo via `EditorHistory`, and reflection catalog.
    - Animator State Machine Graph (`AnimatorGraphView`, `AnimatorModels`): Visual state graph editor with cubic Bezier transition arrows, condition badges, parameter triggers (Speed, IsGrounded, TriggerAttack), and live preview animation transitions.
    - Sprite Sheet Slicer & Atlas Generator (`SpriteSlicerDialog`, `SpriteSlicerService`): Texture slicing with cell size/padding controls, green dashed preview canvas, and engine `.atlas` manifest generator.
    - i18n Localization Manager (`LocalizationEditorDialog`): Bilingual `en-US.loc` / `tr-TR.loc` table editor with section/key grouping, search filtering, missing translation detection, and disk serialization.
    - Multi-Bus Audio Mixer Console (`AudioMixerView`): 5-channel console (Master, BGM, SFX, Ambient, UI) with volume faders (-60dB to +6dB), Solo/Mute toggles, stereo VU meters, and 3D spatial distance rolloff curve preview.
    - 9-Tab Bottom Drawer: Project, Console, Tile Palette, Visual Script, Animator, Mixer, Timeline, Profiler, and History panels with zero-latency tab switching.
    - Animation Timeline & Dopesheet (`AnimationTimelineView`): Interactive multi-track keyframe editor (PositionX, PositionY, RotationZ), diamond key markers, scrubbing playhead, real-time property evaluation, Play/Pause/Loop controls, and keyframe insertion.
    - Particle System & VFX Simulator (`ParticleComponent`, `ParticleRenderer`): Live emitter simulation (Rate, Speed, Lifetime, Gravity, Start/End Color, Start/End Size) with viewport rendering.
    - PBR Material System (`MaterialComponent`, `AdvancedComponentBuilder`): Full material properties inspector (Albedo color/texture, Normal map, Roughness, Metallic, Emissive color/intensity, Alpha blend).
    - 2D/3D A* Pathfinding Engine (`PathfindingService`, `NavGridComponent`, `NavMeshRenderer`): 8-directional heuristic A* solver, obstacle grid cell management, and dashed waypoint route visualization.
    - Smart Auto-Tiling System (`AutoTilingService`): 8-neighbor bitmask calculation (North, NorthEast, East, SouthEast, South, SouthWest, West, NorthWest) and automatic edge/corner/center variant selection.
    - Real-Time Profiler & Telemetry Chart (`ProfilerGraphView`): Smoothed polyline graphs tracking FPS and Frame Time (ms), gauge bars for Frame Arena and OS Heap watermark, Draw Calls, and active entity counters.
    - Live C Script Hot-Reload Watcher (`ScriptHotReloadService`): Background filesystem monitoring of `@scripts://*.c` notifying the editor console and triggering live reloads without restarting the engine.
    - Integrated Tile Palette & Painter (`TilePaletteView`): Visual tile cards (Floor, Wall, Water, Lava, Platform, Trap, Coin), Paint/Erase modes, active tile tracking, and clear tilemap actions.
    - Visual Scripting Node Graph (`NodeGraphView`): Interactive DAG node canvas with styled event/action nodes (OnStart, OnUpdate, MoveEntity, PlayAudio), draggable nodes, and cubic Bezier curve connection wires.
    - Undo/Redo History Stack Viewer (`HistoryView`): Real-time visual command history list with active step highlights and interactive Undo/Redo/Clear controls.
    - Prefab System (`PrefabService`): JSON prefab serialization (`.prefab`), saving entities directly from viewport context menu, and template instantiating with undo commands.
    - Real-Time Audio Preview Widget (`AudioPlayerService`): Integrated sound preview controls (▶ Test Play / ⏹ Stop) directly inside the Inspector for AudioSourceComponent.
    - Modern Dual-Pane Project Browser: Left folder tree (#222222, 180px) with amber vector folder icons; Right asset card grid (82x86 tiles with vector category icons: scenes, textures, audio, scripts, folders, files); vector search bar, Import dialog, Explorer launcher, live search; full Windows Explorer drag-and-drop file import (DataFormats.FileDrop) with smart category routing.
    - Modern Studio Console: #202020 header with Clear button, real-time Info/Warn/Error counters, search filter, auto-scroll toggle, and monospace log cards with colored icon badges and timestamps.
    - In-Editor Executable Builder & Popup Suite (`BuildSettingsDialog`, `BuildResultDialog`, `BuildOverlay`, `BuildService`): Full-window modal build loading overlay with pulsating progress bar, real-time Ninja step streaming, automatic engine root resolution supporting subproject builds, standalone executable packaging, and custom dark-theme result popup with Explorer reveal ('Klasörde Göster') and direct game launch ('Oyunu Başlat').
    - Project Creation & Workspace Management (`NewProjectDialog`, `ProjectService`): Multi-template project generator (2D Platformer, Top-Down Dungeon, Empty Scene), automated directory tree scaffolding (`data/scenes`, `assets`, `scripts`, `configs`), `project.manifest` JSON serialization, and dynamic project opening.
    - Live Game Runner & Standalone Execution (`EngineRunner`, `MainWindow`): Dedicated toolbar button 'Run Standalone (C17)' (F6) with automated engine root resolution launching the native C17 SDL3 binary (`engine_app.exe`), alongside full in-editor Viewport Game simulation featuring 100% pixel-perfect parity with the native C17 renderer (staggered red-orange brick walls, pitch-black background with smooth torch radial lighting falloff, pixel-art knight and monsters, cyan-bordered HP frame, and double-gold weapon and potion cards).
    - Model Context Protocol (MCP) Procedural Level Generation: `scene_generate_mario_level`, `scene_generate_dungeon_crawler`, `scene_save`, and `component_update` MCP tools generating complete 44-entity Super Mario World 1-1 levels (`mario_platformer.scene`) and authentic 30-entity 20-floor C17 Dungeon Crawler templates (`dungeon_crawl.scene`) with knight avatar, weapon upgrades ([E] BIÇAK to SAVAŞ ÇEKİCİ), potion drinking ([1] İKSİR), 5 biome floors, boss encounters, secret destructible walls, chests, torches, and gold-bordered C17 HUD.
    - Zero Dead Functions & Full UI Interactivity: Complete wiring of all 9 engine component menus and inspectors (SpriteRenderer, Collider, Rigidbody, Light, Camera, AudioSource, Script, Particle, Tilemap), top-bar layout preset switcher (Default 2x3, Wide Viewport, Tall Hierarchy), Scene/Game tab toggle, Shaded/Wireframe switcher, 2D/3D projection toggle, interactive entity locking in hierarchy, Prefab saving and double-click instantiating, audio asset test player, card zoom slider, and null-guarded event routing eliminating all startup XAML exceptions.
    - Studio Layout & Game Execution Overhaul: Spacious 1520x900 workspace with relaxed column/tab padding, elimination of AI dashboard tropes (no emojis in tabs/menus, no fake Collab/avatar badges, no tacky 3D HUD boxes), gorgeous dark slate viewport rendering with subtle alpha grid and clean platform/character silhouettes, native shell process launcher (`EngineRunner`) with F5 Debug Game / Shift+F5 Stop controls, and unsaved changes confirmation dialog on window close.
  - Interactive Menu Bar & Actions: `EditorMenuBar` with 8 top-level menus (`File`, `Edit`, `Assets`, `GameObject`, `Component`, `Window`, `Build`, `Help`), hit testing, dropdown rasterization, action dispatch.
  - Viewport Camera Controller: `EditorCameraController` with orbit (right-drag), pan (middle-drag / alt+left-drag), zoom (wheel scroll), entity focus (`F`), reset (`H`), 2D/3D mode toggle (`F2`).
  - Drag & Drop Scene Editing: `EditorDragDrop` state machine (`ASSET`, `HIERARCHY`, `PALETTE`, `ENTITY`), real-time ghost rendering badge, viewport drop entity instancing.
  - In-Editor Executable Builder: `EditorBuild` pipeline (Configure, Package, Compile, Success), modal dialog with progress bar, status text, and `[ Build Now ]`, `[ Cancel ]`, `[ Run Game ]` actions.
  - Project Subsystem: ProjectManifest (binary serialization/deserialization, engine versioning, target FPS, 2D/3D mode), ProjectManager (project lifecycle: new, open, save, close, dirty tracking).
  - Scene Commands & Templates: SceneCommands (spawn entity, despawn entity, set transform with rollback, reparent child, duplicate entity), SceneTemplate (empty, 2D dungeon, 2D platformer, 3D sandbox).
  - Item Palette: EditorItemPalette (presets catalog: Player, Camera, Light, DungeonFloor, EnemySpawner, ItemPickup).
  - Menu Bar & Dialogs: EditorMenuBar (File, Edit, Entity, View dropdown menus with shortcuts Ctrl+N, Ctrl+O, Ctrl+S, Del), EditorProjectDialog (modal dialogs for New, Open, and Save Confirmation).
  - Interactive Viewport & Dragging: Real-time mouse picking, entity selection, drag-to-move entity transforms, keyboard shortcuts.
  - Editor Foundation: EditorContext (2D/3D mode transitions, play/step simulation), EditorHistory (command pattern undo/redo stack), EditorDockspace (layout engine splitter calculation).
  - Viewport Pipeline: EditorCamera (seamless 2D orthographic pan/zoom & 3D perspective orbit/pan/zoom with screen-to-ray projection), EditorGizmo (transform handles, raycast axis hit testing), EditorPicker (screen raycast to AABB3 entity hit resolution), EditorGrid (dimension-adaptive 2D/3D grid with snap calculation).
  - Scene Management Panels: EditorPanelHierarchy (entity tree, parenting, selection, visibility, search filtering), EditorPanelInspector (component reflection, dynamic field inspection, expand toggling).
  - Asset & System Panels: EditorPanelAssets (VFS `@assets://` logical directory browser, file extension categorization, item selection, search filtering), EditorPanelConsole (buffered ring log viewer, severity mask filtering, auto-scroll).
  - Visual Scripting (Blueprint Subsystem): BlueprintNode container & pin typing, BlueprintGraph DAG connection routing and cycle validation, BlueprintCompiler linear bytecode generator, BlueprintVm step/run deterministic interpreter with host action callbacks.
  - Textual Scripting Bridge: ScriptContext runtime lifecycle, script file registration via `@scripts://` logical VFS mounts, native function bindings, reflection bridging for ECS and spatial math.
  - Ready-Made Gameplay Systems: CharacterController (2D/3D sprint controller, stamina drain/recovery dynamics, jump impulse, airborne gravity), InventorySystem (extensible item registry, stackable grid slots, stack split/merge, weight-capacity limits, slot swapping).
  - Editor Integration: Standalone executable (`engine_editor.exe` via `EditorApp`/`EditorMain`), live in-game overlay (`EditorOverlay` via `F1`/`Tab` toggle and `--editor` CLI flag in `EngineApp`), modular bitmap font renderer (`EditorFont`), full panel content visualization (`EditorPanelsDraw` for Hierarchy, Inspector, Assets, Console), dark-theme toolbar with mode pills, viewport scene entity visualization, and hotkey navigation (1-4 tool modes, Up/Down entity selection).
  - Unity-Style Modern Desktop Architecture:
    - Dark Slate Theme (`EditorTheme`: #1E1E1E backdrop, #282828 panel backgrounds, #383838 borders, #007ACC accents, collapsible foldouts, tab headers).
    - Multi-Window Layout Presets (`EditorLayoutPresets`: 2 by 3, Default, Tall, Wide dockspace splitter ratios).
    - Project Asset Explorer (`EditorAssetBrowser`: tree hierarchy navigation for `@assets://scripts`, `movements`, `scenes`, `textures`, categorized item display).
    - Right-Click Context Menu (`EditorContextMenu`: interactive context menu spawning template movement scripts `player_movement.c`, action triggers, camera followers, new folders, scenes).
    - Attribute Editor / Inspector (`EditorAttributeEditor`: reflection inspector with foldout component sections, entity script binding, live tweakable parameter fields for `move_speed`, `jump_force`, `stamina_cost`, and component attachment).
  - Unity Pro Exact Interface Match & Dynamic Entity Architecture:
    - High-DPI Dynamic Window Resizing: Framebuffer dynamically reallocates on `PLATFORM_EVENT_WINDOW_RESIZED` across `EditorApp` and `EngineApp` with 1:1 window-to-mouse coordinates, eliminating all pixel stretching and resolution distortion.
    - Dynamic Entity Management: `editor_context_add_entity` / `editor_context_remove_entity`, hotkey `N` for adding new `GameObject` entities, `Delete` for removal, and click-to-select in Hierarchy and Project views.
    - Unity Pro Visuals: Dual-row menu and tool bar (`Unity  File  Edit...`, `[Hand] [Move]... [ > ] [ || ] [ >| ] ... [Layout: 2 by 3 v]`), Hierarchy tab with Prefab Blue items (`> CharacterScientist`, `> ControlRoomCanvas`), cameras, lights, and dynamic nodes.
    - Dual-Pane Project Explorer: Left folder tree (`Assets`, `Animations`, `Audio`, `Plugins [Selected]`, `Prefabs`, `Scenes`, `Scripts`, `Textures`), right folder grid (`Android`, `iOS`, `Metro`, `UnityAnalytics`, `WP8`, `UnityEngine`), bottom slider status.
    - 3D Scene Viewport: Perspective depth grid, 3D Orientation Cube Gizmo (`y` green, `x` red, `z` blue, `< Persp`), Character on grid with gold selection ring, directional light icon.
    - Dual-Mode Inspector: Plugin Import Settings platform checkboxes (`Editor`, `Standalone`, `iOS`, `Android`, `WebGL`...) with Revert/Apply when asset selected; component inspector when entity selected.
  - Advanced Professional Editor Systems:
    - Component Catalog Modal (`EditorComponentModal`: search filterable popup for 10 engine components: Transform3D, Collider2D/3D, Rigidbody, SpriteRenderer, Light2D/3D, AudioSource, ScriptComponent, CameraComponent).
    - Physics Collider Wireframe Visualizer (`EditorPhysicsDebug`: Box2D, Circle2D, Ray line rasterization with static `#2ECC71`, trigger `#F1C40F`, dynamic `#E74C3C` colors).
    - Tilemap & Grid Painter (`EditorTilePainter`: 2D tile brush, erase, flood fill with 7 tile types: Floor, Wall, Water, Lava, Trap, Door).
    - Camera Preview Picture-in-Picture (`EditorCameraPreview`: 16:9 mini viewport preview at bottom-right viewport corner).
    - Simulation Time Controller (`EditorSimController`: single-tick frame stepper, time scale speeds 0.1x to 4.0x, pause-on-collision).
    - Telemetry & Profiler HUD (`EditorProfilerHud`: real-time overlay tracking FPS, frame time ms, draw calls, active/peak memory, and physics latency).
    - Plugin Architecture & Extensibility (`IPluginContext`, `IEditorPlugin`, `PluginManager`, `BuiltinPlugins`): Lifecycle-managed plugin system allowing dynamic menus, tools, tabs, and inspectors.
    - Native Offscreen Viewport & Dungeon Bridge (`host_viewport` & `EngineViewportControl`): Real-time native C17 engine rasterization (`HOST_VIEW_SCENE` for ECS axes/entities and `HOST_VIEW_GAME` for pixel-art dungeon, radial torch lighting, animations, native HUD) directly blitted into WPF `WriteableBitmap` via unmanaged `Buffer.MemoryCopy`.
    - Native Input & Game Loop Bridge: Keyboard (WASD, arrows, Space, E, 1-5) and mouse attack events routed to `host_input_key`, ticking `dungeon_game_handle_input` and `dungeon_game_update` in-process at 60 FPS, eliminating fake disconnected WPF canvas mockups and blue simulation banners.
    - General-Purpose Dynamic Engine Architecture (`engine.dll`): Shared engine library exporting clean C ABI (`ENGINE_API`) via `src/core/engine_export_defs.h`; decoupled game module lifecycle (`GameModuleVTable` in `game_module.h`) allowing arbitrary games to be developed without engine recompilation.
    - Zero CMD Console Popups: Executables built with Win32 GUI subsystem (`-mwindows` / `IMAGE_SUBSYSTEM_WINDOWS_GUI`) and launcher configured with `CreateNoWindow = true`, eliminating all black command prompt windows.
    - Expanded 20-Level Dungeon ECS Hierarchy & Scene Generator: DestructibleWallComponent, ChestComponent, ArmorComponent, EnemyComponent, GoldPickupComponent, and BowComponent visible and inspectable in Scene view.
    - Custom Dark Studio Modal Suite (`StudioDialog`): 100% elimination of MessageBox.Show; custom dark modals (#1C1C1C, vector SVG icons, dynamic buttons) for alerts, confirmations, errors, and unsaved changes.
    - Dynamic Inspector Component Removal & Real-Time Sync: Component cards remove instantly from visual tree on '✕ Remove Component'; two-way Scale/Transform editing triggers LiveSync and immediate Viewport redraw on Enter/LostFocus; Viewport gizmo dragging updates Inspector numeric inputs in real time.
    - Hierarchy TreeView & Viewport Bidirectional Selection: Entity.IsSelected two-way binding synchronizes TreeView highlights with Viewport clicking and lasso selection.
    - Non-Destructive In-Editor Simulation: Scene.Clone() snapshots pre-play scene state; exiting game view restores 100% of scene state (revives mobs, resets health/chests/positions).
    - Full 14-Component Scene Persistence: SceneSerializer maps all 14 engine/game components into EntityDto, eliminating component loss across scene save/load cycles.
    - Developer Quickstart & Extension Architecture: Documented in docs/architecture/09_developer_quickstart_and_extension_guide.md with simplified Entity.AddComponent/RemoveComponent API.
    - Precision Viewport Picking & Entity Spawning: Dual VisualTreeHelper and collider-aware AABB hit-testing for effortless multi-entity and platform selection; rich component scaffolding on drag-and-drop spawn and deep entity duplication.
    - Simulation Decoupling: Partitioned into GameSimulationRunner, GameSimulationRenderer, and GameSimulationModels maintaining <= 300 physical lines across all editor modules.
    - Quick Search & Command Palette (CommandPaletteDialog): Floating Ctrl+P / Ctrl+K palette filtering Entities, Assets, and Engine Commands with keyboard navigation.
    - 2D Dynamic Lighting & Shadow Casting (ViewportPostProcess): Real-time shadow polygon projection from colliders and walls around point lights with vignette post-processing.
    - Tilemap Auto-Collider Generator (TilemapColliderService): Automatic scanning of tile layers to generate optimized merged contiguous box colliders.
    - Visual AI State Machine Debugger (AiStateMachineView): 10th drawer tab with interactive node DAG (Idle, Patrol, Alert, Chase, Attack, Flee) and live triggers.
    - Multi-Platform Export & Asset Bundling (ExportPresetService): Windows x64, Linux, and WebAssembly presets with binary .pkg asset packager.
    - Native Viewport Embedding (NativeViewportService): Win32 window parenting (SetParent, MoveWindow) for high-performance direct engine window embedding.
    - 3D OBJ Mesh Loading (MeshObjLoader): Wavefront .obj parser generating Vertex3D buffers and AABB3 bounding boxes.
    - Asset Cooker (.pak Arşivleyici): Unified asset packaging pipeline packing logical directory assets into binary archives.
    - Visual Scripting Serialization (BlueprintSerializer): Binary graph and pin connection round-trip persistence for BlueprintVm.
    - Gameplay Scripting Bridge (GameplayApi): C ABI entity translation, position access, distance checks, and raycasting.
    - 3D Modeling, Blender Drag-and-Drop & Auto 3D Camera (Mesh3DModels, ModelLoaderService, BlenderImportService, SceneTemplateService): Automatic 60-degree FOV perspective 3D camera auto-spawn, 3D Sandbox project template, Wavefront OBJ and procedural primitive loaders, and direct .blend/.gltf drag-and-drop ingestion with background conversion.
    - Unity-Style Dual Viewport & Live Camera Preview (Mesh3DRenderer, CameraPreviewRenderer, ViewportView): Free-look 3D Scene View with perspective grid, RGB gizmos, and frustum wireframe; live Game View evaluated in real time from the active Camera entity; and 16:9 Picture-in-Picture (PIP) camera preview overlay.
    - Inverse Kinematics & Advanced Animation (InverseKinematicsModels, InverseKinematicsSolver): Analytical Two-Bone IK with Law of Cosines, stretch clamping, and pole vector orientation; FABRIK multi-joint solver; Look-At target tracker; and raycast foot terrain alignment.
    - Model Context Protocol 360-Degree Suite (McpProtocolModels, McpToolRegistry, McpToolExecutor, McpTransformExecutor, McpServerService): Complete JSON-RPC 2.0 MCP server over stdio and Named Pipe (\\.\pipe\AetherGameEngineMcp) exposing 36+ tools, resources, and prompts for live AI scene manipulation and inspection.
    - Unified Editor-to-Engine Scene Bridge & Standalone Parity (DungeonSceneBridge, MainViewModel, BuildService): Native ISO C17 JSON entity parser and level populator loading `--scene` arguments or fallback `@scenes://main.scene` into DungeonGame (player spawn, enemy spawns, chests, portals, destructible walls, minimap fog of war). Editor automatically synchronizes active scene state to `data/scenes/main.scene` before Ninja compilation and dist packaging, establishing 100% visual and gameplay parity between the in-editor Game tab and standalone engine binaries (`MyAwesomeGame.exe`).
    - Minified Scene Serialization & Bin/Editor Synchronization (SceneSerializer, PrefabService, BuildService): All scene and prefab serializers write compact single-line JSON strictly respecting the 300-line cap across all subprojects, with `dist` output added to audit exclusions and fresh Release binaries published to `bin/editor`.
    - Decoupled Game Simulation & Dynamic Game Module Selection (`GameSimulationRenderer`, `PlatformerVisualRenderer`, `DungeonBlockRenderer`, `SceneSerializer`, `EngineHost`): Decoupled game viewport and simulation from hardcoded DungeonGame. Introduced explicit `GameModule` scene metadata (`platformer`, `dungeon`, `generic`, `3d`). Added retro platformer simulation and rendering for Mario World 1-1 levels and 2D platformer templates with sky background, Mario hero avatar, green pipes, question blocks, brick blocks, coins, goombas, and platformer HUD.
    - Prominent Viewport Scene/Game Tab Header & Dynamic Active Indicator (`ViewportTabController`, `ViewportView`): 28px header with crisp high-contrast tabs, dedicated active blue indicator (`#2196F3`, 2px), bold white active typography, and clean inactive state ensuring Scene and Game tabs are always prominent and clearly visible in both Scene edit and Game play modes.
    - Native Host Dynamic Game Mode (`host_is_dungeon_mode`, `host_set_dungeon_mode`): C17 host viewport respects active game mode, rendering the live ECS scene when playing non-dungeon games and preserving dungeon mode when playing dungeon crawlers.
    - 6-Phase Architectural Unification & Subsystem Wiring: Fixed `DungeonSceneBridge` out-of-bounds center offset (`512.0f` clamp), wired `DungeonCombat` (traps, projectiles, particles, floating text, screen shake, floor transitions) and `GameModuleRegistry` into `DungeonGame` and `EngineApp`, repaired `EngineHost` `OsMemoryBackend` state pointer and partial-init rollback, registered `Transform3D`/`Sprite2DComponent`/`StaticMesh3DComponent` reflection, stepped 2D/3D physics in `host_tick` and `host_play_step`, emitted 3D draw commands in `ForwardLitPass`/`ShadowDepthPass`, dispatched `RHI_CMD_SET_VIEWPORT`/`SCISSOR` in `SDL_GPU`, resolved connected registers in `BlueprintCompiler`, mounted `@shaders`, expanded `SceneSerializer`/`SceneOperationService` to all 22 C# components with child hierarchies, unified Scene/Game Viewport & Play/Pause/Step pipelines, and connected live Animation Timeline, Animator, Visual Script, Audio Mixer, AI State Machine, Tile Painter, IK Solver, Profiler, and MCP tools.
    - Full-System Modular Decoupling & Split-Brain Elimination: Resolved all 12 asset type IDs in `AssetManifest`, recursive hierarchy depth propagation in `SceneHierarchy`, 2D/3D physics collider and scale bugs (`World2D`, `Collider3DComponent`, `Narrowphase3D`, `World3D`), `ProfilerOverlay` stack lifetime, `CharacterController` deceleration direction, `BlueprintVm`/`BlueprintCompiler` per-node register allocation and bounds guards, `ScriptContext` 32-byte output buffer for `Vec3`, `SDL_GPU` swapchain slot collision (`1024U`) and depth-only pipeline passes, `EcsCommandBuffer` overflow/flush bounds and spawn initialization, `SpriteBatchPass`/`TilemapPass` queue index and quad bounds checks, `SpriteAnimator` initial UV frame, and `EditorTilePainter` flood-fill visited stack. Decoupled `DungeonSceneBridge`, `EngineApp`, and `EngineHost` from hardcoded `DungeonGame` traps via `dungeon_scene_bridge_load_ecs_vfs` (populating `EcsWorld` and auto-detecting `is_dungeon_scene`), registered `CameraComponent`/`RigidBody2DComponent`/`Collider2DComponent`/`RigidBody3DComponent`/`Collider3DComponent` in `EngineSubsystems`, added `host_reflect_set_field_floats`/`int` C-ABI reflection setters, enabled `LatestMajor` .NET runtime roll-forward in `GameEngine.Editor.csproj`, and synchronized Euler-to-Quaternion transforms, component fields, 3D primitives, undo/redo, platformer physics, component/texture-aware viewport rendering, and UI thread dispatch across `GameEngine.Editor`.
    - 100% Editor-to-Engine Binding & Placeholder Elimination: Auto-registered ECS `RigidBody2DComponent` and `Collider2DComponent` entities into `World2D` with bidirectional position/velocity sync in `PhysicsEcsBridge`, expanded C17 `EngineHost` ABI with `host_get_frame_arena_used`/`capacity`, `host_get_physics_body_count`, `host_is_key_down`, `host_reflect_get_field_floats`/`int`, `host_viewport_set_camera`, adaptive Scene Grid + Game Camera Follow in `host_viewport`, and `host_play_tick_simulation` in `host_play` driving live 2D/3D ECS gameplay and Dungeon hero transform sync; eliminated C# `GameSimulationRunner` mock physics and placeholder UI strings in `ViewportView`, `ProfilerGraphView`, `AudioMixerView`, and `NodeGraphView`, routing Scene/Game viewports, physics, telemetry, audio, history, and blueprint execution through `engine.dll`. Fixed `dungeon_scene_bridge.c` JSON `"null"` token parsing (preventing non-enemy entities with `"EnemyType":null` from spawning as goblins), added high-resolution `Stopwatch` 60 Hz fixed-timestep pacing in `EngineViewportControl`, wired `dungeon_menu_handle_key_down` (`ESC`) and `[R]` scene restart in `engine_host.c`, and upgraded `MainWindow` / `ViewportView` to `PreviewKeyDown`/`PreviewKeyUp` with full scancode coverage (`R`, `F`, `I`, `U`, `Tab`, `Shift`, `Esc`, `Arrows`, `Q/W/E/R/F/H/Del`).
    - Next-Gen Platformer & Dungeon Templates, Project & Save Suite, and Full Subsystem Bridging: Added dedicated Top Toolbar Project & Save quick-action suite (`✦ Project`, `💾 Save Scene`, `Save As...`, `📦 Save All`), dirty state indicator (`*`) in Window Title and Status Bar, and real-time last-saved timestamps; upgraded `ProjectService` and `NewProjectDialog` into a full Project Hub with Recent Projects history, resolution/FPS/locale settings, 5 templates (`2D Platformer Deluxe`, `Super Mario World 1-1`, `Top-Down Dungeon RPG`, `3D Sandbox`, `Empty Scene`), and automatic self-contained VFS scaffolding (`@config`, `@locales`, `@scripts`, `@prefabs`, `@scenes`); expanded `SceneTemplateService`, `MarioPlatformerBuilder`, and `DungeonLevelBuilder` with moving keyframe platforms, spring pads, spike/lava hazards, checkpoints, interactive question blocks, flagpole victory, healing shrines, blacksmith anvils, and 6-room interconnected dungeon layouts; bridged `PluginManager.CustomMenuItems` to `MainWindow`, all 22 components to `InspectorView`, `TilemapColliderService.GenerateColliders` to `TilemapComponent` inspector, `AnimationComponent.Tracks` keyframes in `SceneSerializer`, and `SpriteColor` hex + `SpikeTrap` + `SecretWall` in native C17 `DungeonSceneBridge`.
    - End-to-End Config, I18N, ECS Physics/Camera Deserialization, Standalone Input, and Editor Panel Binding: Loaded all domain configs (`renderer.cfg`, `physics.cfg`, `audio.cfg`, `input_bindings.cfg`, `memory.cfg`, `user.cfg`), mounted `@scripts` and `@prefabs`, and initialized `I18nContext` (`locale_manifest.cfg` + active locale) during `EngineBootstrap`; wired `EngineApp` fixed simulation Hz, frame clamp, window size, localized window title, `audio.cfg` bus gains, `engine.loop.initial_scene_uri`, and non-headless clock-seeded procedural generation (`EngineApp` and `EngineHost`); added explicit `is_player` and `is_enemy` role tagging on `RigidBody2DComponent` (populated by `DungeonSceneBridge` and `HostSyncService`) and unified 2D player movement/jump input, enemy patrol velocity, camera tracking, and software sprite rendering into `EngineSubsystems` (`engine_subsystems_step_2d_player`, `engine_subsystems_find_player_x`, `engine_subsystems_render_2d_frame`) shared across `EngineApp`, `host_play`, and `host_viewport`; extended `verify_compliance.ps1` to audit `.cs` and `.xaml` line limits and comment bans; and connected C# Editor `SelectedEntity`/`ActiveScene` selection events, `StartScene` manifest loading, `.prefab` drag-and-drop instantiation, `ScriptHotReloadService` workspace root watching, `.bp` visual script wire endpoint persistence, `audio.cfg` `[audio.buses]` load/save, non-destructive `ProjectService` config scaffolding, `main.scene` packaging on build, native `Host` play-mode synchronization (`GameSimulationRunner`), and live `McpToolExecutor`/`McpTransformExecutor` telemetry and config read/write.
    - Deep Editor & Simulation Unification (`BlueprintScriptRunner`, `NodeGraphView`, `AnimatorGraphView`, `AiStateMachineView`, `AnimationTimelineView`, `GameSimulationRunner`, `DungeonSimulationHandler`, `McpTransformExecutor`, `McpServerService`, `CommandPaletteDialog`, `AudioMixerView`, `BuildSettingsDialog`, `ProjectService`, `PrefabService`, `HostSyncService`): Removed `NodeGraphView` seed node clobbering, stabilized `@scripts://blueprint_<entity>.bp` paths, persisted node colors/pins/wires, and added `BlueprintScriptRunner` with cached `.bp` loading, `Branch` `OutPin` (`0`=True/`1`=False) routing, and `ExecuteSceneStep` executing `.bp` `OnStart`/`OnUpdate` and `CameraFollowComponent` in both Native Host (`UseNativeGameView`) and Canvas Play Mode; persisted `.animgraph` files per entity and live `Transform.PropertyChanged` play-mode state sync in `AnimatorGraphView`, wired `EnemyComponent.AiState` (`Idle`/`Patrol`/`Alert`/`Chase`/`Attack`/`Flee`) and `EnemySpeed` serialization to `AiStateMachineView` and `DungeonSimulationHandler`, and rendered dynamic duration ruler labels in `AnimationTimelineView`; wired `BowComponent` (Ammo, Damage, ArrowSpeed, FireRate), `GoldPickupComponent.Amount`, `ArmorComponent` mitigation, `RigidbodyComponent` (`UseGravity` + `GravityScale` synced to `HostSyncService`), and Inspector editors (`UseGravity`, `FireRate`, `AiState`, `AnimationComponent.Duration`); upgraded MCP `component_add` (all 22 components), `component_inspect` (`EntityDto.FromEntity(entity).Components`), `component_update` (snake_case-aware reflection property writer), `physics_apply_impulse` (`"linear_velocity"` reflection), `IsDirty` scene marking, live `resources/read` (`engine://telemetry/stats`, `engine://scene/selected`, `engine://assets/catalog`), and headless `--mcp` startup (`App.xaml`/`App.xaml.cs`); and synchronized `BuildSettingsDialog` pre-Build scene/config/locale/manifest persistence and `ProjectService` exact C17 config keys (`fixed_simulation_hz`, `initial_width_pixels`, `initial_height_pixels`) and complete `EntityDto` `.prefab` scaffolding across `data/prefabs` and `data/assets/prefabs`.
    - 3D FPS Shooter & Polygon Simulator, Accurate 2D/3D Physics & Hitboxes, Live Rotation Feedback, Fullscreen Mode, Project Hub & 5-Platform Export (`FpsShooterBuilder`, `FpsSimulationHandler`, `Mesh3DRenderer`, `ModelLoaderService`, `GameSimulationRunner`, `GameSimulationRenderer`, `PlatformerVisualRenderer`, `GameSimulationHudRenderer`, `MarioPlatformerBuilder`, `SceneTemplateService`, `ViewportRenderer`, `GizmoRenderer`, `ViewportPicker`, `ViewportView`, `ViewportContextMenu`, `InspectorView`, `AnimatorGraphView`, `MainWindow`, `MainViewModel`, `NewProjectDialog`, `ExportPresetService`, `BuildService`, `BuildSettingsDialog`, `solver_2d.c`, `host_viewport.c`): Eliminated double Baumgarte resting-contact velocity bounce in `solver_2d.c`, hidden-tab 120Hz `AnimatorGraphView` canvas rebuilds, and `"Main Camera"` utility-entity gray box flicker over Mario; unified `Collider.Size * Transform.Scale` dimensions across `GameSimulationRunner`, `PlatformerVisualRenderer`, `ViewportRenderer`, and `HostSyncService` with normalized `MarioPlatformerBuilder`/`SceneTemplateService` scales and background scenery sorting; fixed 3D FPS bullet Z-axis hit detection, swept 3D projectile & cover collision, enemy AI return fire, first-person 3D `assault_rifle.obj` viewmodel rendering, and visual HP/Armor/Helmet HUD bars; added 3D Scene View `Orbit3D` camera navigation and projected 3D Move/Rotate/Scale gizmos; overrode Win32 `SystemColors` popup/selection brushes in `DarkTheme.xaml`; un-ignored `data/assets/models/*.obj` in `.gitignore` so all 6 3D `.obj` models are tracked; and expanded `ExportPresetService`/`BuildService` to 5 target technologies (Windows `.exe`, WebAssembly `.html`/`.wasm`/`.js`, Android `.apk`, Linux `.elf`, macOS `.app`).
    - Full WebAssembly HTML5/WebGL2 Game Runtime, 32x32 Procedural Multi-Room Dungeon Parity & Dynamic Seed Pipeline (`WebRuntimeGenerator`, `WebRuntimeRenderGenerator`, `ExportPresetService`, `DungeonSimulationHandler`, `GameSimulationRunner`, `DungeonLevelBuilder`, `MainWindow`, `MainViewModel`, `dungeon_gen.c`, `dungeon_game.c`, `dungeon_scene_bridge.c`, `engine_host.c`, `host_play.c`): Upgraded `WebRuntimeGenerator` and `WebRuntimeRenderGenerator` so `dist/WebGL/${gameName}.js` achieves 1:1 visual and gameplay parity with the native C17 `DungeonGame`/`DungeonView` (32x32 procedural room/2-tile-corridor matrix `dungeonGrid`, Fog-of-War explored tile minimap `exploredGrid`, staggered brick walls with mortar & highlight, 5-biome checkerboard floors, pixel-art Knight/Goblin/Skeleton/Orc/Dragon Boss sprites, 3-step combo slash arcs, Shift dash, radial torch lighting vignette, triple-gold-bordered C17 HUD cards, ESC pause & Victory overlays, Mario/Goomba/QuestionBlock/Pipe platformer visuals, and 3D FPS perspective grid/bot/weapon rendering); fixed `dungeon_scene_bridge_apply_text` to detect both `GameModule:"dungeon"` (`main.scene`) and `Dungeon_Tilemap` (`dungeon_crawl.scene`); prevented wall overlaps and exponential stat compounding in `DungeonSimulationHandler.RespawnLevel`; and eliminated all hardcoded fixed seeds across native C17 (`engine_host.c`, `host_play.c`, `dungeon_game.c`), Editor Canvas simulation, and Web builds.
    - 3D Engine & Editor Performance Optimization, Zero-Alloc Canvas Shape Pooling, Outward Normals, Orbital 3D Camera & Native 3D Perspective Support (`Mesh3DRenderer`, `ModelLoaderService`, `FpsSimulationHandler`, `GameSimulationRunner`, `ViewportView`, `ViewportPicker`, `GizmoRenderer`, `InspectorView`, `AudioMixerView`, `ProfilerGraphView`, `EngineViewportControl`, `HostSyncService`, `engine_subsystems.c`, `host_scene.c`): Eliminated per-frame WPF `Polygon`/`Line`/`PointCollection`/`Pen`/`SolidColorBrush` allocations via `ConditionalWeakTable<Canvas, CanvasShapePool>` (`RentPolygon`/`RentLine`) and frozen brush caching (`GetBrush`); fixed `LowPolyPlaneMesh` 10x10 world dimensions (`[-5..+5]`), outward left-handed face normals (`ComputeFaceNormals`), and backface culling across primitives and `.obj` models; added orbital 3D Scene View camera (`GetSceneCamera3DPosition`), left-drag empty-space 3D orbit/pan, point-in-triangle 3D entity picking (`ViewportPicker`), persistent `F`/right-click ADS toggle + border auto-turn (`EdgeTurnX`) in `FpsSimulationHandler`, grounded Y-jitter suppression, stale `NativeHandle` exception immunity in `HostSyncService`, `world_3d_cleanup` on scene reload in `host_scene.c`, and 3D perspective camera movement/projection in `engine_subsystems.c`.
    - Phase 19 — High-Performance 3D FPS Engine Optimization, Zero-UIElement Direct3D DrawingVisual Surface & Win32 Relative Mouse Lock (`FpsFast3DRenderer`, `FpsMouseLook`, `FpsViewportSurface`, `Mesh3DModels`, `GameSimulationRunner`, `FpsSimulationHandler`, `Mesh3DRenderer`, `ViewportView`): Completely resolved 3D FPS lag and mouse/crosshair drift. Eliminated ~700 per-frame WPF `Polygon`/`Line`/`Border` UIElement allocations, visual tree invalidations, and layout measure/arrange passes via dedicated `FpsViewportSurface` and `FpsFast3DRenderer` utilizing Direct3D-backed `DrawingVisual` + `DrawingContext` + `StreamGeometry` with frozen pen/brush caches, reducing frame render time from 50ms+ to < 0.5ms. Converted `ProjectedTriangle` to unmanaged `struct` eliminating per-frame heap allocations and GC pauses. Implemented raw Win32 `GetCursorPos`/`SetCursorPos`/`ShowCursor` relative pointer lock (`FpsMouseLook`), automatically locking and hiding the mouse cursor upon entering 3D Game View, releasing gracefully on Escape or focus loss. Eliminated the `EdgeTurnX` screen-edge auto-spin hack and mouse delta clamping, restoring 1:1 tactile aiming. Corrected assault rifle first-person viewmodel positioning to the right hand with natural inward barrel cant, ensuring iron sights align seamlessly with the center crosshair and camera forward bullet ray during ADS. Upgraded simulation loop to `DispatcherPriority.Render`.
- **Test Metrics**: 255 suites, 652 cases, 589,913 assertions passing (0 failures, 0 leaked bytes, 0 compiler warnings) + 12/12 headless C# Editor self-test suites.

---

## 2. Toolchain, Presets, and Operational Commands

- **Toolchain**: MinGW-w64 GCC 15.2.0 (`x86_64-w64-mingw32`, POSIX threads, UCRT) at WinLibs path.
- **Build Tools**: Ninja 1.13.2, CMake 3.26+ at `C:\Program Files\CMake\bin`.
- **SDL3 Distribution**: MinGW binary distribution fetched via CMake `_deps/sdl3_mingw_prebuilt-src`.
- **Defined Presets** (`CMakePresets.json`):
  - `ninja-debug`: Debug symbols (`-g`), assertions active, sanitizers off.
  - `ninja-asan-ubsan`: AddressSanitizer and UndefinedBehaviorSanitizer enabled.
  - `ninja-headless-ci`: Automated test suite in headless mode.
  - `ninja-release`: Release optimizations (`-O3`), IPO/LTO active.
- **Operational Commands**:
  - Build: `ninja -C build/ninja-debug`
  - Run All Tests: `ctest --test-dir build/ninja-debug --output-on-failure`
  - Direct Test Binary: `.\build\ninja-debug\engine_test_runner.exe`
  - Suite Filter: `.\build\ninja-debug\engine_test_runner.exe --suite=<name>`
  - Compliance Gate: `powershell -NoProfile -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`

---

## 3. Subsystem Domain Topology (24 Domains)

| Domain | C/H | Primary Structs | Architectural Responsibility |
| :--- | :--- | :--- | :--- |
| `src/core` | 8/17 | `EngineApp`, `ClockSource`, `TimeAccumulator`, `StringView`, `EngineAppPacer`, `GameModule` | App bootstrap, lifecycle, fixed time loop (60Hz), monotonic clocks, DLL game module registry |
| `src/memory` | 8/9 | `Allocator`, `OsMemoryBackend`, `TrackingAllocator`, `LinearArena`, `FrameArena`, `PoolAllocator`, `FreelistAllocator` | Zero direct OS heap calls, per-frame O(1) reset, OOM test sweeps |
| `src/containers` | 6/12 | `Handle`, `DenseArray`, `SlotMap`, `HashTable`, `StringIntern`, `RingBuffer` | Generational indexing (32b index / 24b gen / 8b type), Robin Hood hashing |
| `src/math` | 12/13 | `Vec2/3/4`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `Transform3D`, `Transform2D` | Unified SIMD/scalar math, TRS matrices, raycasts, bounding volumes |
| `src/log` | 3/4 | `LogContext`, `LogSinkMemory`, `LogSinkVfs` | Severity routing, buffered thread-safe sinks, zero heap per log |
| `src/vfs` | 7/8 | `VfsContext`, `VfsPath`, `VfsBackendOs`, `VfsBackendMock`, `VfsBackendArchive` | Virtual mount dispatch (`@config`, `@locales`, `@assets`, `@scenes`, `@user`) |
| `src/config` | 6/8 | `ConfigStore`, `ConfigLexer`, `ConfigParser`, `ConfigSchema`, `ConfigWatcher` | Typed configuration store (bool, int64, float64, str, tuple, arr), hot reload |
| `src/i18n` | 6/7 | `I18nContext`, `I18nCatalog`, `I18nManifest`, `I18nFormatter`, `I18nUtf8` | UTF-8 validator, locale lookup (`en-US`, `tr-TR`), plural categories |
| `src/platform` | 5/7 | `PlatformWindow`, `PlatformBackendVTable`, `Sdl3PlatformBackend`, `MockPlatformBackend` | Abstract windowing, DPI, event pump, headless mocks |
| `src/input` | 4/5 | `InputManager`, `InputActionMap`, `InputDeviceState`, `InputBindingLoader` | Action chord mapping, analog deadzones, multi-device input state |
| `src/audio` | 6/7 | `AudioEngine`, `AudioMixer`, `AudioSpatial3D`, `Sdl3AudioBackend`, `MockAudioBackend` | 3D spatial attenuation (rolloff models), bus mixing, stream output |
| `src/renderer` | 34/44 | `RhiDevice`, `RenderGraph`, `RenderQueue`, `CameraSystem`, `MaterialCache`, passes | RHI isolation, SDL_GPU pipelines, 2D sprite/tilemap, 3D shadow/PBR |
| `src/ui` | 4/5 | `UiWidgetTree`, `UiLayout`, `UiTextShaper`, `UiRenderPass` | Flex/anchor layout, font glyph shaping, Turkish Unicode, batch draw |
| `src/physics` | 13/16 | `World2D`, `World3D`, `PhysicsEcsBridge`, `Collider2D/3D`, `BroadphaseGrid2D/BVH3D` | 2D/3D dual simulation, collision matrix, raycasts, impulse solvers |
| `src/ecs` | 7/8 | `EcsWorld`, `EcsSparseSet`, `EcsEntityPool`, `EcsQuery`, `EcsScheduler`, `TransformSystem` | Cache-friendly archetype/sparse-set ECS, deferred command buffers |
| `src/scene` | 6/7 | `SceneManager`, `SceneHierarchy`, `SceneSerializer`, `PropertyReflection`, `SceneCommands`, `SceneTemplate` | Node trees, parent-child transforms, command pattern manipulation, templates |
| `src/assets` | 16/24 | `AssetRegistry`, `AssetManifest`, `AssetLoaderTable`, `AssetHotReloadWatcher`, 10 loaders | Async/sync loading, dependency resolution, ref counting, hot reload |
| `src/debug` | 4/5 | `TelemetryTracker`, `ProfilerOverlay`, `ReplayRecorder`, `ReplayPlayer` | Ring-buffer frame telemetry, HUD debug graph, bit-exact deterministic replay |
| `src/game` | 31/36 | `DungeonGame`, `DungeonMatrix`, `DungeonGen`, `DungeonWeapon`, `DungeonInventory`, `DungeonEnemy`, `DungeonPlayer`, `DungeonMinimap`, `DungeonRenderer`, `DungeonTile`, `DungeonView`, `DungeonFont`, `DungeonSprite`, `DungeonMenu`, `DungeonUI`, `DungeonShake`, `DungeonParticles`, `DungeonText`, `DungeonProjectile`, `DungeonLighting`, `DungeonFloor`, `DungeonSave`, `DungeonTrap`, `DungeonCombat`, `DungeonSlash`, `DungeonWall`, `DungeonArmor`, `DungeonChest`, `DungeonLoot`, `DungeonBow`, `DungeonSceneBridge` | Procedural dungeon, weapons, combo slashes, enchantments, pixel art, pause CRT menu, minimap, victory/defeat screens, screen shake, particles, floating text, dash, projectiles, 2D lighting, traps, biomes, save/load, destructible walls, armor mitigation, chests, loot drops, bow & arrow, scene JSON parser bridge |
| `src/editor` | 34/35 | `EditorContext`, `EditorHistory`, `EditorDockspace`, `EditorCamera`, `EditorGizmo`, `EditorPicker`, `EditorGrid`, `EditorPanelHierarchy`, `EditorPanelInspector`, `EditorPanelAssets`, `EditorPanelConsole`, `EditorFont`, `EditorPanelsDraw`, `EditorView`, `EditorOverlay`, `EditorApp`, `EditorMain`, `EditorItemPalette`, `EditorMenuBar`, `EditorProjectDialog`, `EditorTheme`, `EditorLayoutPresets`, `EditorAssetBrowser`, `EditorContextMenu`, `EditorAttributeEditor`, `EditorComponentModal`, `EditorPhysicsDebug`, `EditorTilePainter`, `EditorCameraPreview`, `EditorSimController`, `EditorProfilerHud`, `EditorDragDrop`, `EditorCameraController`, `EditorBuild` | 2D/3D viewport camera, transform gizmo picking, screen raycasting, adaptive grid, dockspace layout engine, hierarchy, inspector, asset browser, console, font, panel drawer, standalone editor app, in-game overlay, item palette presets, interactive 8-dropdown menu bar, project dialogs, unity dark slate theme, layout presets, project asset explorer, context templates, script attribute editor, add-component modal, physics wireframe visualizer, tilemap painter, camera PIP preview, simulation frame stepper, telemetry profiler HUD, drag-and-drop scene editing, viewport camera controller, in-editor executable builder |
| `src/blueprint` | 4/5 | `BlueprintNode`, `BlueprintGraph`, `BlueprintCompiler`, `BlueprintVm` | Visual scripting node graph DAG, pin type checking, bytecode compilation, deterministic VM execution |
| `src/script` | 2/3 | `ScriptContext`, `ScriptBinding`, `ScriptDescriptor` | Embedded scripting runtime, memory tracking via custom Allocator, native reflection bridges |
| `src/gameplay` | 2/3 | `CharacterControllerState`, `InventoryContainer`, `InventoryItem`, `InventorySlot` | 2D/3D sprint controller, stamina dynamics, jump impulse, stackable slot inventory, weight limits |
| `src/project` | 2/3 | `ProjectManifest`, `ProjectManager` | Project manifest serialization/deserialization, multi-project workspace lifecycle |

---

## 4. Canonical Core APIs and Types

- `EngineResult`: `ENGINE_RESULT_OK` (0), `ENGINE_RESULT_ERR_INVALID_ARGUMENT`, `ENGINE_RESULT_ERR_OUT_OF_MEMORY`, `ENGINE_RESULT_ERR_NOT_FOUND`, `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED`, `ENGINE_RESULT_ERR_IO_FAILURE`.
- `Allocator`: Injected pointer; functions `allocator_alloc`, `allocator_alloc_zeroed`, `allocator_realloc`, `allocator_free`.
- `StringView`: Non-owning view `{ const char *bytes; size_t length_bytes; }`; `string_view_from_cstr`, `string_view_from_parts`, `string_view_equals`, `string_view_slice`.
- `Handle`: 64-bit packed identifier (32-bit slot index, 24-bit generation, 8-bit resource type tag); `handle_is_valid`, `handle_pack_u64`, `handle_unpack_u64`.
- `Transform3D`: Unified spatial transform `{ Vec3 position; Quat rotation; Vec3 scale; }`; converts to `Mat4` via `mat4_trs(pos, rot, scale)`.
- `ComponentDescriptor`: `{ const char *name; size_t size; size_t alignment; }`; registered via `ecs_world_register_component`.

---

## 5. Runtime Execution and Frame Pipeline

- **Monotonic Clocks**: `clock_source_now_ticks` computes high-resolution nanosecond delta time.
- **Frame Arena Reset**: `frame_arena_begin_frame` resets transient scratch allocator in O(1) time.
- **Event Dispatch**: `platform_window_poll_events` drains window and OS events into `InputManager`.
- **Fixed Timestep Accumulator**: `time_accumulator_update` steps fixed physics ticks (60Hz default, 16.66ms).
- **Physics ECS Bridge**: `physics_ecs_bridge_step_2d` and `step_3d` resolve collisions and update `Transform3D`.
- **Transform Propagation**: `ecs_transform_system_update` normalizes quaternions and cascades world matrices.
- **Camera Updates**: `camera_controller_2d_update` / `3d` updates view and projection matrices.
- **Spatial Audio**: `audio_engine_update` computes listener orientation and emitter attenuation.
- **Render Extraction**: `render_extract_system` extracts active sprites and meshes into `RenderQueue`.
- **Render Graph Submission**: Passes execute in DAG topological order, recording and submitting to `RhiDevice`.

---

## 6. Memory Model and Allocator Contracts

- `OsMemoryBackend`: Exclusive point of OS heap calls; manages aligned system allocations.
- `TrackingAllocator`: Monitors active bytes, peak watermark, allocation count; catches leaks and double frees.
- `FailingAllocator`: Injects synthetic OOM on exact N-th call for 100% deterministic failure testing.
- `LinearArena`: Scratch memory with fast pointer bump and checkpoint rollback.
- `FrameArena`: 2MB per-frame scratch memory reset at frame start; zero allocations in hot loop.
- `PoolAllocator`: Fixed-stride O(1) chunk allocation with 64-byte SIMD alignment.
- `FreelistAllocator`: Variable-size allocations with boundary-tag block coalescing.

---

## 7. VFS Mounts, Configs, and Localization Mapping

- **Mount Table**:
  - `config` -> `data/configs/` (`engine.cfg`, `audio.cfg`, `physics.cfg`, `renderer.cfg`, `input_bindings.cfg`, `memory.cfg`, `user.cfg`)
  - `locales` -> `data/locales/` (`locale_manifest.cfg`, `en-US.loc`, `tr-TR.loc`)
  - `assets` -> `data/assets/` (textures, sounds, models, atlases, tilemaps, fonts)
  - `scenes` -> `data/scenes/` (`vertical_slice_2d.scene`, `vertical_slice_3d.scene`)
  - `user` -> `data/user/` (save states, user overrides)
- **URI Format**: Logical URI `@scheme://relative/path` validated by `vfs_path_parse_uri`.
- **Mount API Invariant**: Plain scheme string passed to `vfs_context_mount` (`"config"` not `"@config"`).
- **Config Store**: Hierarchical dot-separated keys (`engine.window.width`), typed values (`int64`, `float64`, `bool`, `string`, `tuple`, `array`).
- **I18N**: Keyed by `LOCALE_KEY_*` constants, UTF-8 validated, plural category evaluation (`one`, `other`).

---

## 8. ECS Components, RHI Passes, and Physics Pipeline

- **Component Registry**:
  - `Transform3D`: Position (`Vec3`), Rotation (`Quat`), Scale (`Vec3`).
  - `Sprite2DComponent`: Texture handle, UV min/max (`Vec2`), size (`Vec2`), color (`Vec4`), layer, z-order.
  - `StaticMesh3DComponent`: Mesh asset ID (`uint32_t`), material ID (`uint32_t`), shadow casting flag.
  - `CameraComponent`: Orthographic/Perspective, FOV/ortho size, near, far, aspect ratio.
  - `Light3DComponent`: Directional/Point/Spot, color (`Vec3`), intensity, attenuation range.
  - `RigidBody2D` / `Collider2D`: Dynamic/Static/Kinematic, mass, friction, restitution, Circle/Box/Capsule shapes.
  - `RigidBody3D` / `Collider3D`: 3D linear/angular velocity, inertia tensor, Sphere/Box/Capsule colliders.
- **Render Passes & Shaders**:
  - 2D: `SpriteBatchPass` (instanced quads, texture sort), `TilemapPass` (chunked culling), `Debug2DPass`.
  - 3D: `ShadowDepthPass` (depth map), `ForwardLitPass` (PBR ambient/dir/point), `SkyboxPass`, `Debug3DPass`.
  - Shaders (`data/shaders/`): `sprite_batch`, `shadow_depth`, `mesh_forward_pbr`, `skybox`.
- **Physics Simulation**:
  - 2D: Uniform spatial hash broadphase, SAT/Circle narrowphase, sequential impulse solver.
  - 3D: Dynamic BVH broadphase, GJK/EPA/primitive narrowphase, constraint solver.

---

## 9. Audio, UI, and Asset Architecture

- **Audio Specs**: 48,000 Hz, 32-bit float stereo; 3D inverse-distance attenuation rolloff, multi-bus mixer.
- **UI System**: Anchor-based layout with min/max bounds; UTF-8 text shaper with Turkish glyph coverage; batch quad render.
- **Asset Pipeline**: 10 binary format loaders (`texture`, `atlas`, `shader`, `wav`, `tilemap`, `mesh_3d`, `font`, `material`, `scene`, `package`).
- **Scene Graph**: Transform hierarchies, component serialization, slot-map entity persistence.
- **Telemetry & Debug**: Ring-buffer frame timings, profiler HUD overlay, bit-exact replay stream serialization.

---

## 10. Test Framework and Verification Fixtures

- **Test Architecture**: 255 suites, 651 cases, 589,898 assertions with zero leaks across all nominal and failure paths, plus 12 headless C# Editor self-test suites (`GameEngine.Editor.exe --self-test`).
- **3D Engine & Editor Optimization**: Frozen `SolidColorBrush` cache (`Mesh3DRenderer.GetBrush`), outward-normal backface culling, Sutherland-Hodgman near-plane triangle and grid clipping (`stackalloc Vector3[4]`), 2D screen-bounds frustum culling, `DispatcherPriority.Background` game loop with `Stopwatch` delta timing, zero grounded `PositionY` property-change churn, proportional 3D pan/orbit & mouse-capture look, stale `NativeHandle` crash immunity (`HostSyncService`), and C17 `world_2d_cleanup` / `world_3d_cleanup` active-slot and configuration preservation.
- **Core Fixtures**:
  - `fixture_memory_run_oom_sweep`: Injects incremental synthetic OOM and verifies 100% cleanup with zero active bytes.
  - `fixture_clock_create_mock`: Monotonic mock time source with microsecond stepping.
  - `fixture_vfs_create_mock`: In-memory isolated virtual filesystem with mock mount tables.
  - `fixture_rhi_create_mock`: Headless mock GPU device recording calls without hardware dependency.

---

## 11. Constitutional Invariants and Maintenance Protocol

- **Zero Comments**: Absolute prohibition of `//`, `/*`, `*/`, `#` comments in scripts, or HTML comments in Markdown.
- **300-Line Ceiling**: Every `.c`, `.h`, `.md`, `.cmake`, or `.ps1` file must be `<= 300` physical lines.
- **1:1 Pairing**: Every `.c` file has an identically named `.h` file in the same directory (except `src/main.c`).
- **1:1 Test Mirror**: Every `src/<domain>/<module>.c` must have `tests/<domain>/test_<module>.c` and `.h`.
- **Zero Magic Literals**: All numbers, strings, and masks live in `*_defs.h` via `#define` or `enum`.
- **Allocator Injection**: Zero direct OS heap calls (`malloc`/`free`) outside `os_memory_backend.c`.
- **SDL3 Isolation**: `<SDL3/...>` only allowed in `backend_sdl3` and `backend_sdl_gpu` folders.
- **Dimension Agnosticism**: Core interfaces remain 3D-ready (`Vec3`, `Quat`, `Mat4`, `Ray3`, `RhiDevice`).
- **Maintenance Protocol**: Read `PROJECT_MEMORY.md` at turn kickoff; update metrics, tables, and invariants before committing; never bypass compliance or leave dirty Git tree.