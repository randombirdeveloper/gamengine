#ifndef GAME_FPS_WEAPON_POSE_H
#define GAME_FPS_WEAPON_POSE_H

#include "game/fps_player.h"
#include "game/fps_weapon.h"
#include "math/mat4.h"
#include "math/quat.h"

typedef struct FpsWeaponPoseRequest {
    const FpsPlayer *player;
    const FpsWeaponInventory *weapons;
    float elapsed_seconds;
    float lower_weight;
    Quat camera_orientation;
} FpsWeaponPoseRequest;

typedef struct FpsWeaponPose {
    Mat4 model;
    Mat4 arms;
    Vec3 muzzle;
    Vec3 grip;
    Vec3 magwell;
} FpsWeaponPose;

ENGINE_NODISCARD EngineResult fps_weapon_pose_resolve(const FpsWeaponPoseRequest *request, FpsWeaponPose *out_pose);

#endif
