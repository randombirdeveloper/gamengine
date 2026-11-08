# Game Engine Project Memory Bank

## 1. Productization Roadmap and Active Status

- Unification Target: Single authority across engine, WPF editor, and game runtime. Deliver Windows x64 standalone 20-30 min HospitalFPS vertical slice.
- Active Master Roadmap: `docs/plan/00_master_roadmap_and_roles.md`
- Active Phases:
  - Phase A: Runtime Project and Scene Foundation (`docs/plan/01_runtime_project_scene_foundation.md`) [COMPLETED]
  - Phase B: WPF Editor Single Runtime (`docs/plan/02_editor_single_runtime.md`) [COMPLETED]
  - Phase C: Packaging, Save and Crash Reliability (`docs/plan/03_packaging_save_crash_reliability.md`) [COMPLETED]
  - Phase D: HospitalFPS Vertical Slice Flow (`docs/plan/04_hospitalfps_vertical_slice.md`) [COMPLETED]
  - Phase E: Combat, AI and Presentation Polish (`docs/plan/05_fps_combat_ai_presentation.md`) [COMPLETED]
  - Phase F: Performance, Testing and Release (`docs/plan/06_performance_testing_release.md`) [COMPLETED]
  - Phase G: Horror Atmosphere, Tactical Gear and Building (`docs/plan/07_horror_atmosphere_gear_and_building.md`) [COMPLETED]
  - Phases H-O: Complete Architectural Unification (`docs/plan/00_master_roadmap_and_roles.md`, M8-M15) [COMPLETED]
- Current Verified State:
  - Canonical Project Manifest Schema v3 unified across engine C and editor C# with deterministic v1->v2->v3 migration and independent validation.
  - Project-rooted VFS mounts operational via `engine_app --project <root> [--scene <vfs-uri>]` with read-only `@engine://` mount.
  - Game Module Dynamic ABI v3 implemented with `EngineGameModuleDescriptor` validation prior to instance creation, full 15-method lifecycle sequence (`query`, `create`, `initialize`, `load_scene`, `handle_event`, `fixed_update`, `render_extract`, `render`, `resize`, `focus_changed`, `save_state`, `load_state`, `query_capability`, `shutdown`, `destroy`), guaranteed instance cleanup before DLL unload, and single runtime authority in `EngineGameRuntime`.
  - Canonical Scene System Schema v3 implemented with `SceneMigrationRegistry` (v1/v2 to v3 deterministic migration), `SceneValidationReport` (error/warning reporting), `SceneOpaqueComponentStore` (lossless unknown component preservation roundtrip), and `SceneJsonWriter` with atomic VFS backup and strict validation.
  - Host ABI v2 implemented with `HOST_ABI_VERSION` 20000, unexported internal engine isolation in `host_internal`, dynamic reflection registration, project open/close, change polling, input event submission, raycast picking, entity duplication/reparenting, and scene validation.
  - WPF Editor established as single official runtime authority with C# partial projection classes strictly under 300 lines; native `engine_editor.exe` target and the `EditorApp`/`EditorMain`/`EditorOverlay` shell removed in favor of the headless `engine_editor` library. Runtime no longer allocates, renders, or routes Tab/F1 input to a legacy editor; the obsolete `--editor` flag and overlay accessor are removed.
  - FPS settings input is routed through `fps_input_settings`: mouse tab/row/footer hit testing in canvas coordinates, Tab/Shift+Tab navigation, keyboard and mouse binding capture with Escape cancellation, controls paging, and Apply/Save dispatch to display/audio/locale/FOV. `fps_ui_settings_layout` keeps all control rows above the footer on smaller canvases. Escape returns to the originating menu without unpausing.
  - Market input is processed during gameplay via the rebindable `FPS_INPUT_SHOP` action; the shop remains active across render frames and B/rebound key, Escape, or Back resumes gameplay without toggling pause twice. Pause-menu Controls opens the settings Controls tab with the shared Apply/Save footer. Settings tab, footer, and capture labels resolve existing locale catalog keys on every draw; menu rendering omits gameplay HUD widgets to reserve capacity for controls/footer text and fits labels to their button rectangles. Real production font tests verify Turkish/English switching and visible save glyphs.
  - Responsive illustrated market: `fps_ui_shop_view` shares responsive card geometry with hit testing, uses four columns on wide windows and two on portrait windows, groups weapons/ammunition/armor/medical supplies, shows all eleven generated item textures and complete prices, supports adjacent-card keyboard navigation, and preserves purchase selection. Focusable GPU windows start paused on the landing page with the manifest-loaded hospital background and save discovery; benchmark/headless startup remains direct. Main loop honors the menu exit request. GPU view owns and releases all frontend textures, including partial-init rollback. Snapshot variant 10 exports the shop while restoring prior menu state; previews are under `docs/screenshots/hospital-*.png`. Asset import and architecture are documented in `docs/architecture/14_fps_frontend_and_market.md`.
  - Modern tactical interface unifies landing/pause/save/end screens (`fps_ui_frontend`), settings, market, and HUD around validated runtime palette tokens (`fps_ui_palette`, `fps_ui.cfg`). High-resolution 64px/2048px font atlases use a separate linear UI sampler. Settings have localized labels, draggable audio/FOV sliders, binding page counts, save status, and persistent FPS preference; pause exposes saving and slot navigation loads real metadata. `fps_ui_hud_pass` assembles health/weapon/stat widgets and performance data without per-frame heap allocations; frozen UI cache and changing FPS telemetry have separate allocation/cache assertions. Supplemental locale catalogs merge via optional manifest URIs with fallback and OOM cleanup tests. Snapshots 10-16 cover market, pause, settings, controls, slots, audio, and graphics. Architecture and previews: `docs/architecture/15_modern_fps_interface.md`, `docs/screenshots/hospital-*.png`.
  - Controls fully rebindable with atomic config persistence in `@user://input_bindings.cfg`.
  - Versioned save and checkpoint system (`GameSaveManager`) with FIPS 180-4 SHA-256 integrity, atomic write via VFS, and `.bak` corruption recovery.
  - Zero-heap crash handler (`CrashContext`) capturing circular log (256), input (128), and event (128) ring buffers with username/path sanitization and diagnostic reports.
  - Semantic deterministic input replay (`ReplaySemanticStream`) with environment hash validation (project, module, scene, config) and frame sync checkpoints.
  - Staging-based packaging pipeline (`scripts/package_hospital_fps.ps1`, `BuildService.cs`) isolating runtime binaries (`HospitalFPS.exe`, `engine.dll`, `example_fps.dll`, `SDL3.dll`, manifest, data) with zero Dungeon leakage and automated smoke verification.
  - HospitalFPS Vertical Slice Flow implemented across all 7 sections (Entrance, Reception, Ward, Service, OR Approach, Theater Finale, Evacuation Courtyard) with `FpsObjectiveManager`, `FpsEncounter`, `FpsTutorial`, and `FpsProgression`.
  - Combat, AI, and Presentation Polish implemented: `fps_physical_carrying` (World/Focused/PickingUp/Carried/Throwing state machine with volumetric drop overlap and kinetic impact damage), `fps_weapon_inspect` (Idle/Windup/Spin/Catch/Recover trick with fire/reload/swap/damage/sprint interrupts and zero-drift base tracking), and `fps_ai_perception` (horizontal/vertical FOV cone, LOS raycast occlusion, memory timer, acoustic obstruction damping, and 11-state behavior loop).
  - Performance, soak testing, and standalone release verified: clean packaging to `dist/HospitalFPS` (`HospitalFPS.exe`, `engine.dll`, `example_fps.dll`, `SDL3.dll`, manifest, data) with zero Dungeon leakage, automated smoke runs, 1200-frame soak tests with zero heap allocations in steady-state loop, and complete verification across all 7 test pyramid tiers.
  - HospitalFPS Overhaul Milestones M1-M11 [ALL GOALS COMPLETE]: Tabbed settings screen, performance overlay, Landing Page with AI outbreak art, 3-slot save system, in-game Shop ('B'), blue HUD armor bar with absorption, monster economy rewards and scaling, Card HUD with high-res vector icons, crisp vector weapon thumbnails, expanded 120px minimap with architectural floorplan (`fps_minimap_floorplan`), sniper scope reticle (`fps_scope_reticle`), room light switches (`fps_room_light`), noise field accumulator (`fps_noise_field`), monster dark blindness with rapid gunfire noise frenzy (+50% sprint, +40% damage), binoculars with realistic thermal scope vision (`fps_binoculars`, `fps_thermal_pass`, cooked `fps_binoculars.mesh3d` model, White-Hot / Black-Hot modes, 1x/2x/4x/8x zoom, realistic lens mask and telemetry), audio overhaul replacing alien synth SFX with authentic visceral zombie vocalization (growl, attack lunge/jaw snap, kinetic flesh impact thud) and royalty-free ambient horror background music loop (`sfx_hospital_ambience.wav`, `cook_fps_horror_audio.py`, CC0 provenance record), and standalone production release verified in `dist/HospitalFPS` with zero Dungeon leakage.
  - Settings/editor cleanup verified with debug and `ninja-asan-ubsan` preset tests; this MinGW toolchain uses UBSan trap instrumentation. WPF Debug build and editor self-tests pass; existing HospitalFPS runtime binaries and the WPF launch directory are refreshed while preserving distribution data.
  - Walking/HUD reliability and binocular integration: optional minimap/enemy-bar groups roll back on widget-capacity exhaustion after critical HUD and FPS widgets, preventing a crowded view from terminating the runtime. Minimap floorplan failures propagate to that boundary. The maximum enemy-bar regression fails before the fix and passes afterward; reload-progress assertions locate their panel by appearance/geometry instead of draw order. `FpsGame` initializes/restarts binoculars, fixed-step Q/N/X inputs drive equip/stow, polarity and zoom, snapshots carry optics state, and binoculars suppress conflicting weapon actions. `fps_gpu_camera` owns camera matrices and binocular magnification; GPU weapon drawing hides the viewmodel while the thermal optics/reticle HUD is active. Debug and sanitizer preset suites pass (1,333 cases); a 3,600-frame production GPU walking/interaction route exits successfully with zero steady-state allocation telemetry. The Windows MinGW sanitizer preset remains UBSan trap instrumentation as recorded above.
  - Phase G (Horror Atmosphere, Tactical Gear and Building, plan in `docs/plan/07_horror_atmosphere_gear_and_building.md`) [COMPLETED]: G1 pause-menu Exit entry (FPS_MENU_ACTION_EXIT_GAME); G2 audio overhaul & comfort pass (cook_fps_horror_audio.py, soften_fps_audio.py); G3 room light switches wired with focus toggle, dark room perception, ambient attenuation; G4 thermal optics heat target boxes and telemetry; G5 authentic entrance room doors cooked into hospital_door.mesh3d and hospital_door.tex; G6 horror blood graffiti decals (cook_fps_graffiti.py 2048x2048 RGBA atlas fps_graffiti_atlas.tex, fps_graffiti placement avoiding doors, GPU decal rendering); G7 behind-the-player jump scare director (fps_scare_director state machine: Idle, Armed, Triggered, Cooldown, eligibility checks, behind-the-player crawler spawn, camera flinch, audio cue, and reduced_scares accessibility setting in general settings store); G8 & G9 market throwables (hand grenade, flashbang, smoke grenade) with carry limits, smoke LOS occlusion, wall bounce, and self-damage; G10 Fortnite-style breakable wall building on cube throw (fps_build_wall) with 3 crack stages, raycasting, dynamic collision resolution, breach/explosion/firearm damage, and GPU instanced rendering. All goals 100% complete and verified.
  - Room light switches mount flush to the nearest real room wall segment beside the doorway, use wall-aligned half extents shared by GPU transforms and culling, and retain their position when doors open. Mounting validates wall size and propagates invalid geometry through game restart. Regression coverage checks all eight rooms, door independence, and rejected geometry.
  - Thermal optics use dedicated depth-tested static/skinned GPU pipelines and per-surface normalized heat, preserving animated silhouettes and texture/normal detail. N cycles White Hot, Black Hot, Green Hot, Red Hot and Iron palettes; masked optics show localized palette labels, zoom and battery. HUD heat rectangles and the opaque status block are removed. Validated cold/live/dead heat values load from `fps_renderer.cfg`; `fps_gpu_material` owns shared mesh submission and material selection. Snapshot variants 17-21 capture palettes and 22-23 capture switches; previews live under `docs/screenshots/hospital-*.png`.
  - Light switches have wall-mounted cases and illuminated rockers; `fps_interaction_actions` connects focus, wall/door LOS, edge-triggered E toggles and sound feedback to the existing localized tooltip. Surface query local bounds now use half extents, matching rendered walls and preventing invisible oversized raycast blockers. End-to-end interaction tests cover toggling, held input and occlusion.
  - Ceiling fixtures now provide per-fragment room lighting through depth-tested static/skinned/decal pipelines (`fps_gpu_lighting`, shared `fps_room_lighting.glsl`). Room membership is resolved from the visible surface side, so overlapping room geometry and doors cannot retain unrelated room tints. Switching off produces exact zero illumination across room surfaces, props, monsters and the viewmodel; thermal optics remain independent. Fixture dimensions and point-light response load from validated renderer configuration.
  - `fps_ceiling_light` owns ceiling placement, nearest/occluded hitscan interception and permanent fixture breakage. One firearm hit destroys the room lamp, forces zero light and prevents switch reactivation; neighboring room lights remain intact. Broken state persists in existing slot light-mask upper bits and checkpoint destroyed-obstacle IDs without changing either save layout. Snapshot variants 24/25 and `docs/screenshots/hospital-ceiling-light-*.png` show intact/broken fixtures; `docs/validation/ceiling_light_visuals.json` records GPU darkness pixel measurements.
  - Eliminated black striping, Z-fighting, decal buffer corruption, and light-leak artifacts across the FPS renderer and assets: `fps_lit.frag.glsl` evaluates `dFdx`/`dFdy` in uniform control flow and uses `surface_color.a > 1.5` for emissive lamp panels (`FPS_GPU_LAMP_EMISSIVE_ALPHA = 2.0f`) so perspective-interpolated `1.0f` alpha rounding (`1.00000012f`) on near-clipped floor/ceiling triangles never triggers unlit scanline stripes or quad-partner derivative `NaN` blackouts; `fps_gpu_view_defs.h` and `fps_gpu_mesh_assets.c` upload a 24-vertex cube with explicit per-face outward normals and expand `decal_vb`/`decal_ib` for both graffiti and impact decals; `decal_pass` and `fps_gpu_frame.c` partition graffiti and impact decal buffer offsets and push `lighting_uniforms` to `lit_decal_pipeline`; `fps_gpu_draw.c` and `fps_gpu_lighting.c` resolve watertight room wall/floor/ceiling/lamp/switch bounds with zero doorway floor/ceiling gaps or corner Z-fighting; `fps_graffiti.c`, `fps_game_lifecycle.c`, `fps_game_module_bootstrap.c`, and `fps_game_module.c` orient wall decals right-side-up at `0.203f` and synchronize `is_turkish` with active `i18n` locale; vertex/fragment shaders guard `normalize` inside the argument (`normalize(len > eps ? v : fallback)`) against SPIR-V `OpSelect` `NaN` propagation; and `prepare_fps_doors.py` cooks a watertight paneled `hospital_door.mesh3d` and UV-separated `hospital_door.tex`.
  - Tactical building and dark hearing: right-click uses the same pitched, collision-validated placement query as the thin cyan/red GPU preview, consumes one cube, and suppresses ADS until release. V throwing remains available. `fps_build_fragments` adds per-hit chipped geometry, crack gaps and timed gravity-driven collapse in GPU/software views; intact GPU walls keep one draw. Spatial wall queries, item action dispatch and game aim were split into paired modules with mirrored tests.
  - Dark monsters ignore footsteps and isolated gunshots. Validated `fps_interactions.cfg` tactical settings require three shots with gaps <= 0.45 seconds, limit hearing by distance/obstruction, offset unclear sound targets, and expire searches after four seconds. Heard locations drive fast navigation without tracking the moving player; proximity attacks retain LOS/cooldown checks. Frenzy neither restores dark vision nor increases runtime attack damage. Snapshot variants 26-28 cover preview, damage and collapse.
  - Tutorial HUD prompts (`fps.tutorial.move`, `fps.tutorial.interact`, `fps.tutorial.pickup`, `fps.tutorial.reload`, `fps.tutorial.flash`, `fps.tutorial.grenade`, `fps.tutorial.throw`, `fps.tutorial.checkpoint`) resolve localized `en-US` and `tr-TR` strings from `frontend.en-US.loc` and `frontend.tr-TR.loc` via `i18n_get_text_by_key` in `fps_ui_hud_widgets_build_tooltip`, render centered across the full inner width of `tooltip_rect` without keycap clipping, preserve specific pickup/cube tutorial prompts during `fps_interaction_actions` pickup dispatch, and dismiss cleanly when throwing/placing an item or repeating the tutorial action.
  - `fps_save_slot_state` preserves the version-4 binary wall layout (36-byte wall, 584-byte manager) using explicit saved POD fields. Save/load keeps live tuning, discards transient fracture timers and aim latches, and retains SHA-256/backup behavior; layout and roundtrip regressions cover compatibility. Debug and MinGW sanitizer presets, GPU snapshots 26-28, a 360-frame interaction route and the refreshed standalone smoke run pass.
  - Active test suite passes 1,366/1,366 tests across 467 suites in 3 runners (731 engine, 93 dungeon, 542 fps) with 0 memory leaks and 0 compliance violations.
  - Phases H through O Complete Architectural Unification [COMPLETED]:
    - Phase H: Wired all 14 isolated HospitalFPS subsystems (`fps_progression`, `fps_objective`, `fps_encounter`, `fps_tutorial`, `fps_ai_perception`, `fps_noise_field`, `fps_monster_scaling`, `fps_aim_modifiers`, `fps_aim_tuning`, `fps_viewmodel_ads`, `fps_weapon_inspect`, `fps_physical_carrying`, `fps_audio`, `fps_ui_ink_bounds`) into live gameplay, HUD, weapon pose, and audio playback; connected `FPS_INPUT_THROW_SMOKE`, `FPS_INPUT_SLOT4..6`, `FPS_INPUT_MAP_TOGGLE`, and `FPS_INPUT_FLASHLIGHT`; integrated `fps_build_wall_raycast` across throwable collision, explosion/flashbang LOS, and all chasing/attacking monsters breaching `FpsBuildWall` (using OBB surface distance and frenzy-scaled damage) with attack cooldown resets.
    - Phase I: Implemented 3D smoke cloud and build-wall rendering (`fps_gpu_draw_items.c` with raycast-clamped ghost build-wall placement preview when carrying a cube, and CPU fallback `fps_view.c`), screen-space smoke overlay, distinct smoke projectile material, and `FPS_AUDIO_EVENT_SMOKE_DEPLOY`; added player tactical flashlight spot-cone contribution in `fps_room_lighting.glsl` and `fps_gpu_lighting.c` interacting with dark-room monster detection; activated `RenderGraph` and `RenderExtractSystem` across all 2D/3D engine passes (`ShadowDepthPass`, `ForwardLitPass`, `SkyboxPass`, `SpriteBatchPass`, `TilemapPass`, `Debug3DPass`, `FramebufferPresentPass`) and forwarded `PLATFORM_EVENT_WINDOW_RESIZED` to `engine_game_runtime_resize`.
    - Phase J: Wired 3D spatial listener/emitter audio (`audio_engine_set_listener`, `audio_engine_play_spatial`) in `fps_game_module_presentation.c` and `fps_audio_playback.c` with detonation world positions and `AUDIO_BUS_MUSIC` routing for ambience; upgraded `src/audio/audio_mixer.c` with fractional pitch resampling, click-free gain ramping, and acoustic occlusion one-pole low-pass filtering.
    - Phase K: Upgraded `fps_save_slots.c` to persist armor, equipment, credits, throwable counts, active build walls, weapon pickups, binoculars, live monsters, `wave_spawned_mask`, progression, and localized room names; wired real stage timings, RHI draw/primitive counters, `TrackingAllocator` memory metrics, `CrashContext`, `ReplayRecorder`/`ReplayPlayer`/`ReplaySemanticStream`, and `ProfilerOverlay` into `src/core/engine_app.c`.
    - Phase L: Connected `scene_json_loader` and `scene_json_writer` to serialize/deserialize reflected ECS components and `SceneHierarchy` parent links (`parent_id`) and routed `.json` saves in `host_scene_save` through `scene_json_writer_save_vfs`; upgraded 3D physics (`narrowphase_3d.c` with exact 6-slab + Voronoi segment-to-OBB closest point solver, `solver_3d.c`, `world_3d.c`) with Capsule/OBB/rotation support, angular velocity integration, and dynamic BVH refitting; connected `ScriptContext` to `BlueprintCompiler` and `BlueprintVm`.
    - Phase M: Wired all 7 Dungeon Crawler subsystems (`dungeon_armor`, `dungeon_bow`, `dungeon_chest`, `dungeon_loot`, `dungeon_wall`, `dungeon_save`, `dungeon_renderer`) into `dungeon_game.c` and `dungeon_game_module.c`.
    - Phase N: Connected `EngineGameRuntime`, 2D+3D physics body counts, `EditorPicker` raycast picking (`host_pick`), and `EditorGrid`/`EditorGizmo`/`EditorCameraController` into `src/host/`; updated WPF `HostSyncService.cs` and `SceneSerializer.cs` for 3D physics, parent hierarchy, and Schema v3; expanded `verify_compliance.ps1` to audit `examples/fps/`, `examples/dungeon/`, and `.py` scripts with zero magic-literal or pairing exemptions.
    - Phase O: Implemented `JobSystem` (`src/core/job_system.h` / `.c` and `tests/core/test_job_system.h` / `.c`) for multi-worker job submission and parallel batch dispatch, and expanded `cmake/engine_ui_shaders.cmake` (`shader_verify`) to compile all core 2D/3D/UI shaders (`mesh_forward_pbr`, `shadow_depth`, `skybox`, `sprite_batch`, `ui_batch`, `decal`) to SPIR-V.
  - Crimson Ward Horror & Performance Overhaul: Replaced legacy `"Aether Game Engine"` / `"Aether Studio"` window/landing/overlay/editor titles and manifest branding with `"CRIMSON WARD: HOSPITAL OUTBREAK"` (`"KIZIL KOĞUŞ: HASTANE SALGINI"` in `tr-TR.loc` and `frontend.*.loc`, applying CLI `--locale` before resolving `win_cfg.title_utf8` in `engine_app.c`, and `"Crimson Ward Studio"` across `MainWindow.xaml`, `MainWindow.xaml.cs`, `BuildResultDialog.xaml`, `BuildSettingsDialog.xaml`, `BuildSettingsDialog.xaml.cs`, `NewProjectDialog.xaml`, and `editor_view_defs.h`) and attached both a compiled Win32 PE resource icon (`data/assets/icons/crimson_ward.rc` + `crimson_ward.ico` via CMake `RC` and `<ApplicationIcon>` in `GameEngine.Editor.csproj`) and a runtime 64x64 RGBA32 bloody horror FPS crosshair icon (`sdl3_apply_window_icon` via `SDL_SetWindowIcon` with transparent outer corners, crimson disc, reticle gap, and multi-pixel blood drips) on window creation; eliminated per-tick collision, raycast, and skeletal animation FPS drops via room AABB broadphase culling in `fps_hospital.c`, `fps_hospital_motion.c`, and `fps_surface_query.c`, deduplicated `is_world_ray_occluded` raycasts + out-of-range idle/patrol LOS skipping in `fps_monster_world.c`, and pre-animation coarse frustum culling (`2x body_height` conservative bounds + early skip of completed death clips) + room/lamp frustum culling in `fps_gpu_draw.c` and `fps_gpu_lighting.c`; enabled procedural attack windup/lunge, hit recoil, and shambling chase postures across all monster kinds in `fps_monster_anim_procedural.c` and `fps_character_animation.c`, physical forward lunge from the first frame of attack windup in `fps_monster.c`, and pitch-clamped camera kick/flinch + decaying crimson blood vignette in `fps_monster_simulation.c` and `fps_ui_hud_pass.c` (plus lunge, knockback, jump-scare ambush, and crimson flash parity in the WPF 3D simulation fallback); expanded hospital rooms via `fps.level.room_extents = (14.0, 4.5, 10.0)` (`28m x 20m x 9m` per room, `4.5m`-tall doorway leaves in `fps_scene_bindings.c` / `fps_hinged_object.c` / `fps_hand_interaction.c`, synchronized doorway positions/orientations in `FpsShooterBuilder.cs` and regenerated `data/scenes/fps_shooter_polygon.scene` / `data/scenes/editor_autosave.scene`, idempotent `load_into_world` in `fps_scene_json.c` that despawns prior interactables and preserves default hospital gurneys/vending machines when scenes only add training targets and doors, distinct `FPS_HOSPITAL_PROP_TRAINING_TARGET` model kind in `fps_hospital_defs.h` / `fps_scene_bindings.c` with `TrainingTarget` exclusion in `fps_surface_query.c` and `fps_interaction_focus.c` so `PolygonTarget_30m_SniperC` never spawns a phantom medical fridge surface or steals fridge interaction focus, 38 initial monsters + multi-unit boss+escort waves, and preserved reed walls across `fps_game_module_bind_scene_json`); upgraded `fps_scare_director.c` with faster arm/cooldown cadence (`4.5s` / `18.0s`), swept wall/corner behind-spawn clearance (`fps_hospital_resolve_movement` across 6 rear/diagonal/flank candidates), player-room `LIGHT_CUT` resolution, nearest-open-door `DOOR_SLAM`, varied ambush archetypes (`CRAWLER`, `MUTANT`, `ZOMBIE`), alternating flinch yaw, and finished-corpse slot recycling; and reconfigured/refreshed all debug, release (`cmake --preset ninja-release`), WPF editor, and standalone packaged distributions (`dist/HospitalFPS`, `build/fps-playable`, `dist/GameBuild`, `NewGame/dist/Windows`, `projects/NewGame/dist/Windows`, `bin/editor`) with writable `data/user` directories and strict scene isolation.

## 2. Toolchain, Presets, and Operational Commands

- Toolchain: MinGW-w64 GCC 15.2.0 (`x86_64-w64-mingw32`, POSIX threads, UCRT).
- Build Tools: Ninja 1.13.2, CMake 3.26+ at `C:\Program Files\CMake\bin`.
- SDL3 Distribution: Binary distribution fetched via CMake `_deps/sdl3_mingw_prebuilt-src`.
- Defined Presets (`CMakePresets.json`):
  - `ninja-debug`: Debug symbols (`-g`), assertions active, sanitizers off.
  - `ninja-asan-ubsan`: AddressSanitizer and UndefinedBehaviorSanitizer enabled.
  - `ninja-headless-ci`: Automated test suite in headless mode.
  - `ninja-release`: Release optimizations (`-O3`), IPO/LTO active.
- Operational Commands:
  - Build: `ninja -C build/ninja-debug`
  - Run All Tests: `ctest --test-dir build/ninja-debug --output-on-failure`
  - Direct Test Binary: `.\build\ninja-debug\engine_test_runner.exe`
  - Suite Filter: `.\build\ninja-debug\engine_test_runner.exe --suite <name>`
  - Packaging: `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/package_hospital_fps.ps1`
  - Compliance Gate: `powershell -NoProfile -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`

## 3. Subsystem Domain Topology (25 Engine Domains + 2 Game Modules)

| Domain | C/H | Primary Structs | Architectural Responsibility |
| :--- | :--- | :--- | :--- |
| `src/core` | 17/36 | `EngineApp`, `ClockSource`, `TimeAccumulator`, `JobSystem`, `StringView`, `EngineAppPacer`, `GameModule`, `Sha256Context` | App bootstrap, lifecycle, fixed time loop (60Hz), multi-worker job dispatch, monotonic clocks, DLL game module registry, SHA-256 |
| `src/memory` | 8/9 | `Allocator`, `OsMemoryBackend`, `TrackingAllocator`, `LinearArena`, `FrameArena`, `PoolAllocator`, `FreelistAllocator` | Zero direct OS heap calls, per-frame O(1) reset, OOM test sweeps |
| `src/containers` | 6/12 | `Handle`, `DenseArray`, `SlotMap`, `HashTable`, `StringIntern`, `RingBuffer` | Generational indexing (32b index / 24b gen / 8b type), Robin Hood hashing |
| `src/math` | 12/14 | `Vec2/3/4`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `Transform3D`, `Transform2D` | Unified SIMD/scalar math, TRS matrices, raycasts, bounding volumes |
| `src/log` | 3/4 | `LogContext`, `LogSinkMemory`, `LogSinkVfs` | Severity routing, buffered thread-safe sinks, zero heap per log |
| `src/vfs` | 7/8 | `VfsContext`, `VfsPath`, `VfsBackendOs`, `VfsBackendMock`, `VfsBackendArchive` | Virtual mount dispatch (`@config`, `@locales`, `@assets`, `@scenes`, `@user`) |
| `src/config` | 6/8 | `ConfigStore`, `ConfigLexer`, `ConfigParser`, `ConfigSchema`, `ConfigWatcher` | Typed configuration store (bool, int64, float64, str, tuple, arr), hot reload |
| `src/i18n` | 6/7 | `I18nContext`, `I18nCatalog`, `I18nManifest`, `I18nFormatter`, `I18nUtf8` | UTF-8 validator, locale lookup (`en-US`, `tr-TR`), plural categories |
| `src/platform` | 8/10 | `PlatformWindow`, `PlatformBackendVTable`, `Sdl3PlatformBackend`, `MockPlatformBackend` | Abstract windowing, DPI, event pump, headless mocks |
| `src/input` | 6/8 | `InputManager`, `InputActionMap`, `InputDeviceState`, `InputBindingLoader` | Action chord mapping, analog deadzones, multi-device input state |
| `src/audio` | 7/9 | `AudioEngine`, `AudioMixer`, `AudioSpatial3D`, `Sdl3AudioBackend`, `MockAudioBackend` | 3D spatial attenuation (rolloff models), bus mixing, stream output |
| `src/renderer` | 54/79 | `RhiDevice`, `RenderGraph`, `RenderQueue`, `CameraSystem`, `MaterialCache`, `Sw3dTarget`, `Sw3dRaster`, passes | RHI isolation, SDL_GPU pipelines, 2D sprite/tilemap, 3D shadow/PBR, sw3d near-plane clipping rasterizer |
| `src/ui` | 8/12 | `UiWidgetTree`, `UiLayout`, `UiTextShaper`, `UiRenderPass` | Flex/anchor layout, font glyph shaping, Turkish Unicode, batch draw |
| `src/physics` | 13/17 | `World2D`, `World3D`, `PhysicsEcsBridge`, `Collider2D/3D`, `BroadphaseGrid2D/BVH3D` | 2D/3D dual simulation, collision matrix, raycasts, impulse solvers |
| `src/ecs` | 7/9 | `EcsWorld`, `EcsSparseSet`, `EcsEntityPool`, `EcsQuery`, `EcsScheduler`, `TransformSystem` | Cache-friendly archetype/sparse-set ECS, deferred command buffers |
| `src/scene` | 13/23 | `SceneManager`, `SceneHierarchy`, `SceneSerializer`, `PropertyReflection`, `SceneCommands`, `SceneTemplate`, `SceneValidationReport`, `SceneOpaqueComponentStore`, `SceneMigrationRegistry`, `SceneJsonWriter` | Node trees, parent-child transforms, schema v3 JSON load/write, migration, opaque component preservation, validation |
| `src/assets` | 21/36 | `AssetRegistry`, `AssetManifest`, `AssetLoaderTable`, `AssetHotReloadWatcher`, 10 loaders | Async/sync loading, dependency resolution, ref counting, hot reload |
| `src/animation` | 5/11 | `AnimationPlayer`, `SkeletonPose`, `AnimationClip`, `ClipEventQueue`, `TwoBoneIkDesc` | Skeletal pose hierarchy, keyframe clip sampling, clip event dispatch, two-bone analytical IK |
| `src/debug` | 9/15 | `TelemetryTracker`, `ProfilerOverlay`, `ReplayRecorder`, `ReplayPlayer`, `CrashContext`, `ReplaySemanticStream` | Frame telemetry, HUD debug graph, bit-exact and semantic replay, zero-heap crash diagnostics |
| `src/editor` | 31/52 | `EditorContext`, `EditorHistory`, `EditorDockspace`, `EditorCamera`, `EditorGizmo`, `EditorPicker`, `EditorGrid`, panels | Viewport camera, transform gizmo, screen raycasting, adaptive grid, dockspace layout engine, hierarchy, inspector, console |
| `src/host` | 9/10 | `EngineHost`, `HostEntityRecord`, `HostFieldRecord`, `HostSelectionInfo`, `HostEngineSnapshot` | Host ABI v2 DLL boundary, reflection/entity/scene sync, offscreen RHI viewport, picking, play-mode runtime |
| `src/blueprint` | 5/7 | `BlueprintNode`, `BlueprintGraph`, `BlueprintCompiler`, `BlueprintVm` | Visual scripting node graph DAG, pin type checking, bytecode compilation, deterministic VM execution |
| `src/script` | 2/3 | `ScriptContext`, `ScriptBinding`, `ScriptDescriptor` | Embedded scripting runtime, memory tracking via custom Allocator, native reflection bridges |
| `src/gameplay` | 4/7 | `CharacterControllerState`, `InventoryContainer`, `GameSaveData`, `GameSaveManager` | Sprint controller, stamina dynamics, stackable slot inventory, versioned save/checkpoint with SHA-256 |
| `src/project` | 5/6 | `ProjectManifest`, `ProjectManager` | Project manifest schema v3 serialization/deserialization, multi-project workspace lifecycle |
| `examples/fps` | 141/251 | `FpsGame`, `FpsGpuView`, `FpsView`, `FpsObjectiveManager`, `FpsEncounter`, `FpsTutorial`, `FpsProgression`, `FpsBuildWallManager` | 3D HospitalFPS survival horror vertical slice, 7 sections, AI perception, thermal optics, throwables, breakable build walls |
| `examples/dungeon` | 32/55 | `DungeonGame`, `DungeonRenderer`, `DungeonSave`, `DungeonArmor`, `DungeonBow`, `DungeonChest`, `DungeonLoot`, `DungeonWall` | 2D procedural dungeon crawler module, 5-floor progression, combat, bow/arrows, chests, loot, armor, GPU sprite pass |

## 4. Canonical Core APIs and Types

- `EngineResult`: `ENGINE_RESULT_OK` (0), `ENGINE_RESULT_ERR_INVALID_ARGUMENT`, `ENGINE_RESULT_ERR_OUT_OF_MEMORY`, `ENGINE_RESULT_ERR_NOT_FOUND`, `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED`, `ENGINE_RESULT_ERR_IO_FAILURE`.
- `Allocator`: Injected pointer; functions `allocator_alloc`, `allocator_alloc_zeroed`, `allocator_realloc`, `allocator_free`.
- `StringView`: Non-owning view `{ const char *bytes; size_t length_bytes; }`; `string_view_from_cstr`, `string_view_from_parts`, `string_view_equals`, `string_view_slice`.
- `Handle`: 64-bit packed identifier (32-bit slot index, 24-bit generation, 8-bit resource type tag); `handle_is_valid`, `handle_pack_u64`, `handle_unpack_u64`.
- `Transform3D`: Unified spatial transform `{ Vec3 position; Quat rotation; Vec3 scale; }`; converts to `Mat4` via `mat4_trs(pos, rot, scale)`.
- `ComponentDescriptor`: `{ const char *name; size_t size; size_t alignment; }`; registered via `ecs_world_register_component`.

## 5. Runtime Execution and Frame Pipeline

- Monotonic Clocks and Pacing: `clock_source_now_ticks` computes high-resolution nanosecond delta time. `EngineAppPacer` enforces absolute drift-free frame targets.
- Frame Arena Reset: `frame_arena_begin_frame` resets transient scratch allocator in O(1) time.
- Event Dispatch: `platform_window_poll_events` drains window events into `InputManager` with input edge latching.
- Fixed Timestep Accumulator: `time_accumulator_consume` steps fixed physics ticks with substep budget and drop telemetry.
- Physics ECS Bridge: `physics_ecs_bridge_step_2d` and `step_3d` resolve collisions and update `Transform3D`.
- Transform Propagation: `ecs_transform_system_update` normalizes quaternions and cascades world matrices.
- Camera Updates: `camera_controller_2d_update` / `3d` updates view and projection matrices.
- Spatial Audio: `audio_engine_update` computes listener orientation and emitter attenuation.
- Render Extraction: `render_extract_system` extracts active sprites and meshes into `RenderQueue`.
- Render Graph Submission: Passes execute in DAG topological order, recording and submitting to `RhiDevice`.

## 6. Memory Model and Allocator Contracts

- `OsMemoryBackend`: Exclusive point of OS heap calls; manages aligned system allocations.
- `TrackingAllocator`: Monitors active bytes, peak watermark, allocation count; catches leaks and double frees.
- `FailingAllocator`: Injects synthetic OOM on exact N-th call for 100% deterministic failure testing.
- `LinearArena`: Scratch memory with fast pointer bump and checkpoint rollback.
- `FrameArena`: 2MB per-frame scratch memory reset at frame start; zero allocations in hot loop.
- `PoolAllocator`: Fixed-stride O(1) chunk allocation with 64-byte SIMD alignment.
- `FreelistAllocator`: Variable-size allocations with boundary-tag block coalescing.

## 7. VFS Mounts, Configs, and Localization Mapping

- Mount Table:
  - `config` -> `data/configs/`
  - `locales` -> `data/locales/`
  - `assets` -> `data/assets/`
  - `scenes` -> `data/scenes/`
  - `user` -> `data/user/`
- URI Format: Logical URI `@scheme://relative/path` validated by `vfs_path_parse_uri`.
- Mount API Invariant: Plain scheme string passed to `vfs_context_mount` (`"config"` not `"@config"`).
- Config Store: Hierarchical dot-separated keys, typed values (`int64`, `float64`, `bool`, `string`, `tuple`, `array`).
- I18N: Keyed by `LOCALE_KEY_*` constants, UTF-8 validated, plural category evaluation (`one`, `other`).

## 8. ECS Components, RHI Passes, and Physics Pipeline

- Component Registry: `Transform3D`, `Sprite2DComponent`, `StaticMesh3DComponent`, `CameraComponent`, `Light3DComponent`, `RigidBody2D`, `Collider2D`, `RigidBody3D`, `Collider3D`.
- Render Passes and Shaders:
  - 2D: `SpriteBatchPass`, `TilemapPass`, `Debug2DPass`.
  - 3D: `ShadowDepthPass`, `ForwardLitPass`, `SkyboxPass`, `Debug3DPass`.
  - Software 3D (`sw3d`): Sutherland-Hodgman near-plane clipping (`sw3d_clip`), perspective-correct inverse-Z barycentric rasterizer (`sw3d_raster`), outward backface culling, `sw3d_target` blit.
  - Decoupled Game Runtime (`engine_game_runtime`): Dynamic `EngineGameRuntime`, `GameModuleLoader`, `EngineGameModuleApi`.
- Physics Simulation:
  - 2D: Uniform spatial hash broadphase, SAT/Circle narrowphase, sequential impulse solver.
  - 3D: Dynamic BVH broadphase, GJK/EPA/primitive narrowphase, constraint solver.

## 9. Audio, UI, and Asset Architecture

- Audio Specs: 48,000 Hz, 32-bit float stereo; 3D inverse-distance attenuation rolloff, multi-bus mixer.
- UI System: Anchor-based layout with min/max bounds; UTF-8 text shaper with Turkish glyph coverage; batch quad render.
- Asset Pipeline: 10 binary format loaders (`texture`, `atlas`, `shader`, `wav`, `tilemap`, `mesh_3d`, `font`, `material`, `scene`, `package`).
- Scene Graph: Transform hierarchies, component serialization, slot-map entity persistence.
- Telemetry and Debug: Ring-buffer frame timings, profiler HUD overlay, bit-exact replay stream serialization.

## 10. Test Framework and Verification Fixtures

- Test Metrics: 467 suites, 1,366 cases across 3 runners (731 engine, 93 dungeon, 542 fps) passing with 0 failures, 0 leaked bytes, 0 compiler warnings.
- Core Fixtures:
  - `fixture_memory_run_oom_sweep`: Injects incremental synthetic OOM and verifies 100% cleanup with zero active bytes.
  - `fixture_clock_create_mock`: Monotonic mock time source with microsecond stepping.
  - `fixture_vfs_create_mock`: In-memory isolated virtual filesystem with mock mount tables.
  - `fixture_rhi_create_mock`: Headless mock GPU device recording calls without hardware dependency.

## 11. Constitutional Invariants and Maintenance Protocol

- Zero Comments: Absolute prohibition of `//`, `/*`, `*/`, `#` comments in scripts, or HTML comments in Markdown.
- 300-Line Ceiling: Every `.c`, `.h`, `.md`, `.cmake`, or `.ps1` file must be `<= 300` physical lines.
- 1:1 Pairing: Every `.c` file has an identically named `.h` file in the same directory (except `src/main.c`).
- 1:1 Test Mirror: Every `src/<domain>/<module>.c` must have `tests/<domain>/test_<module>.c` and `.h`.
- Zero Magic Literals: All numbers, strings, and masks live in `*_defs.h` via `#define` or `enum`.
- Allocator Injection: Zero direct OS heap calls (`malloc`/`free`) outside `os_memory_backend.c`.
- SDL3 Isolation: `<SDL3/...>` only allowed in `backend_sdl3` and `backend_sdl_gpu` folders.
- Dimension Agnosticism: Core interfaces remain 3D-ready (`Vec3`, `Quat`, `Mat4`, `Ray3`, `RhiDevice`).
- Maintenance Protocol: Read `PROJECT_MEMORY.md` at turn kickoff; update metrics, tables, and invariants before committing; never bypass compliance or leave dirty Git tree.
