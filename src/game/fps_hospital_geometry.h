#ifndef GAME_FPS_HOSPITAL_GEOMETRY_H
#define GAME_FPS_HOSPITAL_GEOMETRY_H

#include "game/fps_hospital.h"
#include "game/fps_hospital_geometry_defs.h"
#include "math/aabb3.h"
#include "math/ray3.h"

ENGINE_NODISCARD EngineResult fps_hospital_room_solids(
    const FpsHospital *hospital, uint32_t room_index,
    AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY], size_t *out_count);
ENGINE_NODISCARD EngineResult fps_hospital_raycast(
    const FpsHospital *hospital, Ray3 ray, float maximum_distance, float *out_distance, bool *out_hit);

uint32_t fps_hospital_solid_door_index(const FpsHospital *hospital, AABB3 solid);

#endif
