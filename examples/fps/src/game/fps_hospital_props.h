#ifndef GAME_FPS_HOSPITAL_PROPS_H
#define GAME_FPS_HOSPITAL_PROPS_H
#include "game/fps_hospital.h"
#include "math/mat4.h"
#include "math/aabb3.h"
ENGINE_NODISCARD EngineResult fps_hospital_prop_geometry(
    const FpsHospital *hospital, uint32_t room, uint32_t kind, Mat4 *out_model, AABB3 *out_bounds);
ENGINE_NODISCARD EngineResult fps_hospital_prop_instance_geometry(
    const FpsHospitalPropInstance *instance, Mat4 *out_model, AABB3 *out_bounds);
ENGINE_NODISCARD EngineResult fps_hospital_prop_init_fridge(
    FpsHospitalPropInstance *out_instance, uint32_t room_index, Vec3 position, float yaw_degrees);
ENGINE_NODISCARD EngineResult fps_hospital_prop_fridge_body_geometry(
    const FpsHospitalPropInstance *instance, Mat4 *out_model, AABB3 *out_local_bounds, AABB3 *out_world_bounds);
ENGINE_NODISCARD EngineResult fps_hospital_prop_init_reed_wall(
    FpsHospitalPropInstance *out_instance, uint32_t room_index, Vec3 position, float yaw_degrees);
ENGINE_NODISCARD EngineResult fps_hospital_spawn_default_reed_walls(
    FpsHospital *hospital);
ENGINE_NODISCARD EngineResult fps_hospital_damage_prop(
    FpsHospital *hospital, uint32_t prop_index, uint32_t damage, bool *out_broken);
ENGINE_NODISCARD EngineResult fps_hospital_damage_props_in_radius(
    FpsHospital *hospital, Vec3 center, float radius, uint32_t damage, uint32_t *out_broken_count);
#endif
