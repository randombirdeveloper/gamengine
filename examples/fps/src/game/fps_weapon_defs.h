#ifndef GAME_FPS_WEAPON_DEFS_H
#define GAME_FPS_WEAPON_DEFS_H

#include "game/fps_defs.h"

#define FPS_PATH_AK47 "@assets://models/ak47.obj"
#define FPS_PATH_P90 "@assets://models/p90_smg.obj"
#define FPS_PATH_GLOCK "@assets://models/glock_pistol.obj"
#define FPS_PATH_KNIFE "@assets://models/combat_knife.obj"
#define FPS_PATH_SHOTGUN "@assets://models/spas12_shotgun.obj"
#define FPS_PATH_SNIPER "@assets://models/fps_sniper.obj"

#define FPS_RECOIL_RECOVERY_SPEED ((float)6.5f)
#define FPS_RESERVE_AMMO_DEFAULT ((uint32_t)120U)
#define FPS_SHOTGUN_RESERVE_DEFAULT ((uint32_t)32U)
#define FPS_INFINITE_KNIFE_AMMO ((uint32_t)1U)

#define FPS_LOADOUT_FIREARM_CAPACITY ((uint32_t)2U)
#define FPS_LOADOUT_SLOT_PRIMARY ((uint32_t)0U)
#define FPS_LOADOUT_SLOT_SECONDARY ((uint32_t)1U)
#define FPS_LOADOUT_SLOT_KNIFE ((uint32_t)2U)
#define FPS_LOADOUT_SLOT_NONE UINT32_MAX

#endif
