# Rule Module 01: Code Hygiene, Zero-Comment Law, 300-Line Ceiling & DRY

## 1. Scope and Binding Force

This module governs source formatting, physical file size ceilings, comment elimination, DRY (Don't Repeat Yourself) discipline, and self-documenting identifier conventions across every file in the repository. Violation of any clause triggers immediate automated rejection.

---

## 2. The Absolute Zero-Comment Law

### MUST DO

- **MUST DO [HYG-M01]**: Communicate 100% of code intent through explicit domain naming of `struct` types, fields, functions, parameters, `enum` tags, and `#define` constants.
- **MUST DO [HYG-M02]**: Place all architectural rationales, algorithm derivations, data-flow diagrams, API contracts, and usage guides exclusively in Markdown files under `docs/`.
- **MUST DO [HYG-M03]**: Delete obsolete or superseded code completely rather than deactivating it in place; rely on version control history for historical reference.

### PROHIBITED

- **PROHIBITED [HYG-P01]**: Writing single-line comments (`// ...`) anywhere in `.c`, `.h`, shader, or CMake/Ninja/script files.
- **PROHIBITED [HYG-P02]**: Writing block comments (`/* ... */`) or documentation-generator blocks (`/** ... */`, `/*! ... */`) anywhere in source or header files.
- **PROHIBITED [HYG-P03]**: Appending trailing comments to preprocessor directives (such as `#endif` with trailing text, `#else` annotations, or `#include` notes).
- **PROHIBITED [HYG-P04]**: Leaving `TODO`, `FIXME`, `HACK`, `NOTE`, `XXX`, license header comment banners, or commented-out code blocks anywhere in the repository.
- **PROHIBITED [HYG-P05]**: Inserting HTML comments inside Markdown documentation or `#` explanatory comments inside build, configuration, or automation scripts.

---

## 3. Strict 300-Line File Size Ceiling

### MUST DO

- **MUST DO [HYG-M04]**: Keep every file in the repository (`.c`, `.h`, test suites, `CMakeLists.txt`, scripts, skills, and documentation files) strictly at or below **`300` physical lines** (including blank lines).
- **MUST DO [HYG-M05]**: Target an operational sweet spot of `150` to `240` lines per file. When any file reaches `240` lines, split it along cohesive Single Responsibility boundaries before adding new functionality.
- **MUST DO [HYG-M06]**: Decompose growing subsystems into focused sibling modules within the same domain folder. For example, instead of letting `src/input/input_manager.c` exceed `300` lines, decompose into:
  - `src/input/input_defs.h`
  - `src/input/input_device_state.h` and `src/input/input_device_state.c`
  - `src/input/input_action_map.h` and `src/input/input_action_map.c`
  - `src/input/input_binding_loader.h` and `src/input/input_binding_loader.c`
  - `src/input/input_manager.h` and `src/input/input_manager.c`

### PROHIBITED

- **PROHIBITED [HYG-P06]**: Allowing any file to reach `301` or more lines under any circumstance, including test files or generated tables.
- **PROHIBITED [HYG-P07]**: Compressing multiple statements onto a single horizontal line, removing blank lines between functions, or writing unreadable dense macros to artificially game the `300`-line limit. One statement per line and clean vertical spacing remain mandatory.
- **PROHIBITED [HYG-P08]**: Keep function bodies bloated; no single C function may exceed `60` lines. Complex routines must delegate to cohesive `static` helper functions.

---

## 4. Strict DRY (Don't Repeat Yourself) Mandate

### MUST DO

- **MUST DO [HYG-M07]**: Maintain a Single Source of Truth for every data structure, constant definition, validation rule, serialization layout, error-mapping routine, and architectural state bank in `PROJECT_MEMORY.md`.
- **MUST DO [HYG-M08]**: Extract any logic pattern appearing two or more times—such as handle validation, bounds checking, buffer resizing, VFS reading, or matrix composition—into a shared, tested function or table-driven loop.
- **MUST DO [HYG-M09]**: Replace repetitive `if / else if` chains or copy-pasted registration calls with declarative constant descriptor tables (`const StructDescriptor table[]`) iterated uniformly.
- **MUST DO [HYG-M10]**: Share common test setup/teardown logic through reusable fixture modules under `tests/fixtures/` rather than duplicating initialization sequences across test files.

### PROHIBITED

- **PROHIBITED [HYG-P09]**: Copy-pasting code blocks across modules or between 2D and 3D pipelines with minor variable renames.
- **PROHIBITED [HYG-P10]**: Re-declaring identical `#define` constants, `typedef`s, or math conversion formulas in multiple headers.
- **PROHIBITED [HYG-P11]**: Writing parallel implementations of containers (linked lists, dynamic arrays, hash maps) inside individual subsystems instead of reusing `src/core/` containers.

---

## 5. Self-Documenting Identifier Convention

Because comments are strictly prohibited, naming carries 100% of semantic documentation weight.

### MUST DO

- **MUST DO [HYG-M11]**: Prefix every public symbol with its subsystem namespace to prevent C global symbol collisions and clarify ownership:

| Symbol Category | Mandatory Case Style | Compliant Example |
| :--- | :--- | :--- |
| Public Functions | `<module>_<verb>_<noun>` (`snake_case`) | `input_manager_poll_frame_events` |
| Private Functions | `static <verb>_<noun>` (`snake_case`) | `static translate_scancode_to_action` |
| Public Structs / Typedefs | `<Domain><Noun>` (`PascalCase`) | `InputManager`, `RhiGraphicsPipeline` |
| Struct Fields & Locals | Descriptive `snake_case` with units | `elapsed_seconds`, `vertex_capacity_bytes` |
| Preprocessor Constants | `<MODULE>_<CATEGORY>_<NAME>` | `INPUT_MAX_GAMEPAD_SLOTS` |
| Enum Types & Values | `PascalCase` type, `SCREAMING_SNAKE_CASE` values | `EngineResult`, `ENGINE_RESULT_OK` |
| Include Guards | `<DOMAIN>_<MODULE_NAME>_H` | `INPUT_INPUT_MANAGER_H` |

- **MUST DO [HYG-M12]**: Include explicit physical or memory units in numeric variable and field names (`_bytes`, `_count`, `_capacity`, `_index`, `_seconds`, `_milliseconds`, `_radians`, `_pixels`, `_normalized`).

### PROHIBITED

- **PROHIBITED [HYG-P12]**: Cryptic single-letter or abbreviated identifiers (`i`, `j`, `n`, `tmp`, `buf`, `ptr`, `mgr`, `val`, `ret`, `cb`, `dt`, `w`, `h`) anywhere in headers or function bodies. Use explicit names (`entity_index`, `column_index`, `element_count`, `scratch_buffer`, `elapsed_frame_seconds`, `viewport_width_pixels`).

---

## 6. Reference Pattern: Compliant Self-Documenting Header

`src/core/time_accumulator_defs.h`:

```c
#ifndef CORE_TIME_ACCUMULATOR_DEFS_H
#define CORE_TIME_ACCUMULATOR_DEFS_H

#define TIME_ACCUMULATOR_ZERO_SECONDS 0.0
#define TIME_ACCUMULATOR_MIN_STEP_SECONDS 0.0001
#define TIME_ACCUMULATOR_FIRST_STEP_COUNT 0U

#endif
```

`src/core/time_accumulator.h`:

```c
#ifndef CORE_TIME_ACCUMULATOR_H
#define CORE_TIME_ACCUMULATOR_H

#include <stdint.h>
#include "core/engine_result.h"

typedef struct TimeAccumulatorConfig {
    double fixed_step_seconds;
    double max_frame_clamp_seconds;
    uint32_t max_substeps_per_frame;
} TimeAccumulatorConfig;

typedef struct TimeAccumulator {
    TimeAccumulatorConfig config;
    double banked_seconds;
    double interpolation_alpha;
    uint32_t executed_substeps_this_frame;
} TimeAccumulator;

EngineResult time_accumulator_init(
    TimeAccumulator *accumulator,
    const TimeAccumulatorConfig *config);

EngineResult time_accumulator_advance(
    TimeAccumulator *accumulator,
    double raw_frame_delta_seconds,
    uint32_t *out_substep_count);

#endif
```
