#ifndef GAME_FPS_SURFACE_QUERY_H
#define GAME_FPS_SURFACE_QUERY_H
#include "game/fps_hospital_geometry.h"
#include "game/fps_feedback_events.h"
#include "math/mat4.h"
typedef enum FpsSurfaceKind {
    FPS_SURFACE_FLOOR, FPS_SURFACE_CEILING, FPS_SURFACE_WALL, FPS_SURFACE_DOOR, FPS_SURFACE_PROP, FPS_SURFACE_NPC, FPS_SURFACE_LIGHT
} FpsSurfaceKind;
typedef enum FpsSurfaceMaterial { FPS_MATERIAL_CONCRETE, FPS_MATERIAL_METAL, FPS_MATERIAL_WOOD, FPS_MATERIAL_FLESH } FpsSurfaceMaterial;
typedef enum FpsSurfaceMask { FPS_SURFACE_BLOCK_MOVE = 1U, FPS_SURFACE_BLOCK_SHOT = 2U } FpsSurfaceMask;
typedef struct FpsWorldSurface {
    FpsSurfaceKind kind;
    FpsObjectRef receiver;
    FpsSurfaceMaterial material;
    Mat4 transform;
    AABB3 bounds;
    AABB3 local_bounds;
    uint32_t collision_mask;
    uint32_t model_kind;
} FpsWorldSurface;
typedef struct FpsSurfaceList {
    FpsWorldSurface entries[FPS_HOSPITAL_SOLID_CAPACITY];
    size_t count;
} FpsSurfaceList;
typedef struct FpsSurfaceHit {
    FpsWorldSurface surface;
    Vec3 position;
    Vec3 local_position;
    Vec3 normal;
    float distance;
    bool hit;
} FpsSurfaceHit;
ENGINE_NODISCARD EngineResult fps_surface_query_room(const FpsHospital *hospital, uint32_t room, FpsSurfaceList *out_surfaces);
ENGINE_NODISCARD EngineResult fps_surface_query_ray(const FpsHospital *hospital, Ray3 ray, float maximum, FpsSurfaceHit *out_hit);
ENGINE_NODISCARD EngineResult fps_surface_query_receiver(const FpsHospital *hospital, FpsObjectRef receiver, FpsWorldSurface *out_surface);
#endif
