#ifndef GAME_FPS_WEAPON_SETTINGS_H
#define GAME_FPS_WEAPON_SETTINGS_H

#include "game/fps_defs.h"
#include "math/vec3.h"
#include "game/fps_render_settings.h"
#include "vfs/vfs_context.h"
#include "game/fps_reload_timeline.h"

typedef struct FpsWeaponProfile {
    uint32_t damage;
    uint32_t backstab_damage;
    uint32_t magazine_capacity;
    uint32_t reserve_ammo;
    uint32_t pellet_count;
    float fire_interval_seconds;
    float reload_seconds;
    float range;
    float recoil_pitch_degrees;
    float recoil_yaw_degrees;
    float recoil_recovery;
    float recoil_limit_degrees;
    float spread_base_degrees;
    float spread_step_degrees;
    float spread_limit_degrees;
    float spread_recovery;
    Vec3 muzzle_offset;
    Vec3 grip_socket;
    Vec3 magwell_socket;
} FpsWeaponProfile;

typedef struct FpsWeaponSettings {
    FpsWeaponProfile weapons[FPS_WEAPON_COUNT];
    FpsRenderSettings presentation;
    FpsReloadTimeline magazine_reload;
    FpsReloadTimeline tube_reload;
} FpsWeaponSettings;

ENGINE_NODISCARD EngineResult fps_weapon_settings_load(Allocator *allocator, VfsContext *vfs, FpsWeaponSettings *out_settings);
ENGINE_NODISCARD EngineResult fps_weapon_settings_validate(const FpsWeaponSettings *settings);

#endif
