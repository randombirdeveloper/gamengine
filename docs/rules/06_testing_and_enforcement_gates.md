# Rule Module 06: Exhaustive Testing, Headless Mocks & Unbreakable Enforcement Gates

## 1. Scope and Binding Force

This module defines the zero-exception testing mandate and the automated mechanical enforcement gates that render every rule in `AGENT.md` and `docs/rules/01..06` unviolatable.

---

## 2. Exhaustive 1:1 Module Testing Mandate

No module, function, edge case, or error path is exempt from automated testing.

### MUST DO

- **MUST DO [TST-M01]**: Create a corresponding automated unit test module `tests/<domain>/test_<module_name>.c` (paired with `tests/<domain>/test_<module_name>.h` exposing its `TestSuiteDesc` registration entry) for **every single** `src/<domain>/<module_name>.c` file in the codebase.
- **MUST DO [TST-M02]**: When a module's test coverage approaches the `300`-line file limit, split tests cleanly into focused companion suites (e.g., `test_input_manager_core.c`, `test_input_manager_edge.c`, `test_input_manager_oom.c`), each `<= 300` lines and paired with its `.h` header.
- **MUST DO [TST-M03]**: Cover **all four mandatory verification tiers** for every module:
  1. **Tier 1 — Functional & State Invariants**: Verify every public API function across nominal workflows, state transitions, multi-instance isolation, and mathematical/data accuracy.
  2. **Tier 2 — Boundary & Invalid Argument Guards**: Test `NULL` pointers for every pointer parameter, `COUNT_ZERO` capacities, maximum boundary capacities, out-of-range indices, stale generation handles (use-after-free detection), UTF-8 multi-byte boundaries, and empty streams.
  3. **Tier 3 — Deterministic Failure Injection**: Inject `FailingAllocator` (configured to fail on allocation `1..N`), corrupted VFS byte streams, missing config/locale keys, and simulated `MockRHI` / `MockAudio` backend errors, asserting clean `EngineResult` error return and zero partial resource leaks.
  4. **Tier 4 — Zero-Leak Memory Audit**: Execute every test case inside a `TrackingAllocator` fixture that automatically fails the test if `leaked_bytes != SIZE_ZERO`, `double_free_count != COUNT_ZERO`, or `alignment_violation_count != COUNT_ZERO`.
- **MUST DO [TST-M04]**: Build and maintain integration tests under `tests/integration/` verifying multi-subsystem pipelines end to end (Config -> VFS -> i18n -> ECS -> RHI SpriteBatch command capture -> Fixed-Step Physics -> Teardown).
- **MUST DO [TST-M05]**: Ensure 100% of unit and integration tests execute deterministically in **headless mode** (`0` physical windows opened, `0` real audio devices required, `0` wall-clock `sleep` calls—using `MockClock` deterministic time stepping) and complete in milliseconds.

### PROHIBITED

- **PROHIBITED [TST-P01]**: Marking any task or module complete while any public function, branch, or error return lacks automated tests.
- **PROHIBITED [TST-P02]**: Writing "smoke-only" placeholder tests (`ASSERT_TRUE(true)`) or disabling/skipping failing tests to make a build green.
- **PROHIBITED [TST-P03]**: Using magic numbers or inline string literals inside test assertions unless defined via named `#define` constants in `test_*_defs.h`! Test code obeys the **exact same** 300-line, zero-comment, zero-magic-literal, `.h`/`.c` pairing, and DRY rules as `src/` production code.

---

## 3. Unbreakable Mechanical Enforcement Architecture

Rules in this repository are enforced mechanically across **three independent, mandatory layers** so no AI agent can bypass them.

### Layer 1: Static & Structural Compliance Verifier Script

The executable auditor [`.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`](../../.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1) scans the entire workspace and exits with a non-zero fatal code if any of the following violations exist:

| Check ID | Audited Invariant | Failure Trigger |
| :--- | :--- | :--- |
| `CHK-LINES` | `<= 300` physical lines per file | Any file in `src/`, `tests/`, `docs/`, `.agents/`, or root has `> 300` lines |
| `CHK-NOCOMMENT` | Zero comments anywhere | Any `.c`, `.h`, `.cmake`, `CMakeLists.txt`, or `.ps1` contains `//`, `/*`, `*/`, or `#` comments |
| `CHK-PAIRING` | 1:1 `.h` / `.c` filename match | Any `.c` file (except `src/main.c`) lacks an identically named `.h` in its folder |
| `CHK-MAINCAP` | Minimal bootstrap entrypoint | `src/main.c` exceeds `30` lines |
| `CHK-MAGIC` | Zero magic numbers / strings in `.c` | Raw numeric or quoted string literals appear inside `.c` executable statements |
| `CHK-BANNED-API` | Zero raw heap or unsafe CRT calls | `malloc`, `calloc`, `realloc`, `free` (outside `os_memory_backend.c`), `strcpy`, `sprintf`, `gets`, `atoi`, `exit`, `abort` |
| `CHK-SDL-LEAK` | Strict SDL3 backend isolation | `#include <SDL3/` appears outside `src/platform/backend_sdl3/`, `src/renderer/backend_sdl_gpu/`, `src/audio/backend_sdl3/`, or `src/vfs/backend_sdl3_storage/` |
| `CHK-GLOBAL` | Zero mutable global / `static` state | Non-`const` file-scope or local `static` mutable variable declarations |
| `CHK-TEST-MIRROR` | 1:1 test file existence | Any `src/<domain>/<module>.c` lacks `tests/<domain>/test_<module>.c` |

### Layer 2: Active Agent Lifecycle `Stop` Hook

Configured in [`.agents/hooks.json`](../../.agents/hooks.json) and backed by [`.agents/scripts/stop_compliance_gate.ps1`](../../.agents/scripts/stop_compliance_gate.ps1):

- Fires automatically whenever the AI agent attempts to finish a conversation turn (`Stop` lifecycle event).
- Runs the full compliance audit across workspace files **and** verifies that all workspace modifications have been committed cleanly to Git (`git status --porcelain` empty, per `AGENT.md` Section 8).
- If **any** rule violation or uncommitted file change is detected, returns `{"decision": "continue", "reason": "..."}` to the agent runtime, **physically blocking turn completion** and forcing the agent to fix every violation and create the mandatory atomic Git commit immediately.

### Layer 3: Ninja Build & Sanitizer Gate

- `ninja -C build` executes `compliance_audit` as a prerequisite dependency before linking engine binaries, compiles all targets under `-Werror` / `/WX`, and builds all test executables.
- `ctest --test-dir build --output-on-failure` runs 100% of unit and integration suites under `TrackingAllocator` and AddressSanitizer / UndefinedBehaviorSanitizer presets.

---

## 4. Mandatory Agent Self-Audit Protocol

### MUST DO

- **MUST DO [TST-M06]**: Before reporting completion of any coding step to the user, run the verification sequence in full and inspect every line of output.
- **MUST DO [TST-M07]**: If any file reaches `> 240` lines during editing, refactor and split it into clean sub-modules **before** running the final verification gate.

### PROHIBITED

- **PROHIBITED [TST-P04]**: Modifying, weakening, deleting, or disabling `.agents/hooks.json`, `.agents/scripts/stop_compliance_gate.ps1`, `.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`, or compiler `-Werror` flags to force non-compliant code past the gates. Tampering with enforcement gates is a **critical constitutional breach**.
