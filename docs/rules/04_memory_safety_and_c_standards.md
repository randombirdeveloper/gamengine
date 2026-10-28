# Rule Module 04: Memory Allocators, Frame Arenas, Error Handling & Safe C17

## 1. Scope and Binding Force

Because C provides direct hardware control without automatic garbage collection, deterministic memory ownership, explicit error propagation, and strict ISO C17 safety rules are mandatory across all subsystems.

---

## 2. Custom Allocator Architecture & Lifetime Discipline

### MUST DO

- **MUST DO [MEM-M01]**: Perform 100% of dynamic memory allocations through the engine `Allocator` VTable struct (`alloc`, `realloc_aligned`, `free_block`, `reset`), passing explicit byte alignment (`MEMORY_DEFAULT_ALIGNMENT_BYTES` or SIMD alignment `MEMORY_SIMD_ALIGNMENT_BYTES`).
- **MUST DO [MEM-M02]**: Partition engine allocations into four explicit lifetime domains configured via external `@config://memory.cfg`:
  1. **Permanent Engine Arena**: Allocated once at engine startup for core contexts (`VfsContext`, `ConfigStore`, `RhiDevice`, `InputManager`); freed solely at engine shutdown.
  2. **Scene / Level Arena**: Holds scene-scoped assets, tilemaps, level hierarchies, and spatial acceleration structures; bulk-reset in `O(1)` time on scene transitions.
  3. **Per-Frame Scratch Arena (`FrameArena`)**: Reset automatically at the start of every frame (`frame_arena_reset`); used for render command sorting, UI text formatting, temporary query lists, and physics contact manifolds.
  4. **Pool / SlotMap Allocator**: Fixed-size block pools for dynamically spawned/despawned entities, components, audio voices, and asset handles with zero heap fragmentation.
- **MUST DO [MEM-M03]**: Wrap all test-suite allocations in `TrackingAllocator` and assert at every test teardown that `active_allocation_count == COUNT_ZERO` and `active_allocated_bytes == SIZE_ZERO`.
- **MUST DO [MEM-M04]**: Enforce a **Zero OS Heap Allocation Hot-Loop Law**: Once a scene finishes loading, `update()`, `fixed_update()`, and `render()` phases must perform **zero** OS-level heap calls (`0` calls to `os_heap_allocator`).

### PROHIBITED

- **PROHIBITED [MEM-P01]**: Calling standard `<stdlib.h>` `malloc`, `calloc`, `realloc`, `free`, `_aligned_malloc`, or `aligned_alloc` anywhere outside the single low-level OS backing module `src/memory/os_memory_backend.c`.
- **PROHIBITED [MEM-P02]**: Using Variable Length Arrays (VLAs, e.g., `int buffer[runtime_count];`) or `alloca()`, which risk silent stack overflow crashes; compile with `-Wvla` as a fatal error.
- **PROHIBITED [MEM-P03]**: Transferring ambiguous pointer ownership across subsystems without an explicit `destroy` / `release` lifecycle pair symmetric with `create` / `acquire`.

---

## 3. Explicit `EngineResult` Error Handling

### MUST DO

- **MUST DO [MEM-M05]**: Return a strongly typed `EngineResult` status enum from every function that can fail due to invalid arguments, capacity exhaustion, allocation failure, missing config/locale keys, VFS I/O errors, or SDL3/RHI device errors.
- **MUST DO [MEM-M06]**: Annotate `EngineResult` (or every fallible public API declaration) with a portable `ENGINE_NODISCARD` attribute macro (`[[nodiscard]]` / `__attribute__((warn_unused_result))` / `_Check_return_`) in `src/core/compiler_attributes.h` so ignoring a return status fails compilation.
- **MUST DO [MEM-M07]**: Deliver output values from fallible functions via explicit `out_*` pointer parameters (`uint32_t *out_count`, `TextureHandle *out_handle`), validating all input and output pointers against `NULL` before dereferencing.
- **MUST DO [MEM-M08]**: Clean up partially acquired resources deterministically (structured cleanup sequence in reverse acquisition order) whenever an intermediate initialization step fails.

### PROHIBITED

- **PROHIBITED [MEM-P04]**: Calling `exit()`, `_Exit()`, `abort()`, or `assert()` to handle runtime, config, VFS, asset, or allocation failures inside engine modules. Recoverable or diagnostic errors must propagate upward via `EngineResult`.
- **PROHIBITED [MEM-P05]**: Casting fallible calls to `(void)` to silence `ENGINE_NODISCARD` warnings, returning magic integers (`-1`, `0`) as ad-hoc error codes, or relying on global `errno` across module boundaries.
- **PROHIBITED [MEM-P06]**: Using `setjmp` / `longjmp` anywhere in engine code.

---

## 4. Safe ISO C17 Language & Compiler Rules

### MUST DO

- **MUST DO [MEM-M09]**: Compile strictly as ISO C17 (`CMAKE_C_STANDARD 17`, `CMAKE_C_EXTENSIONS OFF`) with warnings treated as fatal errors:
  - **Clang / GCC**: `-Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wundef -Wvla -Wdouble-promotion -Wformat=2 -fno-common`
  - **MSVC**: `/W4 /WX /permissive- /we4244 /we4267 /we4456`
- **MUST DO [MEM-M10]**: Use fixed-width integer types from `<stdint.h>` (`uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`, `int32_t`, `int64_t`) and `<stddef.h>` `size_t` consistently instead of platform-varying `long`, `short`, or `unsigned`.
- **MUST DO [MEM-M11]**: Zero-initialize all local structs upon declaration (`SpriteBatchConfig config = {0};` or explicit designated initializers) to guarantee zero uninitialized padding or garbage fields.
- **MUST DO [MEM-M12]**: Perform bounded string and buffer operations exclusively via explicit length-checked `StringView` and `ByteSpan` primitives (`memcpy` after capacity verification).

### PROHIBITED

- **PROHIBITED [MEM-P07]**: Calling unsafe, unbounded C runtime functions: `strcpy`, `strncpy`, `strcat`, `strncat`, `sprintf`, `vsprintf`, `gets`, `scanf`, `sscanf`, `strtok`, `atoi`, `atol`, `atof`, `rand`, or `srand` (use the engine's deterministic PRNG `math/random_pcg.h` instead).
- **PROHIBITED [MEM-P08]**: Strict-aliasing violations (type-punning via raw pointer casts like `*(uint32_t *)&float_val`; use `memcpy` of `sizeof(uint32_t)` which C17 compilers lower to a single register move without UB), signed integer overflow, or unaligned pointer dereferences.
- **PROHIBITED [MEM-P09]**: Non-prototype empty parameter lists in C (`void foo()`); always write `void foo(void)`.

---

## 5. Reference Pattern: `Allocator` VTable & `EngineResult` Contract

`src/memory/allocator.h`:

```c
#ifndef MEMORY_ALLOCATOR_H
#define MEMORY_ALLOCATOR_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct AllocatorVTable {
    EngineResult (*allocate_aligned)(
        void *allocator_state,
        size_t size_bytes,
        size_t alignment_bytes,
        void **out_memory);
    EngineResult (*reallocate_aligned)(
        void *allocator_state,
        void *existing_memory,
        size_t old_size_bytes,
        size_t new_size_bytes,
        size_t alignment_bytes,
        void **out_memory);
    EngineResult (*free_aligned)(
        void *allocator_state,
        void *existing_memory,
        size_t size_bytes);
    EngineResult (*reset_all)(void *allocator_state);
} AllocatorVTable;

typedef struct Allocator {
    const AllocatorVTable *vtable;
    void *allocator_state;
} Allocator;

ENGINE_NODISCARD EngineResult allocator_alloc(
    Allocator *allocator,
    size_t size_bytes,
    size_t alignment_bytes,
    void **out_memory);

ENGINE_NODISCARD EngineResult allocator_free(
    Allocator *allocator,
    void *memory_block,
    size_t size_bytes);

#endif
```
