# Architecture 08: CMake + Ninja Build Architecture, Headless Mocks & Test Framework

## 1. Mandatory CMake + Ninja Build Topology

All compilation, static compliance verification, and test execution run exclusively through **Ninja**, generated from modular CMake target definitions locked via `CMakePresets.json`.

### Preset Matrix (`CMakePresets.json`)

| Preset Name | Generator | Build Type | Purpose & Active Instrumentation |
| :--- | :--- | :--- | :--- |
| `ninja-debug` | `Ninja` | `Debug` | Daily development, `-O0 -g`, full debug symbols, `TrackingAllocator`, `-Werror` |
| `ninja-asan-ubsan` | `Ninja` | `Debug` | Mandatory memory/UB gate (`-fsanitize=address,undefined` or MSVC `/fsanitize=address`) |
| `ninja-headless-ci` | `Ninja` | `RelWithDebInfo` | Headless CI verification forcing `MockPlatform`, `MockRHI`, and `MockAudio` suites |
| `ninja-release` | `Ninja` | `Release` | Optimized shipping binary (`-O3` / `/O2`, LTO enabled, packed VFS archive support) |

### Modular Target Isolation (Enforcing Layer DAG at Link Time)

Each domain directory defines a focused static library with strict `PUBLIC`/`PRIVATE` include boundaries so illegal upward `#include`s fail instantly during `ninja` builds:

- `engine_foundation` (`core`, `memory`, `containers`, `math`) — Links zero SDL3 libraries!
- `engine_data` (`vfs`, `config`, `i18n`, `log`) — Links only `engine_foundation`.
- `engine_ecs_scene` (`ecs`, `scene`, `assets`) — Links `engine_data` and `engine_foundation`.
- `engine_rhi_interface` (`renderer/rhi`) — Header/interface contract linking only `engine_foundation`.
- `engine_backend_sdl3` (`platform/backend_sdl3`, `renderer/backend_sdl_gpu`, `audio/backend_sdl3`) — The **ONLY** production target linking `SDL3::SDL3` (`PRIVATE`)!
- `engine_backend_mock` (`platform/backend_mock`, `renderer/backend_mock_rhi`, `audio/backend_mock`, `vfs/backend_mock`) — Links zero OS/GPU libraries; powers fast deterministic tests.
- `engine_systems_2d` (`renderer/core`, `renderer/passes_2d`, `ui`, `input`, `audio`, `physics/common`, `physics/physics_2d`).
- `engine_runtime` (`core/engine_app.c` + `main.c`) — Final executable wiring SDL3 backends at bootstrap.

### Automated Ninja Compliance Gate Target

`CMakeLists.txt` registers a custom command target `compliance_audit` invoking `.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`. Both `engine_runtime` and `engine_test_runner` depend on `compliance_audit`, making it physically impossible for `ninja` to produce a binary from non-compliant code!

---

## 2. Zero-Dependency C17 Test Framework (`tests/framework/`)

To avoid third-party test macro bloat, magic numbers, or hidden `malloc` calls, the repository defines a lightweight, self-contained C17 test runner (`<= 300` lines per file, zero comments):

1. **`tests/framework/test_runner.h` / `.c`**:
   - Registers arrays of `TestSuiteDesc` and `TestCaseDesc` structs.
   - Wraps every single `TestCaseFn` execution in a fresh `TestContext` owning a dedicated `TrackingAllocator` and optional `FailingAllocator`.
   - Supports suite/case filtering via CLI flags and returns `EXIT_SUCCESS` (`0`) only when `failed_case_count == COUNT_ZERO` and `total_leaked_bytes == SIZE_ZERO`.
2. **`tests/framework/test_assertions.h` / `.c`**:
   - Explicit typed check functions (`test_check_true`, `test_check_result_eq`, `test_check_u32_eq`, `test_check_i64_eq`, `test_check_f32_near`, `test_check_vec3_near`, `test_check_str_view_eq`, `test_check_handle_valid`) recording source file, line number, and diagnostic context into `TestContext` without calling `abort()` mid-cleanup (ensuring teardown leak checks still execute!).

---

## 3. Deterministic Failure-Injection Pattern (OOM Sweep)

Every allocating subsystem must pass an **Automated OOM Allocation Sweep** in its Tier-3 test suite:

1. Run the target workflow once under `TrackingAllocator` to measure total allocation calls `total_allocs = N`.
2. Loop `fail_at_index` from `INDEX_FIRST` (`0`) up to `N - 1`:
   - Configure `FailingAllocator` over `TrackingAllocator` to return `ENGINE_RESULT_ERR_OUT_OF_MEMORY` on exact call `fail_at_index`.
   - Invoke the module function; verify it returns `ENGINE_RESULT_ERR_OUT_OF_MEMORY` cleanly without crashing or dereferencing `NULL`.
   - Assert `tracking_allocator_active_bytes() == SIZE_ZERO` (proving every allocation `0 .. fail_at_index - 1` was rolled back and freed cleanly!).

---

## 4. Headless Mock Verification Capabilities

| Mock Backend | Recorded & Assertable Telemetry in Unit/Integration Tests |
| :--- | :--- |
| `MockVfsBackend` | Virtual file tree in RAM, simulated read/write I/O failures at exact byte offsets, open file handle leak detection |
| `MockPlatformBackend` | Synthetic window resize, focus loss, DPI scale change, keyboard/mouse/gamepad event injection queue, deterministic `MockClock` |
| `MockRhiBackend` | Created/destroyed GPU buffer/texture/shader/pipeline handle counts, recorded render passes, bound pipelines, uploaded uniform matrices, draw call vertex/index counts |
| `MockAudioBackend` | Opened format parameters, listener `Vec3` pose history, mixed output sample RMS energy & clipping verification |
