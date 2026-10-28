# Phase 1 Tasklist: Toolchain, Ninja Build, Test Framework, Memory & Containers

## Phase 1 Objective

Establish the unbreakable build and verification foundation: CMake + Ninja + SDL3 target graph, strict `-Werror` compiler flags, the zero-dependency C17 test framework, deterministic custom memory allocators, generation-indexed handles, and core DRY containers.

---

## Track A — Responsibility: `ROLE-INFRA` (Build, Toolchain & CI Architect)

- [ ] **`P1-T01` — Root CMake + Locked Ninja Presets**
  - **Deliverables**: `CMakeLists.txt`, `CMakePresets.json`, `cmake/compiler_warnings.cmake`, `cmake/sdl3_dependency.cmake`.
  - **Responsibility Scope**: Enforce `CMAKE_C_STANDARD 17`, `CMAKE_C_EXTENSIONS OFF`, `"generator": "Ninja"` across `ninja-debug`, `ninja-asan-ubsan`, `ninja-headless-ci`, and `ninja-release`. Reject non-Ninja generators at configure time.
  - **Acceptance Gate**: `cmake --preset ninja-debug` and `ninja -C build/ninja-debug` succeed with zero warnings.

- [ ] **`P1-T02` — Ninja Pre-Build Compliance Audit Target**
  - **Deliverables**: `cmake/compliance_gate.cmake`.
  - **Dependencies**: `P1-T01`.
  - **Responsibility Scope**: Wire `.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1` as a mandatory custom Ninja target `compliance_audit` blocking all library and executable targets upon any rule violation.
  - **Acceptance Gate**: Introducing a test `//` comment or `301`-line dummy file causes `ninja` to fail immediately with an explicit violation diagnostic.

- [ ] **`P1-T03` — Isolated SDL3 Backend Target Linking**
  - **Deliverables**: `cmake/engine_targets.cmake`.
  - **Dependencies**: `P1-T01`.
  - **Responsibility Scope**: Configure `SDL3::SDL3` discovery/FetchContent and restrict SDL3 include paths strictly `PRIVATE` to `engine_backend_sdl3` so `engine_foundation` and `engine_data` cannot include `<SDL3/SDL.h>`.
  - **Acceptance Gate**: Attempting `#include <SDL3/SDL.h>` inside `src/core/` fails compilation.

---

## Track B — Responsibility: `ROLE-QA` (Test Framework & Fixture Lead)

- [ ] **`P1-T04` — Zero-Dependency Test Runner & Assertion Engine**
  - **Deliverables**:
    - `tests/framework/test_defs.h`
    - `tests/framework/test_runner.h` & `tests/framework/test_runner.c`
    - `tests/framework/test_assertions.h` & `tests/framework/test_assertions.c`
    - `tests/test_main.c`
  - **Dependencies**: `P1-T01`.
  - **Responsibility Scope**: Suite/case registry structs, CLI filter flags, structured assertion counters (`bool`, `int64`, `uint32`, `float` epsilon, `StringView`, `EngineResult`), and CTest registration. Zero comments, `<= 300` lines per file.
  - **Acceptance Gate**: `ctest --test-dir build/ninja-debug --output-on-failure` executes self-tests and reports exact pass/fail counts.

---

## Track C — Responsibility: `ROLE-CORE` (Core Primitives, Memory & Containers)

- [ ] **`P1-T05` — Compiler Attributes, Core Constants & `EngineResult`**
  - **Deliverables**:
    - `src/core/compiler_attributes.h`
    - `src/core/core_defs.h`
    - `src/core/engine_result.h` & `src/core/engine_result.c`
  - **Dependencies**: `P1-T01`, `P1-T04`.
  - **Responsibility Scope**: Define `ENGINE_NODISCARD`, `ENGINE_ALIGNAS`, semantic numeric/index/byte constants (`COUNT_ZERO`, `INDEX_FIRST`, `SIZE_ZERO`, `BYTE_MASK_ALL`), and `EngineResult` enum-to-locale-key lookup table (zero hardcoded prose!).
  - **Mandatory Tests**: `tests/core/test_engine_result.h` & `.c`.

- [ ] **`P1-T06` — `StringView`, `ByteSpan` & Deterministic Hashing**
  - **Deliverables**:
    - `src/core/string_view_defs.h`
    - `src/core/string_view.h` & `src/core/string_view.c`
    - `src/core/hash_fnv1a.h` & `src/core/hash_fnv1a.c`
  - **Dependencies**: `P1-T05`.
  - **Responsibility Scope**: Bounds-checked non-owning UTF-8/byte slices (`slice`, `equals`, `starts_with`, `trim`, `find_byte`) and 64-bit/32-bit FNV-1a deterministic hashing.
  - **Mandatory Tests**: `tests/core/test_string_view.h` & `.c`, `tests/core/test_hash_fnv1a.h` & `.c`.

- [ ] **`P1-T07` — `Allocator` VTable, OS Memory Backend, `TrackingAllocator` & `FailingAllocator`**
  - **Deliverables**:
    - `src/memory/memory_defs.h`
    - `src/memory/allocator.h` & `src/memory/allocator.c`
    - `src/memory/os_memory_backend.h` & `src/memory/os_memory_backend.c`
    - `src/memory/tracking_allocator.h` & `src/memory/tracking_allocator.c`
    - `src/memory/failing_allocator.h` & `src/memory/failing_allocator.c`
  - **Dependencies**: `P1-T05`.
  - **Responsibility Scope**: Isolate the **only** OS aligned allocation/free site inside `os_memory_backend.c`. Implement byte/count/peak/double-free tracking in `tracking_allocator.c` and deterministic `fail_on_nth_call` OOM injection in `failing_allocator.c`.
  - **Mandatory Tests**: `tests/memory/test_tracking_allocator.h` & `.c`, `tests/memory/test_failing_allocator.h` & `.c`, plus `tests/fixtures/fixture_memory.h` & `.c` (owned jointly with `ROLE-QA`).

- [ ] **`P1-T08` — `LinearArena`, `FrameArena`, `PoolAllocator` & `FreeListAllocator`**
  - **Deliverables**:
    - `src/memory/linear_arena.h` & `src/memory/linear_arena.c`
    - `src/memory/frame_arena.h` & `src/memory/frame_arena.c`
    - `src/memory/pool_allocator.h` & `src/memory/pool_allocator.c`
    - `src/memory/freelist_allocator.h` & `src/memory/freelist_allocator.c`
  - **Dependencies**: `P1-T07`.
  - **Responsibility Scope**: Power-of-two alignment padding, temporary arena savepoint markers, `O(1)` per-frame reset, uniform block free-list pools, and coalescing variable-size block allocation without fragmentation.
  - **Mandatory Tests**: `tests/memory/test_linear_arena.c`, `test_frame_arena.c`, `test_pool_allocator.c`, `test_freelist_allocator.c` (with `.h` pairs; testing alignment `16`/`32`/`64`, exhaustion, coalescing, and OOM).

- [ ] **`P1-T09` — Generation-Indexed `ResourceHandle` & Core DRY Containers**
  - **Deliverables**:
    - `src/containers/handle_defs.h`, `src/containers/handle.h` & `.c`
    - `src/containers/dense_array.h` & `.c`
    - `src/containers/slot_map.h` & `.c`
    - `src/containers/hash_table.h` & `.c`
    - `src/containers/string_intern.h` & `.c`
    - `src/containers/ring_buffer.h` & `.c`
  - **Dependencies**: `P1-T06`, `P1-T08`.
  - **Responsibility Scope**: Reusable type-safe data structures eliminating duplicated container logic across ECS, VFS, Config, `i18n`, Assets, and Renderer.
  - **Mandatory Tests**: 1:1 test suites under `tests/containers/` covering generation wrap-around, stale handle rejection, Robin-Hood hash collisions, tombstones, OOM sweeps, and zero leaks.
