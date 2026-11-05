#ifndef GAME_FPS_HOSPITAL_MOTION_H
#define GAME_FPS_HOSPITAL_MOTION_H
#include "game/fps_hospital.h"

ENGINE_NODISCARD EngineResult fps_hospital_resolve_movement(const FpsHospital *hospital,
    Vec3 start, Vec3 desired, float radius, Vec3 *out_position);
#endif
