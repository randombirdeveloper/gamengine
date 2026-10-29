# Phase 7 Tasklist: Determinism Replay, Telemetry, Stress/OOM Audits & 2D Vertical Slice

## Phase 7 Objective

Harden the 2D engine to commercial production quality through deterministic input recording/replay, localized runtime telemetry overlays, extreme scale/OOM/sanitizer stress audits, and a complete data-driven multi-language (`en-US` + `tr-TR`) 2D Reference Vertical Slice proving zero hardcoding anywhere.

---

## Track A — Responsibility: `ROLE-SIM` (Telemetry, Profiler & Deterministic Replay Engineer)

- [x] **`P7-T01` — Frame Telemetry Collector & Memory/Draw-Call Budget Monitor**
  - **Deliverables**:
    - `src/debug/debug_defs.h`
    - `src/debug/telemetry_tracker.h` & `.c`
  - **Dependencies**: `P1-T08`, `P5-T05`, `P6-T07`.
  - **Responsibility Scope**: Record rolling ring-buffer frame metrics (CPU phase timings via `ClockSource`, `Permanent`/`Scene`/`Frame` arena peak bytes, active ECS entities, `RenderQueue` draw calls, culled vs rendered `AABB3` items, physics contact counts, missing `i18n` key counts).
  - **Mandatory Tests**: `tests/debug/test_telemetry_tracker.h` & `.c`.

- [x] **`P7-T02` — Localized In-Engine Profiler Overlay (`en-US` / `tr-TR`)**
  - **Deliverables**:
    - `src/debug/profiler_overlay.h` & `.c`
    - Locale entries in `data/locales/en-US.loc` and `data/locales/tr-TR.loc`.
  - **Dependencies**: `P6-T03`, `P7-T01`.
  - **Responsibility Scope**: Render toggleable diagnostic HUD through `UiCanvasPass` with 100% localized labels (`debug.overlay.frame_time`, `debug.overlay.draw_calls`, `debug.overlay.arena_usage`) toggled by a rebindable `ActionId` from `@config://input_bindings.cfg`.
  - **Mandatory Tests**: `tests/debug/test_profiler_overlay.h` & `.c`.

- [x] **`P7-T03` — Deterministic Input Stream Recorder & Bit-Exact Headless Replay Runner**
  - **Deliverables**:
    - `src/debug/replay_recorder.h` & `.c`
    - `src/debug/replay_player.h` & `.c`
  - **Dependencies**: `P3-T01`, `P3-T05`, `P4-T01`.
  - **Responsibility Scope**: Serialize seeded PRNG initial state + per-tick `PlatformEvent` streams to `@user://replays/` and replay them headlessly under fixed-timestep `MockClock`, computing a 64-bit world-state hash (`Transform3D` + physics velocities) every tick to guarantee deterministic simulation reproduction.
  - **Mandatory Tests**: `tests/debug/test_replay_determinism.h` & `.c` (two independent runs of 3,600 ticks must produce identical 64-bit state hashes!).

---

## Track B — Responsibility: `ROLE-DATA` & `ROLE-SIM` (Data-Driven 2D Reference Vertical Slice)

- [x] **`P7-T04` — Complete Multi-Language (`en-US` & `tr-TR`) External Data Pack**
  - **Deliverables**:
    - `data/configs/` (complete validated production configs)
    - `data/locales/en-US.loc` & `data/locales/tr-TR.loc` (100% key parity including Turkish diacritics, plural forms, and reordered grammar tokens)
    - `data/manifests/vertical_slice.manifest` & `data/scenes/vertical_slice_2d.scene`
  - **Dependencies**: `P6-T08`.
  - **Responsibility Scope**: Construct a complete playable 2D vertical slice (tilemap arena, animated player & collectibles, physics triggers, spatial `Vec3` SFX/music, pause/settings UI with live `English <-> Turkce` switch and live key rebinding) defined **100% in external data files**—zero hardcoded scene entities, paths, numbers, or strings in C!
  - **Mandatory Tests**: `tests/integration/test_vertical_slice_data_validation.h` & `.c` (verifying 100% locale key parity between `en-US.loc` and `tr-TR.loc` and 100% manifest asset resolution).

---

## Track C — Responsibility: `ROLE-QA` & `ROLE-INFRA` (Stress, Fuzz, Sanitizer & Compliance Sign-Off)

- [x] **`P7-T05` — High-Scale Performance & Zero-Frame-Heap Stress Suite**
  - **Deliverables**: `tests/integration/test_scale_100k_ecs_50k_sprites.h` & `.c`.
  - **Dependencies**: `P6-T08`, `P7-T01`.
  - **Responsibility Scope**: Spawn `100,000` ECS entities and `50,000` batched sprites + `5,000` 2D physics colliders in headless mode; step `300` frames; assert `os_heap_allocations_during_frames == COUNT_ZERO`, `frame_arena` never overflows configured budget, and teardown leaks `0` bytes.

- [ ] **`P7-T06` — Corpus Malformed-Input Fuzzing (Config, VFS Archive, UTF-8 `i18n`, Scene, WAV/Atlas)**
  - **Deliverables**: `tests/integration/test_corrupt_data_resilience.h` & `.c`.
  - **Dependencies**: `P6-T08`.
  - **Responsibility Scope**: Feed truncated bytes, bit-flipped headers, deep nesting, invalid UTF-8 sequences, negative sizes, and integer-overflow dimensions into every parser and asset loader; assert clean `EngineResult` error return, zero crashes, and zero memory leaks under `ninja-asan-ubsan`.

- [ ] **`P7-T07` — Full Phase 1–7 Constitutional Compliance & Sanitizer Release Gate**
  - **Deliverables**: Clean execution across `ninja-debug`, `ninja-asan-ubsan`, `ninja-headless-ci`, and `ninja-release`.
  - **Dependencies**: `P7-T03`, `P7-T04`, `P7-T05`, `P7-T06`.
  - **Responsibility Scope**: Verify `100%` of `.c` files have matching `.h` and `test_*.c` suites, `0` files exceed `300` lines, `0` comments exist anywhere, `0` magic values exist, and ASan + UBSan report `0` issues across all suites.
