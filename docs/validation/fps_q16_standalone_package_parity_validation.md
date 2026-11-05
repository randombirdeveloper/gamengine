# FPS Q16 Standalone Package and Native Parity Validation Report

Date: 2026-11-05
Target Findings: D01, D20 / R18 (Standalone Package Dependency Closure, Editor Self-Tests, and Native Engine Parity)
Status: PASSED (Package and Parity Gates CLOSED)

## 1. Standalone Playable Package Closure

- Package Target: `HospitalFPS-Windows-x64`
- Standalone Executable: `build/fps-playable/HospitalFPS.exe`
- Standalone SHA-256: `2350DF5916569259E1C37E47DEE6A6E5089ADBD6B242166AE05AFC3EA2617138`
- Source Commit: `7d2f51334c762239513fa536d26b7763ee9ef351`
- Target Platform: `windows-x64`
- Runtime Dynamic Libraries: `SDL3.dll` (SDL3 hardware abstraction, audio stream, and GPU swapchain)
- Project Configuration: `project.manifest`
- Standalone VFS Assets (`build/fps-playable/data/`):
  - `data/configs/`: `fps_level.cfg`, `fps_renderer.cfg`, `fps_weapons.cfg`, `fps_ui.cfg`, `fps_interactions.cfg`, `fps_effects.cfg`
  - `data/manifests/`: `fps_assets.manifest`, `fps_audio.manifest`
  - `data/assets/`: All cooked meshes (`.obj`), skeletal meshes (`.smesh`), skeletons (`.skel`), animation clips (`.sclip`), audio WAVs, and font atlases (`.fnt`, `.png`)
  - `data/scenes/`: Production hospital scene (`fps_shooter_polygon.scene`) with typed actors and persistent IDs
  - `data/shaders/spirv/`: Compiled SPIR-V vertex and fragment pipelines (`fps_mesh.vert.spv`, `fps_mesh.frag.spv`, `fps_skinned.vert.spv`, `fps_skinned.frag.spv`, `decal.vert.spv`, `decal.frag.spv`)
  - Clean Directory Verification: `build/fps-playable/data/user/` contains zero development logs, cache files, or dirty state.
  - Zero Leakage Guard: Protected file `data/scenes/editor_autosave.scene` is strictly excluded from package bundle.

## 2. Editor Headless Self-Test Suite Execution

Executed all 4 C# Editor self-test suites via `dotnet run --project editor/GameEngine.Editor.csproj -c Release`:

### Suite 1: Full Editor Functional Self-Test (`--self-test`)
- Tests executed: 12/12 test fixtures
- Result: 12/12 PASSED, exit code 0
  - Invariant float parsing: PASSED
  - 3D model asset loading (assault rifle, enemy bot, polygon target, helmet, kevlar, ammo crate): PASSED
  - Subdivided 8x8 ground plane generation: PASSED
  - 3D FPS Shooter scene serialization roundtrip: PASSED
  - Shared C# and native typed scene parity fixture: PASSED
  - Off-axis Z-raycast rejection: PASSED
  - Animated projectile impact simulation: PASSED
  - FpsSimulationHandler AI return fire, reload, viewmodel, and HUD elements: PASSED
  - Platformer non-flicker camera filtering and live Inspector ScaleX sync: PASSED
  - ExportPresetService platform targets: PASSED
  - 3D Gizmo projection and transformation: PASSED
  - WebAssembly procedural runtime bundle in temp workspace: PASSED
  - Outward normals, shape pool tris reuse, ADS persistence, 3D orbit: PASSED

### Suite 2: Asset Export and Tooling Test (`--self-test-blender`)
- Result: PASSED, exit code 0
- Validated desktop knife export, glTF validation, corrupt input rejection, and stale output cache invalidation.

### Suite 3: Standalone Package Assembly Test (`--self-test-package`)
- Result: PASSED, exit code 0
- Executed full BuildService pipeline: compiled C17 release binary, assembled `build/fps-playable` directory, validated all shader and model dependencies, verified writable isolated user directory, and verified native GPU offscreen readback.

### Suite 4: Native Engine Viewport Embedding Test (`--self-test-native-fps`)
- Result: PASSED, exit code 0
- Validated native FPS viewport handle attachment, dynamic resizing, render lifecycle preservation, clean stop and restart, and multi-scene isolation.

## 3. Native Engine vs. Standalone GPU Readback Parity

Tested GPU offscreen rendering readback with identical camera, viewmodel, resolution, and scene settings:
- Command: `--snapshot @user://... --variant 1 --width 640 --height 360`
- Resolution: `640x360` (32 bpp, 921,654 bytes)
- Viewmodel: Variant 1 (AK-47 Assault Rifle)
- Native Engine Binary: `build/ninja-release/engine_app.exe`
  - Snapshot Hash: `B62E671D306760A8A027E84F3B5D9D77CFC5EC2E45AA3FDF6FA37BEB3DF0670C`
- Standalone Playable Binary: `build/fps-playable/HospitalFPS.exe`
  - Snapshot Hash: `B62E671D306760A8A027E84F3B5D9D77CFC5EC2E45AA3FDF6FA37BEB3DF0670C`
- Parity Status: 100% BIT-FOR-BIT IDENTICAL GPU READBACK RENDERING.
- Standalone execution is fully independent of repository source paths, test fixtures, or editor development state.

## 4. Delivery Manifest Registration

Registered package details in `docs/validation/fps_r18_delivery_manifest.json`:
- Delivery Package: `HospitalFPS-Windows-x64`
- Executable SHA256: `2350DF5916569259E1C37E47DEE6A6E5089ADBD6B242166AE05AFC3EA2617138`
- Source Commit: `7d2f51334c762239513fa536d26b7763ee9ef351`
- Editor Self-Tests: 4/4 PASS
- Standalone Execution: PASS (user directory isolated, source repository independent)
- Package Gate (R18 / D01): CLOSED
- Parity Gate (R18 / D20): CLOSED

