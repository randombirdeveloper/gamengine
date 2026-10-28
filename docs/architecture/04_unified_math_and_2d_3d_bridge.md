# Architecture 04: Unified Spatial Math, Camera Matrices & The 2D-to-3D Bridge

## 1. Solving the "2D Now, 3D Later" Architecture Problem

Most 2D engines hardcode `struct Transform { float x, y, rotation, scale_x, scale_y; }` and `struct Camera2D { float x, y, zoom; }` across their ECS, scene serializer, renderer, raycaster, and audio engine. When 3D is requested later, **80% of the engine has to be thrown away and rewritten**.

This engine prevents that trap completely by establishing a **Unified 3D Spatial Backbone** on Day 1, paired with a **Zero-Overhead 2D Ergonomic Adapter Layer**.

---

## 2. Canonical Coordinate System & Spatial Primitives (`src/math/`)

- **Handedness**: Right-Handed World Space (`+X` Right, `+Y` Up—or configurable `+Y` Down screen-orthographic mode via camera projection config—and `+Z` pointing out of screen / depth axis; NDC depth normalized to `[0.0, 1.0]` matching `SDL_GPU` Vulkan/D3D12/Metal conventions!).
- **Memory Alignment**: `Vec4`, `Quat`, and `Mat4` (column-major `float columns[4][4]`) align to `16` bytes (`MEMORY_SIMD_ALIGNMENT_BYTES`) for direct upload to GPU uniform buffers without CPU repacking.

### Core Math Modules (`<= 300` lines each)

| Module Pair | Responsibilities |
| :--- | :--- |
| `math/scalar_ops.h` / `.c` | Clamp, lerp, smoothstep, epsilon comparison, angle conversions (all tolerances from `math_defs.h`) |
| `math/vec2.h` / `.c` | 2D vector arithmetic, dot, perp-dot (2D cross), length, normalize, UV helpers |
| `math/vec3.h` / `.c` | 3D vector arithmetic, dot, cross, distance, project, reflect |
| `math/vec4.h` / `.c` | Homogeneous 4D coordinates and normalized linear RGBA color vectors |
| `math/quat.h` / `.c` | Unit quaternion rotation composition, axis-angle construction, `slerp`, vector rotation |
| `math/mat4.h` / `.c` | TRS composition, matrix multiply, affine/general inverse, `look_at_rh`, `ortho_rh_zo`, `perspective_rh_zo` |
| `math/aabb3.h` / `.c` | 3D axis-aligned bounding boxes (union, intersection, transform by `Mat4`); 2D bounds set `min.z / max.z` to layer thickness |
| `math/ray3.h` / `.c` | 3D ray-plane, ray-AABB3, and ray-sphere intersection (2D mouse picking intersects `Ray3` against the `Z = layer_z` plane!) |
| `math/frustum.h` / `.c` | 6-plane Gribb-Hartmann frustum extraction from any `view_projection` `Mat4` (culls both 2D orthographic sprites/chunks and 3D meshes identically!) |
| `math/transform3d.h` / `.c` | Canonical local & world TRS (`Vec3 position`, `Quat rotation`, `Vec3 scale`) -> `Mat4` builder |
| `math/transform2d_adapter.h` / `.c` | Ergonomic 2D getters/setters operating directly on `Transform3D` |

---

## 3. How 2D Maps Seamlessly Onto the Canonical 3D Transform

`src/math/transform2d_adapter.h`:

```c
#ifndef MATH_TRANSFORM2D_ADAPTER_H
#define MATH_TRANSFORM2D_ADAPTER_H

#include "math/transform3d.h"
#include "math/vec2.h"

typedef struct Pose2D {
    Vec2 position_xy;
    float depth_z;
    float rotation_radians;
    Vec2 scale_xy;
} Pose2D;

void transform2d_to_transform3d(const Pose2D *pose_2d, Transform3D *out_transform_3d);

void transform2d_extract_from_transform3d(const Transform3D *transform_3d, Pose2D *out_pose_2d);

void transform2d_translate_xy(Transform3D *transform_3d, Vec2 delta_xy);

void transform2d_rotate_z(Transform3D *transform_3d, float delta_radians);

#endif
```

### Why This Design Is Zero-Compromise

1. **Hardware Z-Sorting & Parallax for 2D**: Because `depth_z` is a first-class coordinate in `Transform3D.position.z`, 2D sprites can use either painter's sort keys OR true GPU depth-buffer testing (`SDL_GPU` depth attachment), and multi-layer 2.5D parallax backgrounds work out of the box!
2. **Mixed 2D + 3D Scenes**: A 3D character mesh, a 2D world-space health bar sprite, a 3D particle emitter, and a 2D tilemap can share parent-child `HierarchyComponent` relationships in the exact same scene graph because every entity outputs a canonical `Mat4 world_matrix`.

---

## 4. Unified Camera Architecture (`src/renderer/core/camera_system.h`)

A single `CameraDescriptor` struct drives every rendering mode in the engine:

```c
#ifndef RENDERER_CORE_CAMERA_TYPES_H
#define RENDERER_CORE_CAMERA_TYPES_H

#include "math/frustum.h"
#include "math/mat4.h"
#include "math/ray3.h"
#include "math/vec2.h"
#include "math/vec3.h"

typedef enum CameraProjectionKind {
    CAMERA_PROJECTION_ORTHOGRAPHIC = 1,
    CAMERA_PROJECTION_PERSPECTIVE = 2
} CameraProjectionKind;

typedef struct CameraOrthographicParams {
    float vertical_extent_world_units;
    float zoom_factor;
} CameraOrthographicParams;

typedef struct CameraPerspectiveParams {
    float vertical_fov_radians;
} CameraPerspectiveParams;

typedef struct CameraComponent {
    CameraProjectionKind projection_kind;
    float near_clip_distance;
    float far_clip_distance;
    float aspect_ratio;
    CameraOrthographicParams ortho;
    CameraPerspectiveParams perspective;
} CameraComponent;

typedef struct CameraFrameUniforms {
    Mat4 view_matrix;
    Mat4 projection_matrix;
    Mat4 view_projection_matrix;
    Mat4 inverse_view_projection_matrix;
    Vec3 camera_world_position;
    float pad_alignment;
    Frustum world_frustum;
} CameraFrameUniforms;

#endif
```

### Unified Screen-to-World Picking (`camera_screen_to_world_ray`)

- Whether the active camera is **2D Orthographic** (parallel rays along `-Z` starting at the unprojected `(world_x, world_y, near_z)` point) or **3D Perspective** (diverging rays originating at `camera_world_position` through the unprojected near/far frustum points), `camera_unproject_screen_ray(...)` returns a `Ray3`!
- 2D UI and 2D sprite picking simply intersect that `Ray3` with the target layer plane (`Z = sprite_z`) or `AABB3`, while 3D mesh/physics picking intersects the exact same `Ray3` against 3D BVH colliders.
