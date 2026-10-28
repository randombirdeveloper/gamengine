# Architecture 05: Data-Oriented Sparse-Set ECS, System Scheduler & Scene Serialization

## 1. Dimension-Neutral Entity Component System (`src/ecs/`)

Because C lacks C++ templates, many C engines make the fatal mistake of hardcoding a mega-struct `struct Entity { bool has_sprite; Sprite sprite; bool has_collider2d; ... };`. That violates Open/Closed extensibility and traps the engine in 2D.

Instead, this engine implements a **Dynamic Sparse-Set ECS** in pure ISO C17 where **any module (2D, 3D, UI, Audio, or Gameplay) registers plain-old-data (`POD`) component structs dynamically at runtime** via `ComponentDescriptor`.

---

## 2. Internal ECS Storage Architecture

```mermaid
flowchart TD
    ER["EcsEntityPool (32-bit Index + 32-bit Generation)"]
    REG["ComponentRegistry (ComponentTypeId -> EcsSparseSet)"]
    SS1["SparseSet: Transform3DComponent (Dense SoA/AoS Array)"]
    SS2["SparseSet: Sprite2DComponent (Dense Array)"]
    SS3["SparseSet: StaticMesh3DComponent (Dense Array)"]
    CMD["EcsCommandBuffer (Deferred Spawn/Destroy/Add/Remove in FrameArena)"]

    ER --> REG
    REG --> SS1
    REG --> SS2
    REG --> SS3
    CMD --> ER
    CMD --> REG
```

### Core ECS Modules (`<= 300` lines each)

1. **`ecs/ecs_entity_pool.h` / `.c`**:
   - Manages 64-bit `EntityId` handles (`uint32_t entity_index`, `uint32_t generation`). Recycling a destroyed entity increments its generation, guaranteeing `O(1)` stale-entity rejection across physics triggers, UI callbacks, and scripts.
2. **`ecs/ecs_sparse_set.h` / `.c`**:
   - Each registered `ComponentTypeId` owns a paged sparse array (`entity_index -> dense_slot`) and a packed contiguous byte buffer (`dense_slot -> component_bytes`) plus `dense_entities[dense_slot]`.
   - Iteration across components runs sequentially through L1-cache-contiguous memory at hardware prefetch speed; addition, lookup, and swap-removal run in strict `O(1)` time.
3. **`ecs/ecs_query.h` / `.c`**:
   - Accepts `include_component_ids[]` and `exclude_component_ids[]`. Automatically picks the **smallest** included `EcsSparseSet` as the primary driver array and probes remaining sets in `O(1)`, yielding tight linear batch loops even with 100,000+ active entities.
4. **`ecs/ecs_command_buffer.h` / `.c`**:
   - Prevents iterator invalidation during system execution. Systems record structural mutations (`cmd_spawn_entity`, `cmd_despawn_entity`, `cmd_attach_component`, `cmd_detach_component`) into `FrameArena` buffers, flushed deterministically at phase barriers.
5. **`ecs/ecs_scheduler.h` / `.c`**:
   - Executes registered `EcsSystemDesc` callbacks grouped into ordered deterministic phases:
     - `ECS_PHASE_INPUT_TRANSLATE`
     - `ECS_PHASE_FIXED_PRE_PHYSICS`
     - `ECS_PHASE_FIXED_PHYSICS_STEP`
     - `ECS_PHASE_FIXED_POST_PHYSICS`
     - `ECS_PHASE_VARIABLE_GAMEPLAY`
     - `ECS_PHASE_ANIMATION_AND_UI`
     - `ECS_PHASE_TRANSFORM_PROPAGATION`
     - `ECS_PHASE_RENDER_EXTRACTION`

---

## 3. Unified Transform Hierarchy (`src/scene/scene_hierarchy.h`)

Parent-child relationships are stored via an explicit `HierarchyComponent` (`EntityId parent`, `EntityId first_child`, `EntityId next_sibling`, `uint16_t depth_level`).

- Topological sorting by `depth_level` ensures parents always compute `world_matrix = parent.world_matrix * local_trs_matrix` before children in a single linear pass—with **zero recursion** (eliminating stack-overflow risk on deep scene trees!).
- Works identically whether parenting a 2D sword sprite to a 2D hero hand, a 2D localized nameplate UI anchor to a 3D boss mesh, or a 3D wheel mesh to a 3D vehicle chassis.

---

## 4. Reflection-Driven Data Scene Serialization (`src/scene/property_reflection.h`)

To enforce **Zero Hardcoded Scenes or Entity Layouts**, every component registered with the ECS optionally supplies a declarative **C17 Property Reflection Table** using `offsetof`:

`src/scene/property_reflection.h`:

```c
#ifndef SCENE_PROPERTY_REFLECTION_H
#define SCENE_PROPERTY_REFLECTION_H

#include <stddef.h>
#include <stdint.h>

typedef enum PropertyFieldKind {
    PROPERTY_FIELD_BOOL = 1,
    PROPERTY_FIELD_INT32 = 2,
    PROPERTY_FIELD_UINT32 = 3,
    PROPERTY_FIELD_FLOAT32 = 4,
    PROPERTY_FIELD_VEC2 = 5,
    PROPERTY_FIELD_VEC3 = 6,
    PROPERTY_FIELD_VEC4 = 7,
    PROPERTY_FIELD_QUAT = 8,
    PROPERTY_FIELD_STRING_ID = 9,
    PROPERTY_FIELD_ASSET_ID = 10,
    PROPERTY_FIELD_ENTITY_REF = 11
} PropertyFieldKind;

typedef struct PropertyFieldDesc {
    const char *field_name;
    PropertyFieldKind field_kind;
    size_t byte_offset;
    size_t byte_size;
} PropertyFieldDesc;

typedef struct ComponentReflectionDesc {
    const char *component_type_name;
    uint32_t schema_version;
    size_t component_size_bytes;
    size_t component_alignment_bytes;
    const PropertyFieldDesc *fields;
    size_t field_count;
} ComponentReflectionDesc;

#endif
```

### Why Reflection Tables Keep 2D and 3D 100% Decoupled

- `scene_serializer.c` knows **zero** concrete gameplay, 2D, or 3D component headers! It iterates registered `ComponentReflectionDesc` tables generically to load/save `@scenes://level_01.scene` files, remap serialized `ENTITY_REF` IDs, resolve `ASSET_ID` manifest names, and validate `schema_version`.
- When Phase 8 introduces `StaticMesh3DComponent`, `PointLight3DComponent`, and `RigidBody3DComponent`, registering their `ComponentReflectionDesc` tables makes them immediately loadable from `.scene` files with **zero edits** to `scene_serializer.c`!
