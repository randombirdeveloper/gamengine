#ifndef GAME_FPS_AIM_OPTICS_H
#define GAME_FPS_AIM_OPTICS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_defs.h"
#include "game/fps_aim_optics_defs.h"

typedef struct FpsCameraOptics {
    float fov_degrees;
    float aspect;
    float viewmodel_fov_degrees;
} FpsCameraOptics;

float fps_aim_optics_magnification(
    const FpsAimState *state,
    const FpsAimWeaponScope *scope);

float fps_aim_optics_effective_fov(
    float base_fov_degrees,
    float magnification);

float fps_aim_optics_look_scale(
    float magnification,
    float scope_sensitivity);

float fps_aim_optics_clamp_fov(
    float fov_degrees,
    float min_fov_degrees,
    float max_fov_degrees);

#endif
