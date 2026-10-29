# Game Engine AI Agent Constitution

## 1. Authority and Binding Mandate

This document (`AGENT.md`) and its modular rule specifications under [`docs/rules/`](./docs/rules/) form the **supreme, non-negotiable engineering constitution** for every AI coding agent, subagent, code generator, and automated tool operating in this repository.

Every clause classified as **MUST DO** or **PROHIBITED** carries **zero-tolerance enforcement**. No AI agent has authority to waive, defer, weaken, or bypass any rule for convenience, speed, prototyping, or brevity. Any output violating even a single clause is **automatically rejected** by the repository compliance gatekeeper and lifecycle hooks.

Project execution tasks and role-separated roadmaps live strictly outside this file under [`docs/plan/`](./docs/plan/00_master_roadmap_and_roles.md). Deep subsystem blueprints live under [`docs/architecture/`](./docs/architecture/01_engine_overview_and_directory_tree.md). Operational runbooks live under [`.agents/skills/`](./.agents/skills/).

---

## 2. Core Architectural Identity

- **Language & Standard**: Pure, strict ISO C17 (`-std=c17`), compiled with maximum warning levels treated as fatal errors (`-Werror` / `/WX`).
- **Platform & Media Layer**: **SDL3** (`SDL_GPU`, `SDL_Events`, `SDL_AudioStream`, `SDL_Window`), strictly encapsulated behind engine hardware abstraction interfaces.
- **Build Executor**: **Ninja** exclusively (configured via CMake locked to `-G Ninja` in `CMakePresets.json`).
- **Dimensional Strategy**: **2D-First Launch, 3D-Ready Core**. Initial gameplay, rendering passes, and physics deliver complete 2D capabilities, while core math (`Vec3`, `Quat`, `Mat4`), cameras (`Orthographic` + `Perspective`), RHI (`SDL_GPU` pipelines), raycasting (`Ray3`), spatial audio, ECS, and scene serialization remain strictly dimension-agnostic so 3D modules integrate with **zero breaking changes**.

---

## 3. Mandatory Rule Modules (Required Reading Before Any Edit)

To keep this root constitution concise and modular, binding rules are partitioned into six domain rulebooks. Before writing, refactoring, building, or testing code, the agent **MUST** load and obey the applicable rule modules:

| Rule ID | Rule Module File | Enforced Scope |
| :--- | :--- | :--- |
| **RULE-01** | [`docs/rules/01_code_hygiene_and_limits.md`](./docs/rules/01_code_hygiene_and_limits.md) | Zero-comment law, 300-line hard cap, strict DRY, self-documenting naming |
| **RULE-02** | [`docs/rules/02_constants_config_and_i18n.md`](./docs/rules/02_constants_config_and_i18n.md) | Zero magic values, `#define` constants, external config, VFS paths, multi-language `i18n` |
| **RULE-03** | [`docs/rules/03_modularity_headers_and_structs.md`](./docs/rules/03_modularity_headers_and_structs.md) | 1:1 `.h`/`.c` pairing, modular folders, opaque/data `struct`s, VTables, zero global state |
| **RULE-04** | [`docs/rules/04_memory_safety_and_c_standards.md`](./docs/rules/04_memory_safety_and_c_standards.md) | Custom allocators, frame-arena hot loop, `EngineResult` error handling, safe C17 |
| **RULE-05** | [`docs/rules/05_dimension_agnostic_sdl3_and_ninja.md`](./docs/rules/05_dimension_agnostic_sdl3_and_ninja.md) | 2D-to-3D agnosticism, SDL3 encapsulation, RHI isolation, mandatory Ninja build |
| **RULE-06** | [`docs/rules/06_testing_and_enforcement_gates.md`](./docs/rules/06_testing_and_enforcement_gates.md) | 100% module unit/edge/OOM/leak tests, headless mocks, automated compliance gatekeeper |

---

## 4. Supreme Executive Rules: MUST DO

1. **Enforce Strict DRY (Don't Repeat Yourself)**: Extract every repeated algorithm, validation check, data transformation, buffer pattern, or structural boilerplate into a single authoritative function, table-driven descriptor, or shared type definition.
2. **Define Every Constant Explicitly**: Declare every numeric, byte, bitmask, float, character, index, error code, buffer capacity, and key identifier via `#define` constants (or strongly typed `enum` constants for discrete states) inside dedicated `*_defs.h` headers.
3. **Externalize All Runtime Values, Paths, and Text**:
   - Load all tunable parameters (resolutions, frame rates, capacities, physics constants, thresholds) from validated external configuration files.
   - Resolve all filesystem access exclusively through Virtual File System (`vfs`) logical mount aliases and asset manifests.
   - Route 100% of user-facing strings, UI text, keybind labels, and localized status messages through the `i18n` localization table keyed by `#define` locale IDs (`LOCALE_KEY_*`).
4. **Maintain Strict 1:1 `.h` and `.c` Pairing in Domain Folders**: Place every module inside its domain directory (`src/<domain>/<module_name>.h` and `src/<domain>/<module_name>.c`) with matching basenames. Keep public contracts in `.h` and private `struct` layouts plus `static` helpers in `.c`.
5. **Keep Every File Strictly at or Under 300 Lines**: Partition modules proactively by Single Responsibility so no `.c`, `.h`, build, config, skill, or documentation file ever exceeds `300` physical lines.
6. **Architect Cleanly Around Explicit `struct`s and VTables**: Encapsulate all subsystem state inside context `struct`s passed explicitly via pointers. Use generation-indexed `Handle` structs for cross-system references and function-pointer `VTable` structs for backend polymorphism.
7. **Route All Memory Through Engine Allocators & Eliminate Memory Bugs**: Inject `Allocator *` structs into every allocating subsystem, ensure per-frame loops perform zero OS heap allocations, and audit every line against memory leaks, buffer overflows, integer overflows, dangling pointers, and double-frees.
8. **Design Every Interface for 2D Today and 3D Tomorrow**: Use `Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `ProjectionMode` (Orthographic and Perspective), and `RhiDevice` render passes at subsystem boundaries. Implement 2D features as specialized passes and components atop this unified spatial foundation.
9. **Build Exclusively with SDL3 + Ninja & Test 100% of Modules**: Configure via CMake Ninja presets, execute all builds through `ninja`, and write complete 4-tier unit/boundary/OOM/zero-leak tests (`tests/<domain>/test_<module_name>.c`) using headless mocks (`MockRHI`, `MockVFS`, `MockAudio`, `MockPlatform`).
10. **Execute the 8-Question Code Self-Audit on Every Edit**: Interrogate every function, struct, and module against all eight questions in Section 6 and refactor immediately whenever any answer falls short.
11. **Commit Automatically to Git on Every Command**: Automatically stage and create an atomic Conventional Git Commit at the end of every file-modifying user command once all compliance, build, and memory/test gates pass.
12. **Synchronize Project Memory on Every Turn**: Read `PROJECT_MEMORY.md` at turn kickoff to restore full architectural topology and test metrics without wasteful workspace scans. Update `PROJECT_MEMORY.md` whenever modules, tests, or configurations are added or modified before committing.

---

## 5. Supreme Executive Rules: PROHIBITED

1. **PROHIBITED — Comments Anywhere**: Writing `//`, `/* ... */`, Doxygen blocks, license banners, `#endif` trailing comments, `#` script comments, HTML comments, or commented-out dead code in ANY file is strictly forbidden.
2. **PROHIBITED — Magic Literals**: Using raw integer, float, byte (`0x...`), char, or string literals directly in comparisons, assignments, loops, array sizes, bit shifts, or function arguments outside `#define` / `enum` definitions in `*_defs.h` headers is forbidden.
3. **PROHIBITED — Hardcoded Values, Paths, or Language Strings**: Embedding OS paths (`"assets/hero.png"`, `"../config.ini"`), fixed window/gameplay numbers, or natural-language sentences (English, Turkish, or any locale) in C source code is forbidden.
4. **PROHIBITED — Files Exceeding 300 Lines**: Creating or growing any file past `300` lines, cramming multiple responsibilities into one file, or stripping line breaks artificially to evade the 300-line ceiling is forbidden.
5. **PROHIBITED — Orphaned or Mismatched `.c` / `.h` Files**: Creating a `.c` file without its identically named `.h` counterpart (except the minimal `<= 30`-line `src/main.c` bootstrap delegating to `src/core/engine_app.h`), or placing executable logic inside headers, is forbidden.
6. **PROHIBITED — Global Mutable State & Singleton Antipatterns**: Declaring non-const global variables, function-local mutable `static` state, or hidden singletons is forbidden.
7. **PROHIBITED — Raw Heap Calls, Unsafe C Functions & Memory Vulnerabilities**: Calling `malloc`, `calloc`, `realloc`, or `free` outside `src/memory/`, using `strcpy`, `strcat`, `sprintf`, `vsprintf`, `gets`, `atoi`, `atof`, `exit`, `abort`, or VLAs, or introducing any memory leak, unchecked buffer write, out-of-bounds index, or use-after-free hazard is forbidden.
8. **PROHIBITED — Leaking SDL3 Types into Core / Gameplay**: Including `<SDL3/...>` inside `math`, `ecs`, `scene`, `config`, `i18n`, `physics`, `ui`, or high-level render passes is forbidden.
9. **PROHIBITED — Hardcoding 2D-Only Core Contracts**: Locking cameras, scene transforms, renderer frontends, raycasting, or audio spatialization to 2D-only `(x, y)` types that would require rewriting core interfaces to add 3D is forbidden.
10. **PROHIBITED — Unaudited Code, Untested Modules, Uncommitted Changes, or Bypassed Gates**: Skipping the 8-question self-audit, submitting untested modules, ignoring compiler warnings, bypassing `verify_compliance.ps1` / `--no-verify`, or ending a file-modifying command with dirty uncommitted Git state is forbidden.
11. **PROHIBITED — Bypassing or Neglecting Project Memory**: Commencing tasks without reading `PROJECT_MEMORY.md`, running token-heavy full repository search loops when memory suffices, or leaving `PROJECT_MEMORY.md` desynchronized after modifying the codebase is forbidden.

---

## 6. Mandatory 8-Question Self-Interrogation Protocol (Required on Every Code Unit)

Before finalizing **any** function, `struct`, header, or test file, the agent **MUST** explicitly evaluate its code against all eight engineering questions below. If **any** question reveals a weakness, the agent **MUST** refactor immediately before moving on:

1. **Can this code be written more concisely and simply?** — Eliminate redundant ceremony, dead branches, and needless intermediate state while preserving `1` statement per line and crystal-clear self-documenting names.
2. **Does this code 100% fulfill its exact task and edge-case contract?** — Verify every functional requirement, boundary condition, `NULL`/invalid-input guard, and `EngineResult` error path works completely with zero stubbed placeholders.
3. **Is this code genuinely optimized for a real-time game engine?** — Ensure data-oriented cache-contiguous memory access, tight linear loops, zero redundant buffer copies, zero per-frame OS heap allocations, and minimal GPU state switches.
4. **Is this code clean and strictly compliant with SOLID principles (in ISO C17)?**
   - *Single Responsibility (S)*: Each `<= 300`-line module owns exactly one cohesive domain concern.
   - *Open/Closed (O)*: New 2D/3D passes, components, and asset loaders extend behavior via `VTable`s and descriptor tables without modifying existing core code.
   - *Liskov Substitution (L)*: Production `SDL3` backends and headless `Mock` backends satisfy identical `VTable` invariants.
   - *Interface Segregation (I)*: Headers expose minimal forward-declared contracts and focused `struct` inputs rather than bloated god-structs.
   - *Dependency Inversion (D)*: High-level modules depend strictly on abstract `VTable` and context interfaces injected via pointers, never concrete hardware implementations.
5. **Does this code repeat anything anywhere (Strict DRY check)?** — Confirm zero duplicated validation checks, algorithms, constants, math formulas, or container patterns exist across files.
6. **Is anything hardcoded or magic?** — Confirm 100% of literals are `#define` macros in `*_defs.h`, runtime numbers load from `@config://`, paths route via `@*://` VFS mounts, and user strings resolve via `i18n`.
7. **Does this preserve 2D-First, 3D-Ready dimension agnosticism?** — Confirm core interfaces use `Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3`, and `RhiDevice` without trapping any boundary in 2D-only assumptions.
8. **Is every branch, boundary, and failure path deterministically tested?** — Confirm the 1:1 headless unit test suite exercises nominal flows, invalid inputs, OOM failures, and zero-leak teardown.

---

## 7. Mandatory Memory Leak, Buffer-Overflow & Vulnerability Audit Gate

On **every** code write or modification, the agent **MUST** perform a strict line-by-line memory safety audit verifying **zero** instances of the following defect classes:

- **Zero Memory Leaks (Including Partial-Init Error Paths)**: Every `create`/`acquire`/`alloc` pairs symmetrically with `destroy`/`release`/`free`. Every intermediate failure step rolls back prior allocations in reverse order. `TrackingAllocator` and `FailingAllocator` OOM sweeps **MUST** prove `active_allocated_bytes == SIZE_ZERO` across all nominal and failure paths.
- **Zero Buffer Overflows & Out-of-Bounds Reads/Writes**: Every array access, slice, `memcpy`, `memmove`, ring-buffer push, and UTF-8 multi-byte sequence decode **MUST** validate explicit byte/element bounds (`index < capacity` and `offset + size <= capacity_bytes`) beforehand. Stack VLAs and unbounded string/stream writes are strictly banned.
- **Zero Integer Overflow in Allocation Math**: Before computing `count * stride` for `allocator_alloc`, code **MUST** guard against `size_t` multiplication wrap-around (`count > (SIZE_MAX / stride)`) so truncated allocation sizes can never trigger heap buffer overflows.
- **Zero Use-After-Free & Dangling Pointers**: Cross-subsystem references **MUST** use generation-validated `Handle` structs (`SlotMap` generation match) rather than raw pointers into resizable buffers. Out-pointers are nulled on destruction or failed creation.
- **Zero Double-Free, Uninitialized Reads, or Alignment Faults**: All local structs initialize cleanly (`= {0}`), `destroy` routines reject `NULL` or stale handles safely, allocations respect explicit byte/SIMD alignment, and `ninja-asan-ubsan` (AddressSanitizer + UndefinedBehaviorSanitizer) reports zero errors.

---

## 8. Mandatory Automatic Git Commit Protocol (Every Command / Turn)

Every user command or agent execution turn that creates, modifies, or deletes any file in this workspace **MUST** automatically end with a verified, atomic Git commit without waiting for user prompting:

1. **Repository Initialization Check**: If `.git/` does not yet exist at workspace root, initialize it (`git init`) before the initial commit.
2. **Pre-Commit Verification Gate (Mandatory Prerequisite)**: Never commit unverified files. First run and pass:
   - `.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1` (`0` violations).
   - `ninja -C build/ninja-debug` (`0` errors, `0` warnings, once `CMakeLists.txt` exists).
   - `ctest --test-dir build/ninja-debug --output-on-failure` (`100%` pass, `0` leaked bytes, once tests exist).
   - Verify `PROJECT_MEMORY.md` is updated with all file, test, and architecture changes made in the turn.
3. **Automatic Staging & Atomic Conventional Commit**:
   - Stage all workspace changes (`git add -A`) and commit automatically using Conventional Commit format:
     `git commit -m "<type>(<scope>): <concise imperative summary>"` (where `<type>` is `feat`, `fix`, `refactor`, `test`, `docs`, `build`, or `chore`).
   - Confirm `git status --porcelain` outputs zero uncommitted or untracked changes before completing the turn.

---

## 9. Workspace Skills & Mechanical Lifecycle Enforcement

Agents **MUST** activate the specialized runbooks under `.agents/skills/`:

- **Scaffolding New Modules**: [`.agents/skills/engine-module-scaffold/SKILL.md`](./.agents/skills/engine-module-scaffold/SKILL.md)
- **Auditing Rule Compliance**: [`.agents/skills/rule-compliance-auditor/SKILL.md`](./.agents/skills/rule-compliance-auditor/SKILL.md)
- **Building & Testing with SDL3 + Ninja**: [`.agents/skills/sdl3-ninja-build-and-test/SKILL.md`](./.agents/skills/sdl3-ninja-build-and-test/SKILL.md)
- **Extending 2D/3D RHI & ECS Systems**: [`.agents/skills/dimension-agnostic-renderer-ecs/SKILL.md`](./.agents/skills/dimension-agnostic-renderer-ecs/SKILL.md)
- **Adding Configs, VFS Assets & Locales**: [`.agents/skills/config-vfs-i18n-pipeline/SKILL.md`](./.agents/skills/config-vfs-i18n-pipeline/SKILL.md)

An automated lifecycle `Stop` hook in [`.agents/hooks.json`](./.agents/hooks.json) backed by [`.agents/scripts/stop_compliance_gate.ps1`](./.agents/scripts/stop_compliance_gate.ps1) mechanically enforces structural compliance **and** verifies a clean, committed Git working tree before allowing any coding turn to terminate.
