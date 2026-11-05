#ifndef GAME_FPS_WEAPON_SETTINGS_DEFS_H
#define GAME_FPS_WEAPON_SETTINGS_DEFS_H

#define FPS_WEAPON_SETTINGS_URI "@config://fps_weapons.cfg"
#define FPS_WEAPON_PROFILE_VALUE_LIMIT (10000.0)
#define FPS_WEAPON_SETTING_FIELD_COUNT 7U
#define FPS_WEAPON_SOCKET_GRIP_FIELD 5U
#define FPS_WEAPON_SOCKET_MAGWELL_FIELD 6U
#define FPS_WEAPON_MAX_PELLETS (32U)
#define FPS_WEAPON_SETTING_KEYS { \
    {"fps.ak47.stats", "fps.ak47.timing", "fps.ak47.recoil", "fps.ak47.spread", "fps.ak47.muzzle", "fps.ak47.grip", "fps.ak47.magwell"}, \
    {"fps.p90.stats", "fps.p90.timing", "fps.p90.recoil", "fps.p90.spread", "fps.p90.muzzle", "fps.p90.grip", "fps.p90.magwell"}, \
    {"fps.glock.stats", "fps.glock.timing", "fps.glock.recoil", "fps.glock.spread", "fps.glock.muzzle", "fps.glock.grip", "fps.glock.magwell"}, \
    {"fps.knife.stats", "fps.knife.timing", "fps.knife.recoil", "fps.knife.spread", "fps.knife.muzzle", "fps.knife.grip", "fps.knife.magwell"}, \
    {"fps.shotgun.stats", "fps.shotgun.timing", "fps.shotgun.recoil", "fps.shotgun.spread", "fps.shotgun.muzzle", "fps.shotgun.grip", "fps.shotgun.magwell"}, \
    {"fps.sniper.stats", "fps.sniper.timing", "fps.sniper.recoil", "fps.sniper.spread", "fps.sniper.muzzle", "fps.sniper.grip", "fps.sniper.magwell"} \
}

#endif
