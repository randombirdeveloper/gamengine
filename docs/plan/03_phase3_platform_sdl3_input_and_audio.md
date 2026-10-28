# Phase 3 Tasklist: SDL3 Platform Encapsulation, Clock, Action Input & Spatial Audio

## Phase 3 Objective

Construct hardware-abstracted Windowing, Event Polling, High-Resolution Fixed-Timestep Timing, Rebindable Action/Axis Input (`1D`/`2D`/`3D`), and `Vec3` Spatial Audio—strictly isolating `<SDL3/...>` inside backend modules paired with 100% headless mock backends.

---

## Track A — Responsibility: `ROLE-CORE` (Deterministic Timing)

- [ ] **`P3-T01` — High-Resolution Clock VTable & Fixed-Timestep `TimeAccumulator`**
  - **Deliverables**:
    - `src/core/clock_defs.h`
    - `src/core/clock_source.h` & `src/core/clock_source.c`
    - `src/core/time_accumulator.h` & `src/core/time_accumulator.c`
  - **Dependencies**: `P2-T04`.
  - **Responsibility Scope**: Abstract tick counters behind `ClockSourceVTable` (backed by SDL3 `SDL_GetPerformanceCounter` in production and manual step injection in `MockClock`); implement spiral-of-death clamping (`max_frame_clamp_seconds` from `@config://engine.cfg`) and render interpolation `alpha` (`[0.0, 1.0]`).
  - **Mandatory Tests**: `tests/core/test_clock_source.h` & `.c`, `tests/core/test_time_accumulator.h` & `.c`.

---

## Track B — Responsibility: `ROLE-PLAT` (Platform, Input & Spatial Audio Engineer)

- [ ] **`P3-T02` — Platform Window, Display & Event Abstraction Interfaces**
  - **Deliverables**:
    - `src/platform/platform_defs.h`
    - `src/platform/platform_events.h` & `src/platform/platform_events.c`
    - `src/platform/platform_window.h` & `src/platform/platform_window.c`
  - **Dependencies**: `P2-T04`, `P3-T01`.
  - **Responsibility Scope**: Define engine-owned `PlatformEvent` union (window resize, pixel-density DPI change, focus, close, keyboard scancode, UTF-8 text input, mouse motion/button/wheel, gamepad hotplug/axis/button), `PlatformWindowConfig` loaded solely from `@config://renderer.cfg`, and `PlatformBackendVTable`. Zero `<SDL3/...>` includes in `src/platform/*.h`!
  - **Mandatory Tests**: `tests/platform/test_platform_window.h` & `.c`.

- [ ] **`P3-T03` — Isolated SDL3 Platform Backend & Headless Mock Platform Backend**
  - **Deliverables**:
    - `src/platform/backend_sdl3/sdl3_platform_backend.h` & `.c`
    - `src/platform/backend_sdl3/sdl3_event_translator.h` & `.c`
    - `src/platform/backend_mock/mock_platform_backend.h` & `.c`
  - **Dependencies**: `P1-T03`, `P3-T02`.
  - **Responsibility Scope**: Wrap `SDL_InitSubSystem`, `SDL_CreateWindow`, High-DPI pixel size queries, `SDL_PollEvent`, and `SDL_GetBasePath`/`SDL_GetPrefPath` inside `backend_sdl3/`. Implement synthetic event queue injection in `mock_platform_backend.c`.
  - **Mandatory Tests**: `tests/platform/test_sdl3_event_translator.h` & `.c`, `tests/platform/test_mock_platform_backend.h` & `.c`.

- [ ] **`P3-T04` — Double-Buffered Input Device State Tracker**
  - **Deliverables**:
    - `src/input/input_defs.h`
    - `src/input/input_device_state.h` & `src/input/input_device_state.c`
  - **Dependencies**: `P3-T02`.
  - **Responsibility Scope**: Consume `PlatformEvent` batches to update `current` and `previous` frame states for keyboard, mouse, touch, and multi-slot gamepads; apply configurable radial stick deadzones and trigger thresholds from `@config://input.cfg`.
  - **Mandatory Tests**: `tests/input/test_input_device_state.h` & `.c` (edge transitions, focus-loss auto-release, radial deadzone math).

- [ ] **`P3-T05` — Dimension-Agnostic Action/Axis Mapper (`1D`, `2D`, `3D`) & Localized Binding Loader**
  - **Deliverables**:
    - `src/input/input_action_map.h` & `src/input/input_action_map.c`
    - `src/input/input_binding_loader.h` & `src/input/input_binding_loader.c`
    - `src/input/input_manager.h` & `src/input/input_manager.c`
    - External config: `data/configs/input_bindings.cfg` + prompt keys in `en-US.loc` / `tr-TR.loc`.
  - **Dependencies**: `P2-T06`, `P3-T04`.
  - **Responsibility Scope**: Map physical controls to interned `ActionId` triggers, `Axis1D`, `Axis2D` (`Vec2` 2D movement/aim), and **`Axis3D` (`Vec3` 3D movement/camera)** across stacked `InputContext` layers; persist runtime user rebindings to `@user://input_overrides.cfg`; resolve localized glyph/button names via `I18nContext`.
  - **Mandatory Tests**: `tests/input/test_input_action_map.c`, `test_input_binding_loader.c`, `test_input_manager.c` (with `.h` pairs).

- [ ] **`P3-T06` — `AudioBackend` VTable, SDL3 `SDL_AudioStream` Backend & Mock Audio Backend**
  - **Deliverables**:
    - `src/audio/audio_defs.h`
    - `src/audio/audio_backend.h` & `src/audio/audio_backend.c`
    - `src/audio/backend_sdl3/sdl3_audio_backend.h` & `.c`
    - `src/audio/backend_mock/mock_audio_backend.h` & `.c`
  - **Dependencies**: `P1-T03`, `P2-T04`.
  - **Responsibility Scope**: Abstract float32 PCM stream submission over SDL3 `SDL_AudioStream` and deterministic memory-capture `MockAudioBackend`, configured strictly from `@config://audio.cfg`.
  - **Mandatory Tests**: `tests/audio/test_mock_audio_backend.h` & `.c`.

- [ ] **`P3-T07` — Multi-Bus Audio Mixer & `Vec3` 3D-Ready Spatializer**
  - **Deliverables**:
    - `src/audio/audio_mixer.h` & `src/audio/audio_mixer.c`
    - `src/audio/audio_spatial3d.h` & `src/audio/audio_spatial3d.c`
    - `src/audio/audio_engine.h` & `src/audio/audio_engine.c`
  - **Dependencies**: `P3-T06`.
  - **Responsibility Scope**: Generation-indexed `VoiceHandle` pool, click-free gain ramping across configurable buses (`Master`, `Music`, `SFX`, `UI`, `Voice`), and `Vec3` listener/emitter distance attenuation + stereo panner supporting both 2D `(x, y, z_plane)` scenes and full 3D worlds without modification.
  - **Mandatory Tests**: `tests/audio/test_audio_mixer.c`, `test_audio_spatial3d.c`, `test_audio_engine.c` (with `.h` pairs).

---

## Track C — Responsibility: `ROLE-QA` (Headless Platform/Input/Audio Gate)

- [ ] **`P3-T08` — Headless Event-to-Action & Spatial Audio Integration Suite**
  - **Deliverables**: `tests/integration/test_headless_platform_input_audio.h` & `.c`.
  - **Dependencies**: `P3-T05`, `P3-T07`.
  - **Responsibility Scope**: Inject synthetic keyboard/gamepad events through `MockPlatformBackend`, verify context-stacked `Axis2D`/`Axis3D` outputs, runtime rebinding persistence into `MockVfsBackend`, localized binding labels in `en-US` and `tr-TR`, and `Vec3` spatial audio panning capture in `MockAudioBackend`.
