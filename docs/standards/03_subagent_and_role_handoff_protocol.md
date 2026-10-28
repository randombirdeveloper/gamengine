# Engineering Standard 03: Multi-Agent Responsibility Handoff & Parallel Execution Protocol

## 1. Purpose

The roadmap in [`docs/plan/`](../plan/00_master_roadmap_and_roles.md) separates all work across eight specialized engineering roles (`ROLE-INFRA`, `ROLE-CORE`, `ROLE-DATA`, `ROLE-PLAT`, `ROLE-WORLD`, `ROLE-RENDER`, `ROLE-SIM`, `ROLE-QA`). This protocol governs how single agents or multi-agent teams execute tasks without crossing responsibility boundaries or introducing integration conflicts.

---

## 2. Interface-First Contract Protocol (Parallelizing Roles Safely)

When two roles share a dependency edge (for example, `ROLE-RENDER` building `SpriteBatchPass` while `ROLE-WORLD` builds `AssetRegistry`), follow the **Three-Step Interface Handshake**:

1. **Step 1 — Header & `*_defs.h` Freeze**:
   - The upstream role publishes the `<= 300`-line `.h` interface, `*_defs.h` constants, and `Mock*` backend first.
2. **Step 2 — Parallel Independent Implementation**:
   - Upstream implements the production `.c` and its 4-tier unit test suite.
   - Downstream codes exclusively against the frozen `.h` VTable/struct contract and tests headlessly against the `Mock*` backend—zero waiting on SDL3 hardware wiring!
3. **Step 3 — Integration Gate (`ROLE-QA`)**:
   - `ROLE-QA` wires both modules together in `tests/integration/test_*.c` and verifies `0` leaked bytes and `0` warnings via `ninja` + `ctest`.

---

## 3. Strict Directory Ownership Boundaries

Before creating or editing any file, an agent operating under an assigned role **MUST** verify write permission against this boundary table:

| Assigned Role | Permitted Write Directories | Must Request Interface Change From |
| :--- | :--- | :--- |
| `ROLE-INFRA` | `CMakeLists.txt`, `CMakePresets.json`, `cmake/`, `.agents/` | Lead / User before altering compliance rules |
| `ROLE-CORE` | `src/main.c`, `src/core/`, `src/memory/`, `src/containers/` | `ROLE-INFRA` for new CMake targets |
| `ROLE-DATA` | `src/vfs/`, `src/config/`, `src/i18n/`, `src/log/`, `data/configs/`, `data/locales/` | `ROLE-CORE` for new container primitives |
| `ROLE-PLAT` | `src/platform/`, `src/input/`, `src/audio/` | `ROLE-DATA` for config/locale schema keys |
| `ROLE-WORLD` | `src/math/`, `src/ecs/`, `src/scene/`, `src/assets/`, `data/manifests/` | `ROLE-RENDER` for GPU upload descriptors |
| `ROLE-RENDER` | `src/renderer/`, `src/ui/`, `data/shaders/` | `ROLE-WORLD` for ECS/Asset interfaces |
| `ROLE-SIM` | `src/physics/`, `src/debug/`, `data/scenes/` | `ROLE-WORLD` for `Transform3D` / ECS phases |
| `ROLE-QA` | `tests/framework/`, `tests/fixtures/`, `tests/<domain>/`, `tests/integration/` | Module owner role if production bug is uncovered |

---

## 4. Mandatory Task Handoff Report Template

Whenever an agent or subagent completes a task ID (e.g., `P2-T06`), its completion message or commit summary **MUST** report objective verification metrics:

1. **Task ID & Role**: e.g., `P2-T06` (`ROLE-DATA`).
2. **Created / Modified File Pairs & Line Counts**: Confirming every `.c` pairs with `.h` and every file is `<= 300` lines.
3. **Compliance Verifier Output**: `COMPLIANCE_AUDIT_PASSED: 0 violations detected`.
4. **Ninja Build Status**: `0` errors, `0` warnings under `-Werror` / `/WX`.
5. **4-Tier Test Coverage Summary**: Count of passing nominal, boundary/`NULL`, OOM-sweep, and `0`-byte leak assertions.
6. **3D-Readiness Confirmation**: Verification that no 2D-only assumptions, hardcoded paths, hardcoded values, or hardcoded language strings were introduced.
