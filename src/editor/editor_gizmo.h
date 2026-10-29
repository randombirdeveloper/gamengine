#ifndef EDITOR_EDITOR_GIZMO_H
#define EDITOR_EDITOR_GIZMO_H

#include "editor/editor_defs.h"
#include "math/mat4.h"
#include "math/quat.h"
#include "math/ray3.h"
#include "math/vec3.h"

typedef struct EditorGizmo {
    EditorTool tool;
    EditorMode mode;
    Vec3 position;
    Quat rotation;
    Vec3 scale;
    EditorGizmoAxis active_axis;
    EditorGizmoAxis hovered_axis;
    float handle_length;
    float handle_radius;
} EditorGizmo;

ENGINE_NODISCARD EngineResult editor_gizmo_init(
    EditorGizmo *gizmo);

ENGINE_NODISCARD EngineResult editor_gizmo_set_transform(
    EditorGizmo *gizmo,
    Vec3 position,
    Quat rotation,
    Vec3 scale);

ENGINE_NODISCARD EngineResult editor_gizmo_set_tool(
    EditorGizmo *gizmo,
    EditorTool tool);

ENGINE_NODISCARD EngineResult editor_gizmo_set_mode(
    EditorGizmo *gizmo,
    EditorMode mode);

ENGINE_NODISCARD EngineResult editor_gizmo_test_ray(
    EditorGizmo *gizmo,
    Ray3 ray,
    EditorGizmoAxis *out_axis,
    float *out_distance);

ENGINE_NODISCARD EngineResult editor_gizmo_set_active_axis(
    EditorGizmo *gizmo,
    EditorGizmoAxis axis);

#endif
