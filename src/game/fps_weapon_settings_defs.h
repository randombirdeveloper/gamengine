#ifndef GAME_FPS_WEAPON_SETTINGS_DEFS_H
#define GAME_FPS_WEAPON_SETTINGS_DEFS_H

#define FPS_WEAPON_SETTINGS_URI "@config://fps_weapons.cfg"
#define FPS_WEAPON_PROFILE_VALUE_LIMIT (10000.0)
#define FPS_WEAPON_MAX_PELLETS (32U)
#define FPS_WEAPON_SETTING_KEYS { \
    {"fps.ak47.stats", "fps.ak47.timing", "fps.ak47.recoil", "fps.ak47.spread", "fps.ak47.muzzle"}, \
    {"fps.p90.stats", "fps.p90.timing", "fps.p90.recoil", "fps.p90.spread", "fps.p90.muzzle"}, \
    {"fps.glock.stats", "fps.glock.timing", "fps.glock.recoil", "fps.glock.spread", "fps.glock.muzzle"}, \
    {"fps.knife.stats", "fps.knife.timing", "fps.knife.recoil", "fps.knife.spread", "fps.knife.muzzle"}, \
    {"fps.shotgun.stats", "fps.shotgun.timing", "fps.shotgun.recoil", "fps.shotgun.spread", "fps.shotgun.muzzle"} \
}

#endif
