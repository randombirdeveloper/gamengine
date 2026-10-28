---
name: engine-module-scaffold
description: >-
  Standardized procedure for scaffolding any new C17 game engine module (.h, _defs.h, .c)
  and its mandatory 1:1 unit test suite (test_*.h, test_*.c) in strict compliance with
  the 300-line cap, zero-comment law, zero-magic-literal rule, Allocator injection, and Ninja build registration.
---

# Engine Module Scaffold Skill

Activate this skill whenever creating a new engine module or splitting an existing module approaching `240` lines.

---

## 1. Pre-Creation Checklist

1. Identify the exact domain folder under `src/<domain>/` according to [`docs/architecture/01_engine_overview_and_directory_tree.md`](../../../docs/architecture/01_engine_overview_and_directory_tree.md).
2. Verify layer dependency rules: confirm the new module will only `#include` headers from equal or lower layers in the architectural DAG.
3. Verify Single Responsibility: ensure the complete implementation will comfortably remain between `100` and `240` lines (`300` lines is an unbreakable hard ceiling).

---

## 2. Four-File Module Creation Procedure

Every standard engine module consists of four synchronized files (plus optional `<module>_defs.h` when domain constants are required):

### Step 1: Create `src/<domain>/<module>_defs.h`

Place **all** `#define` numeric, byte, bitmask, capacity, and string-key constants here so zero raw literals ever appear in `.c` files:

```c
#ifndef INPUT_ACTION_MAP_DEFS_H
#define INPUT_ACTION_MAP_DEFS_H

#define INPUT_ACTION_MAP_MIN_CAPACITY 1U
#define INPUT_ACTION_MAP_MAX_CAPACITY 512U
#define INPUT_ACTION_MAP_AXIS_NEUTRAL_F32 0.0F
#define INPUT_ACTION_MAP_FIRST_INDEX 0U

#endif
```

### Step 2: Create `src/<domain>/<module>.h`

- Open with `#ifndef <DOMAIN>_<MODULE>_H` / `#define <DOMAIN>_<MODULE>_H` and close with bare `#endif` (no trailing comment).
- Forward-declare opaque structs (`typedef struct InputActionMap InputActionMap;`) or POD config structs.
- Inject `Allocator *allocator` explicitly for any module managing memory.
- Return `ENGINE_NODISCARD EngineResult` for every fallible operation.

```c
#ifndef INPUT_INPUT_ACTION_MAP_H
#define INPUT_INPUT_ACTION_MAP_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct InputActionMapConfig {
    uint32_t max_action_capacity;
} InputActionMapConfig;

typedef struct InputActionMap InputActionMap;

ENGINE_NODISCARD EngineResult input_action_map_create(
    Allocator *allocator,
    const InputActionMapConfig *config,
    InputActionMap **out_map);

ENGINE_NODISCARD EngineResult input_action_map_destroy(
    InputActionMap *action_map);

#endif
```

### Step 3: Create `src/<domain>/<module>.c`

- **First line MUST be** `#include "<domain>/<module>.h"` to prove header self-containment.
- Define private struct fields inside `.c`.
- Declare all internal helper functions `static`.
- Validate all pointer arguments against `NULL` and bounds against `*_defs.h` constants.
- Write **zero** `//` or `/* */` comments and **zero** raw numeric or string literals.

### Step 4: Create `tests/<domain>/test_<module>.h` and `tests/<domain>/test_<module>.c`

Mirror the exact domain directory under `tests/` and implement all **four mandatory test tiers**:

1. **Tier 1 (Functional)**: Nominal create, mutate, query, multi-instance isolation, and destroy lifecycle.
2. **Tier 2 (Boundary & Invalid Args)**: `NULL` pointers for every argument, `0` and `MAX + 1` config capacities, stale generation handles.
3. **Tier 3 (Failure Injection)**: Loop `FailingAllocator` across every allocation point `0 .. N - 1`, verifying `ENGINE_RESULT_ERR_OUT_OF_MEMORY` and `0` partial leaks.
4. **Tier 4 (Zero-Leak Teardown)**: Assert `TrackingAllocator` reports `0` active bytes and `0` active blocks after teardown.

---

## 3. Build Registration & Verification Steps

1. Add exact file paths explicitly to the owning domain target in `CMakeLists.txt` / `cmake/engine_targets.cmake` (never use `file(GLOB ...)`).
2. Register `test_<module>_register_suite` in `tests/test_main.c` (or domain suite aggregator).
3. Run the compliance auditor:
   `powershell -NoProfile -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`
4. Build and run tests via Ninja:
   `ninja -C build/ninja-debug && ctest --test-dir build/ninja-debug --output-on-failure`

---

## 4. Complete Reference Implementations

- **5-File Golden Module Example (`_defs.h`, `.h`, `.c`, `test_.h`, `test__defs.h`)**: [`references/complete_module_example.md`](./references/complete_module_example.md)
- **C17 Reverse Cleanup, Table-Driven DRY & OOM Sweep Idioms**: [`docs/standards/01_c17_idioms_and_error_cleanup.md`](../../../docs/standards/01_c17_idioms_and_error_cleanup.md)
