# Architecture 02: Memory Domains, Generation Handles & Core Containers

## 1. Zero-Fragmentation Memory Strategy

Real-time game engines require predictable frame times and deterministic teardown. Subsystem code never touches OS `malloc`/`free`; instead, `src/memory/os_memory_backend.c` reserves large contiguous memory blocks at bootstrap (sized via `@config://memory.cfg`) and partitions them into specialized `Allocator` implementations.

---

## 2. Allocator Family Specifications

| Allocator Module | Backing Strategy | Complexity | Primary Engine Consumers |
| :--- | :--- | :--- | :--- |
| `memory/linear_arena` | Bump pointer with alignment padding; bulk reset or marker rollback | `O(1)` alloc, `O(1)` reset | `PermanentArena`, `SceneArena`, `FrameArena` |
| `memory/pool_allocator` | Intrusive free-list over uniform-sized aligned slots | `O(1)` alloc, `O(1)` free | Audio voices, physics bodies, command nodes |
| `memory/freelist_allocator` | Coalescing Segregated-Fit / TLSF-style variable-block allocator | `O(1)` amortized | Dynamic asset streaming buffers, hot-reload heaps |
| `memory/tracking_allocator` | Decorator wrapping any `Allocator`; records bytes, peak, count, alignment | `O(1)` wrapper | All unit/integration tests and debug telemetry |
| `memory/failing_allocator` | Decorator failing deterministically at configured allocation index `N` | `O(1)` wrapper | Tier-3 Out-Of-Memory failure-injection tests |

```mermaid
flowchart LR
    OS["os_memory_backend (Single OS Allocation Site)"] --> Track["TrackingAllocator"]
    Track --> Perm["PermanentArena"]
    Track --> Scene["SceneArena"]
    Track --> Frame["FrameArena (Reset Every Frame)"]
    Track --> Stream["FreeListAllocator (Asset Streaming)"]
```

---

## 3. Generation-Indexed Handle Architecture (`src/containers/handle.h`)

Passing raw pointers (`Texture *`, `Entity *`, `AudioClip *`) across subsystems causes use-after-free bugs when pools resize or assets hot-reload. Every shared resource is addressed via a **64-bit Generation-Indexed Handle Struct**:

`src/containers/handle_defs.h`:

```c
#ifndef CONTAINERS_HANDLE_DEFS_H
#define CONTAINERS_HANDLE_DEFS_H

#define HANDLE_INVALID_INDEX 0U
#define HANDLE_INVALID_GENERATION 0U
#define HANDLE_INITIAL_GENERATION 1U
#define HANDLE_TYPE_NONE 0U

#endif
```

`src/containers/handle.h`:

```c
#ifndef CONTAINERS_HANDLE_H
#define CONTAINERS_HANDLE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct ResourceHandle {
    uint32_t slot_index;
    uint16_t generation;
    uint16_t resource_type_id;
} ResourceHandle;

ResourceHandle resource_handle_make_invalid(uint16_t resource_type_id);

bool resource_handle_is_valid(ResourceHandle handle, uint16_t expected_type_id);

bool resource_handle_equals(ResourceHandle left_handle, ResourceHandle right_handle);

#endif
```

*(Note: Every domain wraps `ResourceHandle` in a distinct single-field struct—such as `typedef struct RhiTextureHandle { ResourceHandle raw; } RhiTextureHandle;`—providing compile-time type safety so a `RhiBufferHandle` can never be passed accidentally to a texture parameter!)*

### SlotMap Resolution Lifecycle (`src/containers/slot_map.h`)

1. **Acquire**: Pop free slot index -> Increment or initialize `slot.generation` -> Copy payload into contiguous dense data array -> Map sparse slot to dense index -> Return `ResourceHandle`.
2. **Resolve (`O(1)`)**: Check `handle.resource_type_id == map.resource_type_id`, `handle.slot_index < map.slot_capacity`, and `map.slots[handle.slot_index].generation == handle.generation`. If stale, return `ENGINE_RESULT_ERR_STALE_HANDLE`.
3. **Release (`O(1)` Swap-and-Pop)**: Increment `slot.generation` (instantly invalidating all existing copies of that handle anywhere in the engine!), swap-move the last dense element into the vacated dense slot so iteration stays 100% cache-contiguous, and update the moved element's sparse index.

---

## 4. Standard Engine Container Suite (`src/containers/`)

To enforce strict **DRY** (`[HYG-P11]`), no subsystem may hand-roll ad-hoc dynamic arrays or hash tables. All modules consume the core type-safe container suite:

1. **`DenseArray` (`dense_array.h` / `.c`)**:
   - Generic contiguous byte-stride dynamic buffer backed by an injected `Allocator *`, supporting explicit `reserve`, `push_back_copy`, `pop_back`, `swap_remove`, and `clear` without implicit global reallocation.
2. **`SlotMap` (`slot_map.h` / `.c`)**:
   - Combines sparse generation-validated indirection slots with a tightly packed dense payload array for `O(1)` handle lookup AND cache-friendly linear iteration.
3. **`HashTable` (`hash_table.h` / `.c`)**:
   - Open-addressed Robin-Hood hash table mapping `uint64_t` hashes (FNV-1a / WyHash) to `uint32_t` indices or fixed-stride payloads, pre-sized from config load factors to avoid mid-frame rehashing.
4. **`StringView` & `Utf8Span` (`core/string_view.h` / `.c`)**:
   - Non-owning `{ const char *bytes; size_t length_bytes; }` slice supporting `O(1)` substring slicing, prefix/suffix matching, and comparison without mutating buffers or requiring heap copies.
5. **`StringInternTable` (`string_intern.h` / `.c`)**:
   - Deduplicates repeated identifier strings (config keys, asset names, locale keys, shader uniform names, input action names) into canonical 32-bit `StringId` tokens inside an arena, turning runtime string comparisons into single-instruction `uint32_t` equality checks!
6. **`RingBuffer` (`ring_buffer.h` / `.c`)**:
   - Fixed-capacity FIFO queue used by synthetic event queues, audio command queues, and frame telemetry history.

---

## 5. Comprehensive `EngineResult` Taxonomy (`src/core/engine_result.h`)

Every error domain occupies a dedicated enum range mapped to localized diagnostic keys (never hardcoded prose in C):

- `ENGINE_RESULT_OK`
- `ENGINE_RESULT_ERR_INVALID_ARGUMENT`
- `ENGINE_RESULT_ERR_OUT_OF_MEMORY`
- `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED`
- `ENGINE_RESULT_ERR_NOT_FOUND`
- `ENGINE_RESULT_ERR_ALREADY_EXISTS`
- `ENGINE_RESULT_ERR_STALE_HANDLE`
- `ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND`
- `ENGINE_RESULT_ERR_VFS_PATH_TRAVERSAL_BLOCKED`
- `ENGINE_RESULT_ERR_VFS_IO_FAILURE`
- `ENGINE_RESULT_ERR_CONFIG_PARSE_SYNTAX`
- `ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION`
- `ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED`
- `ENGINE_RESULT_ERR_I18N_UTF8_MALFORMED`
- `ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE`
- `ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE`
- `ENGINE_RESULT_ERR_RHI_SHADER_INVALID`
- `ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT`
