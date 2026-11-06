# Game Engine Project Memory Bank
## Project-Rooted Runtime Foundation - 2026-11-06
- `engine_app --project <root>` now roots project VFS mounts under the selected workspace data tree while preserving the legacy default bootstrap for existing tests and tools.
- WPF `EngineRunner` launches standalone play with the same workspace root through argument-safe `ProcessStartInfo.ArgumentList` entries.
- Phase 9 task `P9-T16a` is complete; legacy duplicate scene and dead IPC cleanup remains explicitly tracked as `P9-T16b`.
## FPS Crash, Rebindable Controls and Standalone Isolation - 2026-11-06
- Root cause of the deterministic weapon-switch shutdown was an invalid switch into locked slots; unlocked-slot validation and benchmark slot-state clearing now prevent the fatal update path.
- All 33 FPS actions are rebindable from the Controls screen with keyboard/mouse capture, paged navigation, default reset and atomic persistence in `@user://input_bindings.cfg`.
- Cube interaction is pickup-gated and uses the offhand throwable flow: E picks up the focused floor cube and the configured cube action throws it back into the physics world.
- HospitalFPS packaging now copies only `engine.dll`, `example_fps.dll` and `SDL3.dll`; stale `example_*.dll` files are removed so Dungeon cannot leak into the FPS package.
- Debug and ASan/UBSan: 3/3 CTest runners pass; Release benchmark routes `heavy_combat`, `full_interactions` and `full_level` pass 1200 frames; standalone package snapshot and 1200-frame combat pass.
## FPS Top Loadout Strip & Minimap HUD Implementation (L02, M00-M01) - 2026-11-06
- Implemented top HUD loadout strip (`fps_ui_loadout`, `fps_ui_loadout_defs`): renders slots 1 and 2 cards with active highlight border, digital key badges, and weapon silhouette vector thumbnails (AK47, P90, Glock, Shotgun, Sniper) or empty dash placeholder.
- Implemented dimension-agnostic 2D HUD minimap (`fps_minimap`, `fps_ui_minimap`): projects rooms, doors, player orientation heading arrow, monster positions, and ground weapon pickups within radar range.
- Resolved top HUD layout and ink bound validation: vertically stacked kills and score in `build_header` (`header_rect` 180x52) and reordered widget preparation before reload bars.
- Added 7 new unit test cases across `test_fps_minimap`, `test_fps_ui_minimap`, and `test_fps_ui_loadout`.
- 104 suites, 404/404 FPS unit tests pass, 1,185/1,185 across runners (688 engine, 93 dungeon, 404 fps), 0 compliance violations, 0 memory leaks.
## FPS Monster Attack Tracking Leeway, Procedural Postures and Death Fall - 2026-11-06
- Resolved monster melee attacks missing when player moves: added continuous yaw orientation tracking in `fps_monster.c` while in `FPS_AI_STATE_ATTACK` and added `FPS_ATTACK_LEEWAY` (1.45x) so attack swings connect reliably without premature aborts.
- Implemented `fps_monster_anim_procedural` (`.h`, `_defs.h`, `.c`) computing dynamic spatial postures for all monsters:
  - Procedural walk bob, sway roll, forward lean, and yaw footstep wobble during `FPS_MONSTER_ANIM_STATE_CHASE` for static model monsters (`FPS_MONSTER_GOLEM`, `FPS_MONSTER_MUTANT`, `FPS_MONSTER_BRUTE`).
  - Procedural attack windup (lift + lean back) and explosive slam lunge (reach + drop) during `FPS_MONSTER_ANIM_STATE_ATTACK`.
  - Hit flinch stagger and recoil during `FPS_MONSTER_ANIM_STATE_HIT`.
  - Realistic gravity-accelerated death fall (`FPS_MONSTER_ANIM_STATE_DEATH`) pitching -90 degrees and sinking to floor level for ALL monsters (Zombie, Crawler, Tank, Golem, Mutant, Brute), lying flat on the floor.
- Integrated procedural posture in `fps_character_animation.c` multiplying both skinned joint palettes and static model matrices (`fps_gpu_draw.c`).
- Added dedicated 5-case test suite `test_fps_monster_anim_procedural` (`.h`, `_defs.h`, `.c`) verifying guards, death fall angles, walk bob, attack slam reach, and hit flinch.
- 101 suites, 397/397 FPS unit tests pass, 1,178/1,178 total across runners (688 engine, 93 dungeon, 397 fps), 0 compliance violations, 0 memory leaks.
## FPS Combat Rebalance, Grenade Self-Damage and Monster Difficulty (B00-B03) - 2026-11-06
- Rebalanced shotgun: range cutoff reduced to 20m, point-blank pellet damage boosted to 28 (x8 = 224 max).
- Retuned recoil curves and spread distinct across AK47, P90, Glock, Shotgun, and Sniper with yaw kicks.
- Boosted grenade damage to 280, explosion radius to 8.5m, shake amplitude to 6.0 deg, and verified player self-damage.
- Boosted monster difficulty: HP (Zombie 150, Crawler 90, Tank 450, Golem 550, Mutant 190, Brute 320), damage (28 to 70), attack distance (2.4m), leeway (1.45m), and cooldown (0.75s).
- 392/392 FPS unit tests pass, 1,173/1,173 across runners, 0 compliance violations, 0 memory leaks.
## FPS 2-Firearm Loadout, Floor Weapon Spawns and Cube Fix (L00, L01, C00) - 2026-11-06
- Implemented 2-firearm carrying limit (loadout[2], ctive_loadout_slot) with knife always bound to key 3.
- Key 1 switches to Primary firearm (loadout[0]), Key 2 switches to Secondary firearm (loadout[1]), Key 3 switches to Knife.
- In ps_weapon_pickups.c, initialized all 5 firearms (AK47, P90, Glock, Shotgun, Sniper) on the floor in front of spawn.
- Player spawns with knife only; picking up a firearm assigns it to slot 0 or 1; picking up a 3rd firearm swaps and drops the active firearm to the ground with ammo preserved.
- Throwing a held weapon (T) removes it from loadout and falls back to remaining firearm or knife.
- Fixed cube bug: removed artificial camera-locked cube model and viewmodel concealment hack; cube is now strictly an offhand throwable object (V).
- 389/389 FPS unit tests pass, 0 compliance violations, 0 memory leaks.
## FPS P90 Weapon Orientation Fix - 2026-11-06
- Resolved crooked / vertically rotated P90 viewmodel weapon hold caused by corrupted static export in commit 3957659 where P90 model length had been swapped from Z axis to Y/X axes.
- Restored authoritative normalized fps_p90.obj, fps_p90.mesh3d, fps_p90_mag.obj, and fps_p90_mag.mesh3d assets.
- Updated fps_static_cook_report.json and standalone playable assets in build/fps-playable/data/assets/models/.
- Verified viewmodel presentation via GPU snapshot (variant 2) and full test suite (1,170 tests passing, 0 leaks, 0 compliance violations).
## FPS Loadout, Balance and Minimap Plan - 2026-11-06
- Added docs/plan/19_fps_loadout_balance_minimap_plan.md and detailed sub-plans 19a, 19b, 19c (packages L00-L02, C00, B00-B03, M00-M01).
## FPS Weapon Switch Crash Fix & Keybind Coverage - 2026-11-06
- Resolved fatal crash when switching weapons with 1-6 keys by validating `is_unlocked` in `fps_game.c` before dispatching `fps_weapon_switch_slot`.
- Expanded `fps_game_events.c` scancode mapping from `1..5` to `1..6` for Sniper rifle (slot 5).
- Added regression tests in `test_fps_game.c` and `test_fps_game_events.c`; 1,170 test cases pass with 0 leaks, 0 compliance violations.
## Example Game Isolation P0-P7 Complete - 2026-11-06
- Master Plan 18 in docs/plan/18_example_isolation_plan.md completed: engine core and example games 100% decoupled (ABI v2, DLL loading, dedicated runners).
- Unified CMAKE_RUNTIME_OUTPUT_DIRECTORY; BuildService packages DLLs with standalone HospitalFPS; isolation verified by verify_example_isolation.ps1.
- Test Metrics: 1,170 test cases across 3 runners (688 engine, 93 dungeon, 389 fps) + 12 C# self-tests + EditorPackagingTests 100% PASS with 0 leaks.
- Verification: 0 compliance violations, 0 isolation violations, 0 compiler warnings, ninja-engine-only clean build.
## Dynamic Game Module ABI Foundation - 2026-11-06
- Added backend-neutral DynamicLibrary with SDL3 and headless mock implementations.
- Added EngineGameModuleApi ABI v2 lifecycle, host service table, capabilities and versioned query contract.
- Added GameModuleLoader with symbol resolution, ABI validation and deterministic unload-on-failure behavior.
- Added paired platform/core suites; Debug Ninja, compliance and isolation gates pass.
## Example Source Isolation Foundation - 2026-11-05
- Moved all FPS implementation and unit-test modules to examples/fps and all Dungeon implementation and unit-test modules to examples/dungeon.
- Split compilation into example_fps_module and example_dungeon_module targets while retaining engine_game as the temporary runtime compatibility registry.
- Extracted the shared software bitmap font from Dungeon into src/ui/bitmap_font, removing the discovered FPS-to-Dungeon include leak.
- Added example_isolation_audit to every Ninja build (0 violations); Debug Ninja and CTest pass.
## FPS Right-Click Scope and Desktop Sniper Rifle Implementation â€” 2026-11-05
- Full implementation of right-click aiming and scope system across packages K00â€“K09 per master plan docs/plan/17_fps_scope_sniper_plan.md and sub-plans 17a, 17b, 17c.
- K00 & K04 (Sniper Asset Cooking): Imported Desktop Anti+Mat+Rifle.fbx into data/assets/models/fps_sniper.obj and fps_sniper_mag.obj with license attribution data/licenses/fps_sniper_source.txt and inventory docs/validation/fps_sniper_fbx_inventory.md. Sockets authored in data/manifests/fps_weapon_sockets.json: muzzle [0, 0.113, -0.5], grip [0, 0.042, 0.288], magwell [0, 0.097, 0.167], sight [0, 0.162, 0.263]. Normalized static cook produced fps_sniper.mesh3d (3.47 MB), fps_sniper.tex, fps_sniper_mag.mesh3d (502 KB), fps_sniper_mag.tex.
- K01 (Aim State, Input & Rules): Implemented fps_aim, fps_aim_rules, fps_aim_tuning, and data/configs/fps_aim.cfg. Bound right-click (mouse:right) for aim, key:6 for slot 6, key:x for zoom toggle, key:lshift for breath hold. Added fps_aim_get_default_weapon_scope providing authoritative per-weapon optics (AK47 1.35x, P90 1.6x, Glock 1.2x, Sniper 4x/8x overlay, Knife/Shotgun disabled).
- K02 & K03 (Optics & Modifiers): Implemented fps_aim_optics, fps_aim_modifiers, and fps_viewmodel_ads. Camera matrix snapshot scales effective FOV by aim magnification; mouse look sensitivity scales proportionally; movement speed and spread adjust when aiming; viewmodel stays at fixed rendering FOV or aligns smoothly via ADS eye-to-sight offset math.
- K05 (Slot 6 & Sniper Gameplay): Expanded FPS_WEAPON_COUNT from 5 to 6 in fps_defs.h (FPS_WEAPON_SNIPER = 5U). Configured sniper profile in fps_weapons.cfg and fps_renderer.cfg (semi-auto, 5-round magazine, 20 reserve ammo, high recoil/noise). Implemented hit zones (fps_hit_zone) with headshot 2.5x damage multiplier in fps_shot.
- K06 (Scope HUD & Reticle): Cooked data/assets/textures/fps_scope_reticle.tex. Implemented fps_scope_overlay with 4 black letterboxing masking rects and reticle opacity blending. Crosshair fades during scope transition, and viewmodel hides when fully scoped with sniper.
- K07 (Scope Sway, Breath Hold & Audio): Synthesized deterministic WAV audio in data/assets/audio/ (sfx_sniper_shot.wav, sfx_sniper_bolt.wav, sfx_scope_in.wav, sfx_scope_out.wav, sfx_breath_in.wav, sfx_breath_out.wav). Registered audio events in fps_defs.h, fps_audio_defs.h, fps_audio.c, and manifest. Implemented fps_scope_sway with Lissajous figure-8 pattern, breath holding suppression/stamina drain, and camera orientation offset in fps_game.
- K08 (World Pickup): Placed sniper rifle pickup at slot 11 in Room 1 (fps_weapon_pickups.c) with 20 reserve ammo.
- K09 (Validation & Compliance): 0 compliance violations across workspace. Clean compilation under -Werror / /WX. Full CTest pass: 384 suites, 1123 cases, 668,419 assertions with 0 memory leaks.

## FPS Arsenal, World and Difficulty Expansion Plan - 2026-11-05
- Documentation-only turn: docs/plan/16_fps_arsenal_world_expansion_plan.md (master) with 16a (gurney exit, weapon swap/drop, projectiles), 16b (assets, NPCs, breakable reed walls) and 16c (palette, difficulty, level length); packages W00-W10; no gameplay code changed. Base commit 6cc4e3e.
- Verified facts: gurney exit calls fps_gurney_check_exit_clear with ignore_prop UINT32_MAX (own collision box likely blocks both exit sockets, hypothesis H1 to confirm in W00); FPS_WEAPON_PICKUP_CAPACITY is 3 and pickup only unlocks/adds ammo; throwables only GRENADE/FLASH with no monster-hit test; FPS_MONSTER_MAX_COUNT is 32 and level room spawn counts sum to 22; R is bound to both reload and restart.
- Desktop kayaadam package: Stone.obj (1425 vertices, 2264 faces, STONE+EYES materials, about 8.8 units tall), diffuso.tif, normal.png, rough.tif, ICE.blend, Stonefbx.fbx; armature presence unknown until W05.
- free3d.com downloads need a user account and per-model licenses: plan keeps user-session downloads and a mandatory per-model license record in data/licenses; no access restriction is bypassed.
- W01 completed: fixed gurney exit self-blocking bug in fps_gurney_check_exit_clear by passing gurney_index instead of UINT32_MAX to surface_blocks_point, preserved tuning in fps_gurney_interaction_start_lie, and enabled Jump as exit input while lying; Debug CTest 100% pass.
- W02 completed: expanded FPS_WEAPON_PICKUP_CAPACITY to 16, added current_mag/has_custom_mag to FpsWeaponPickup, and implemented fps_weapon_pickups_spawn_dropped and firearm ground swap in fps_weapon_pickups_interact so picking up a locked firearm drops the held firearm onto the ground with preserved magazine and reserve ammo without dropping the knife; Debug CTest 100% pass.
- W03 completed: added FPS_THROWABLE_KIND_ROCK and FPS_THROWABLE_KIND_WEAPON, fps_throwables_throw_weapon, ground rock pickups (fps_weapon_pickups_spawn_rock, FPS_INTERACT_ACTION_ROCK_PICKUP), input bindings (fps_throw_weapon = key:t, fps_throw_rock = key:v), direct monster impact damage and noise alert in fps_game_items_step_actions, ground weapon/rock recovery on landing, and GPU rendering of thrown weapons and rocks; Debug CTest 100% pass.
- W04 completed: added breakable reed wall props (FPS_HOSPITAL_PROP_REED_WALL, fps_hospital_prop_init_reed_wall, fps_hospital_spawn_default_reed_walls, fps_hospital_damage_prop, fps_hospital_damage_props_in_radius), wood material emission in fps_surface_query, damage hooks for gunfire/melee/explosions/kinetic throwables/heavy monsters, nav_revision invalidation on destruction, and GPU rendering; Debug CTest 100% pass.
- W05 & W06 completed: imported desktop kayaadam Stone.obj into data/assets/models/monster_kayaadam.obj with license record data/licenses/kayaadam_source.txt, cooked monster_kayaadam, character_full, and enemy_bot .mesh3d/.tex assets into fps_assets.manifest, added FPS_MONSTER_GOLEM, FPS_MONSTER_MUTANT, and FPS_MONSTER_BRUTE kinds (FPS_MONSTER_KIND_COUNT = 6, FPS_MONSTER_MAX_COUNT = 48), expanded room spawn counts to 40 total monsters in fps_level.cfg, and wired GPU mesh/albedo rendering; Debug CTest 100% pass (384 suites, 1107 cases, 665342 assertions).
- W07, W08, W09 & W10 completed: added 8-room themed floor/wall/ceiling color palettes (FPS_GPU_ROOM_FLOOR_COLORS, FPS_GPU_ROOM_WALL_COLORS, FPS_GPU_ROOM_CEILING_COLORS) and distinct prop model tints (FPS_GPU_PROP_MODEL_COLORS) in fps_gpu_view_defs.h and fps_gpu_draw.c; boosted monster speed, damage, detection, and attack cooldown in fps_monster_defs.h; implemented reinforcement ambush waves (waves_enabled, wave_spawned_mask) in fps_monster_simulation.c and test_reinforcement_wave in test_fps_monster_simulation.c; verified 0 compliance violations, 100% pass across Debug, Release, and ASan/UBSan CTest (384 suites, 1108 cases), and rebuilt standalone package build/fps-playable/HospitalFPS.exe with native GPU readback verification.
## FPS Throwable Feedback, Central Pickups and Decoupled Weapon Trick â€” 2026-11-05
- Root causes resolved: throwable detonations produce audio, impact particles, camera pitch shake, and monster blindness; flashbang fuse and travel balance keeps detonation within effective radius; throwables are acknowledged and removed only after presentation dispatch.
- Ground weapon pickups unified into central interaction focus and E rising-edge dispatch; gameplay starts with meaningful loadout (AK-47 and Knife unlocked; P90, Glock, Shotgun placed within reach at 2.0m forward); pickups support UNLOCKED, AMMO, and FULL states with localized EN/TR tooltips without consuming full ammo.
- Weapon trick timeline completely overhauled: 5-phase smoothstep timeline (RELAX, LIFT, SPIN, CATCH, SETTLE) separates weapon and arm transforms; arms perform subtle wrist IK while weapon spins 720 degrees on local Z; returns with exact 0.0f grip deviation; fire, reload, slot switch, and trick restart are deterministically blocked during animation.
- Metrics & verification: Debug and Release full CTest pass: 384 suites, 1103 cases, 663000 assertions; compliance auditor reports 0 violations; standalone package build/fps-playable/HospitalFPS.exe regenerated and verified with native GPU readback; SHA256 is 45D10E80315615D94C90C6D2E98C4BCF7FED01DF00E5D9B248F8F4D15BD56571.
## FPS Throwables, Pickup and Trick Repair Plan - 2026-11-05
- Documentation-only turn: docs/plan/15_fps_throwables_pickup_trick_repair_plan.md plans packages A00-A07; no gameplay code changed.
- Root causes: detonation emits no audio/VFX/camera event; flashbang flies about 25 m (12 m/s x 2.4 s) beyond its 11 m radius; pickups sit 4 m ahead with 3 m reach, all weapons start unlocked with full ammo, and pickup keeps a separate interact_held edge; one 720-degree rotation drives both weapon and arms, with simultaneous X/Z rotation.
- Plan: single detonation event feeding sound/VFX/shake/damage/flash, per-kind throw tuning, monster blindness, pickups in the shared focus + central E dispatch, AK-47/knife-only loadout with TAKE WEAPON/TAKE AMMO/AMMO FULL tooltips (en-US/tr-TR), five-phase smoothstep trick timeline with separate weapon/arm transforms, 30/60/144 FPS determinism, then package rebuild.
- Implementation starts only on a new apply instruction. User-owned validation and sanitizer-probe diffs stay excluded from the commit.
## FPS Viewmodel Alignment and Complete Controls - 2026-11-05
- AK47, P90, Glock and shotgun camera-local presentation anchors moved toward the sight axis; the packaged AK47 native 1280x720 GPU snapshot confirms the muzzle now sits close to the crosshair instead of leaning from the far right.
- The controls help card is now a responsive 720-wide two-column catalog with all 18 runtime/menu actions: movement, look, sprint, jump, fire, reload, interaction, stances, weapon slots, grenade, flashbang, weapon trick, pause, locale, restart and menu navigation/selection.
- All new action labels exist in en-US and tr-TR catalogs; runtime-bound single-key prompts still resolve through InputActionMap and i18n.
- Debug, Release and ASan/UBSan full CTest pass: 384 suites, 1100 cases, 662725 assertions; compliance reports 0 violations. Standalone packaging and packaged native GPU readback pass; HospitalFPS.exe SHA256 is 79271C87C825429FB586426FB9B93367EBF4D09D7B4B09C1EC40DFED3E21D8CF.
- Existing unrelated validation and sanitizer-probe edits remain user-owned and excluded from this task commit.
## FPS Throwables, Weapon Trick and Pickups - 2026-11-05
- Desktop MK13 flashbang and grenade OBJ packages are normalized into VFS-managed source/cooked mesh and texture assets, registered in the FPS manifest and reproducible static-cook profile.
- G/H throw grenade/flashbang with fixed-pool ballistic motion, collision bounce and timed detonation. Grenades apply LOS/falloff damage including self-damage; flashbangs apply a LOS/distance-scaled fading white overlay.
- F starts the configurable 720-degree airborne weapon trick. Ground weapons use the existing interaction focus/tooltip contract and E rising-edge pickup, granting reserve ammo, unlocking and equipping the selected weapon.
- New throwables, pickup, integration and GPU draw modules have paired tests. Debug, Release and ASan/UBSan full CTest pass: 384 suites, 1100 cases, 662649 assertions; compliance reports 0 violations. A native 960x540 Turkish GPU snapshot was inspected.
- Existing unrelated validation and sanitizer-probe edits remain user-owned and excluded from this task commit.
## FPS Weapon Grip Correction â€” 2026-11-05
- fps_weapon_pose treats presentation offset as a camera-local grip anchor; weapon root subtracts the rotated/scaled grip socket, and arms rotate around the same anchor. Hand interaction IK uses this arms transform.
- Fire kick raises the +Z barrel. Knife idle blends against the knife clip instead of the rifle idle clip; fps_renderer.cfg supplies its upright rotation and weapon grip anchors. fps_weapons.cfg and fps_weapon_sockets.json use corrected model-space sockets.
- Magazine export preserves the parent body origin through parent_file; static cooking uses normalization_reference for the body scale. AK/P90/Glock magazine OBJ/mesh3d assets and static cook report are regenerated.
- Validation: compliance 0 violations; Debug/Release/ASan-UBSan full CTest pass. Debug: 382 suites, 1099 cases, 661279 assertions. New grip/fire tests and knife palette assertion cover the regressions; scripts/test_fps_weapon_frames.py verifies three magazine source/cooked bounds in parent frames. Five native 1280x720 weapon captures inspected. Details: docs/validation/fps_weapon_grip_validation.md.
- Existing unrelated validation and sanitizer-probe edits remain user-owned and excluded from this task commit.
- Older FPS history (2026-11-03 to 2026-11-04): docs/memory/fps_history_2026-11-03_04.md
## 1. Executive Identity and Architecture
- **Engine Standard**: Pure ISO C17 (`-std=c17`), zero compiler warnings under `-Werror` / `/WX`, zero global mutable state, zero magic literals.
- **Platform & Media**: SDL3 (`SDL_GPU`, `SDL_Events`, `SDL_AudioStream`, `SDL_Window`), strictly encapsulated behind domain abstraction interfaces.
- **Build Executor**: Ninja exclusively, configured via CMake Ninja presets (`CMakePresets.json`).
- **Dimensional Strategy**: 2D-First launch with 100% dimension-agnostic core (`Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `RhiDevice`, `Transform3D`).
- **Subsystem Milestone**: Phases 1 through 18 complete. Full Game Engine Editor, Scripting, Project & Scene Management operational:
  - Detailed editor and legacy milestone history: [docs/architecture/10_editor_memory_history.md](docs/architecture/10_editor_memory_history.md).
- **Test Metrics**: 384 suites, 1103 cases, 663,000 assertions passing (0 failures, 0 leaked bytes, 0 compiler warnings) + 12/12 headless C# Editor self-test suites.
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
| `src/renderer` | 37/48 | `RhiDevice`, `RenderGraph`, `RenderQueue`, `CameraSystem`, `MaterialCache`, `Sw3dTarget`, `Sw3dRaster`, passes | RHI isolation, SDL_GPU pipelines, 2D sprite/tilemap, 3D shadow/PBR, sw3d near-plane clipping rasterizer |
| `src/ui` | 4/5 | `UiWidgetTree`, `UiLayout`, `UiTextShaper`, `UiRenderPass` | Flex/anchor layout, font glyph shaping, Turkish Unicode, batch draw |
| `src/physics` | 13/16 | `World2D`, `World3D`, `PhysicsEcsBridge`, `Collider2D/3D`, `BroadphaseGrid2D/BVH3D` | 2D/3D dual simulation, collision matrix, raycasts, impulse solvers |
| `src/ecs` | 7/8 | `EcsWorld`, `EcsSparseSet`, `EcsEntityPool`, `EcsQuery`, `EcsScheduler`, `TransformSystem` | Cache-friendly archetype/sparse-set ECS, deferred command buffers |
| `src/scene` | 6/7 | `SceneManager`, `SceneHierarchy`, `SceneSerializer`, `PropertyReflection`, `SceneCommands`, `SceneTemplate` | Node trees, parent-child transforms, command pattern manipulation, templates |
| `src/assets` | 16/24 | `AssetRegistry`, `AssetManifest`, `AssetLoaderTable`, `AssetHotReloadWatcher`, 10 loaders | Async/sync loading, dependency resolution, ref counting, hot reload |
| `src/debug` | 4/5 | `TelemetryTracker`, `ProfilerOverlay`, `ReplayRecorder`, `ReplayPlayer` | Ring-buffer frame telemetry, HUD debug graph, bit-exact deterministic replay |
| `src/game` | 45/53 | `DungeonGame`, `DungeonView`, `FpsGame`, `FpsView`, `GameModuleRegistry`, `DungeonGameModule`, `FpsGameModule`, items | Procedural dungeon, 3D FPS horror hospital outbreak, sw3d integration, decoupled GameModule VTable registry |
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
- **Monotonic Clocks & Pacing**: `clock_source_now_ticks` computes high-resolution nanosecond delta time. `EngineAppPacer` enforces absolute drift-free frame targets, VSync sleep bypass, and reference resets.
- **Frame Arena Reset**: `frame_arena_begin_frame` resets transient scratch allocator in O(1) time.
- **Event Dispatch**: `platform_window_poll_events` drains window events into `InputManager` with input edge latching.
- **Fixed Timestep Accumulator**: `time_accumulator_consume` steps fixed physics ticks with substep budget and drop telemetry.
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
  - Software 3D (`sw3d`): Sutherland-Hodgman near-plane clipping (`sw3d_clip`), perspective-correct inverse-Z barycentric rasterizer (`sw3d_raster`), outward backface culling, `sw3d_target` blit.
  - Decoupled Game Runtime (`engine_game_runtime`): Dynamic `EngineGameRuntime`, `GameModuleLoader`, `EngineGameModuleApi` ABI v2.
  - Shaders (`data/shaders/`): `sprite_batch`, `shadow_depth`, `mesh_forward_pbr`, `skybox`.
- **Physics Simulation**:
  - 2D: Uniform spatial hash broadphase, SAT/Circle narrowphase, sequential impulse solver.
  - 3D: Dynamic BVH broadphase, GJK/EPA/primitive narrowphase, constraint solver.
---
## 9. Audio, UI, and Asset Architecture
- **Audio Specs**: 48,000 Hz, 32-bit float stereo; 3D inverse-distance attenuation rolloff, multi-bus mixer.
- **UI System**: Anchor-based layout with min/max bounds; UTF-8 text shaper with Turkish glyph coverage; batch quad render.
- **Asset Pipeline**: 10 binary format loaders (`texture`, `atlas`, `shader`, `wav`, `tilemap`, `mesh_3d`, `font`, `material`, `scene`, `package`); software 3D mesh rasterization (`fps_view_mesh`) with automatic horizontal centering, ground alignment, and unit-height normalization; Web asset packaging (`WebAssetPacker`) with Base64 audio URIs and compact JSON mesh geometry; default root `projects/` directory creation.
- **Scene Graph**: Transform hierarchies, component serialization, slot-map entity persistence.
- **Telemetry & Debug**: Ring-buffer frame timings, profiler HUD overlay, bit-exact replay stream serialization.
---
## 10. Test Framework and Verification Fixtures
- **Test Architecture**: 310 suites, 777 cases, 593,377 assertions with zero leaks across all nominal and failure paths, plus 12 headless C# Editor self-test suites (`GameEngine.Editor.exe --self-test`).
- **Engine Pacing & Stability Overhaul**: SW3D rasterizer CW/CCW winding fix & 3D mesh aspect normalization, hospital perimeter AABB collision, HUD typography via `dungeon_font`, WebGL runtime decoupled 60Hz fixed simulation loop from `requestAnimationFrame` with position interpolation (`alpha`), tab visibility accumulator reset, and 16-channel recycling Web audio pool; RHI frame lifecycle (`begin_frame`, `get_frame_info`, `end_frame`), retirement fence queue, and upload ring buffer; linear layer span extraction and 16k batch splitting in `SpriteBatchPass`; dense sparse-set physics bridge; `RenderInterpolation` module with pose history and quaternion slerp; unlocked `CompositionTarget.Rendering` in WPF editor with unmanaged buffer bounds checks and framerate-independent exponential decay camera tracking; verified 0 OS heap allocations in steady frame loop and zero warnings across Debug and Release LTO.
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
