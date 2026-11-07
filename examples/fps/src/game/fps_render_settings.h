#ifndef GAME_FPS_RENDER_SETTINGS_H
#define GAME_FPS_RENDER_SETTINGS_H

#include "game/fps_defs.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "vfs/vfs_context.h"

typedef struct FpsViewmodelProfile {
    Vec3 offset;
    Vec3 rotation_degrees;
    float scale;
} FpsViewmodelProfile;

typedef struct FpsRenderSettings {
    float fov_degrees;
    float near_plane;
    float far_plane;
    Vec4 viewmodel_motion;
    Vec3 thermal_heat;
    Vec3 ceiling_lamp_dimensions;
    Vec3 light_response;
    uint32_t hud_reference_height;
    FpsViewmodelProfile weapons[FPS_WEAPON_COUNT];
} FpsRenderSettings;

ENGINE_NODISCARD EngineResult fps_render_settings_load(Allocator *allocator, VfsContext *vfs, FpsRenderSettings *out_settings);

#endif
