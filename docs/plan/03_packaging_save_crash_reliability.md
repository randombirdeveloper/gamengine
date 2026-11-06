# Packaging, Save, and Crash Reliability

## 1. Overview and Scope

Phase C establishes a production-grade packaging pipeline, versioned save and checkpoint persistence, crash telemetry diagnostics, and deterministic replay capabilities for HospitalFPS.

## 2. Staging-Based Packaging Pipeline

Packaging executes through an isolated staging directory rather than direct file copies:
1. Validate project manifest and dependency graph.
2. Clean temporary staging directory.
3. Compile engine and module binaries in Release mode.
4. Cook textures, models, shaders, audio, and scene assets into pak archives.
5. Copy required runtime binaries and manifest into staging.
6. Run dependency audit to guarantee zero rogue shared libraries.
7. Execute automated smoke test on the staged executable.
8. Atomically replace final package destination directory.

HospitalFPS standalone distribution contents:
- `HospitalFPS.exe`
- `engine.dll`
- `example_fps.dll`
- `SDL3.dll`
- `project.manifest`
- `data/engine.pak`
- `data/hospital_fps.pak`
- `licenses/`

Rules:
- Raw engine source trees are never packaged.
- Assets outside project manifest are excluded.
- Dungeon modules, configs, scenes, locales, and assets are strictly barred from FPS packages.
- Module selection derives strictly from `GameModule` in manifest without string guessing.
- Non-Windows targets are flagged experimental.

## 3. Versioned Save and Checkpoint Subsystem

Storage layout:
- Primary file: `@user://saves/slot_0.save`
- Backup file: `@user://saves/slot_0.bak`

Payload fields:
- Save schema version.
- Game and module semantic versions.
- Active scene identifier and checkpoint identifier.
- Player health, stamina, and posture state.
- Primary, secondary, and melee inventory loadout.
- Ammunition counters, grenades, flashbangs, and carried object states.
- Objective status map and counter progress.
- Acquired keycards and unlocked doors.
- Destroyed obstacles and eliminated persistent enemies.
- Elapsed gameplay time.
- SHA-256 payload checksum.

Rules:
- Raw pointers and platform-dependent struct layouts are forbidden.
- Writes target a temporary file and atomically replace the destination.
- Corrupted primary saves prompt user confirmation before fallback to backup.

## 4. Crash Diagnostics Subsystem

Windows crash handler captures:
- Native minidump (`.dmp`).
- Engine, module, and compiler versions.
- Manifest, configuration, and scene hashes.
- Active checkpoint identifier.
- Circular log buffer of last 256 entries.
- Circular input action ring of last 128 inputs.
- Circular gameplay event ring of last 128 dispatches.
- Monotonic tick counter and frame index.
- CPU architecture and GPU hardware descriptor.
- Memory allocator active bytes and peak watermark.

Rules:
- Diagnostics write to `@user://crash/<timestamp>/`.
- Usernames, absolute paths, and personal information are redacted.

## 5. Deterministic Input Replay

Replay header contents:
- Replay schema version.
- Project and module binary hashes.
- Scene geometry and config hashes.
- Initial simulation random seed.
- Fixed 60Hz timestep interval.
- Semantic action stream with frame indices.

Rules:
- Semantic input actions are recorded instead of platform scancodes.
- Replaying the stream reproduces identical world state and frame hashes.

## 6. Acceptance Criteria

- Packaged HospitalFPS launches cleanly on a bare Windows x64 machine.
- Zero Dungeon files or symbols exist in the packaged directory.
- Interrupted save writes leave existing save slots valid and uncorrupted.
- Crash dumps reproduce headless CI traces reliably.
- Package passes 1200-frame automated benchmark and 30-minute soak test.
