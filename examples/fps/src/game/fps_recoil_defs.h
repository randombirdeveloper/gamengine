#ifndef GAME_FPS_RECOIL_DEFS_H
#define GAME_FPS_RECOIL_DEFS_H

#include "game/fps_defs.h"

#define FPS_RECOIL_BURST_MAX ((uint32_t)32U)
#define FPS_RECOIL_BURST_RESET_TIMEOUT ((float)0.35f)

#define FPS_STANCE_MULT_STAND ((float)1.0f)
#define FPS_STANCE_MULT_CROUCH ((float)0.65f)
#define FPS_STANCE_MULT_PRONE ((float)0.40f)
#define FPS_STANCE_MULT_SNEAK ((float)0.80f)

#define FPS_MOVE_MULT_STILL ((float)1.0f)
#define FPS_MOVE_MULT_WALK ((float)1.5f)
#define FPS_MOVE_MULT_SPRINT ((float)2.2f)
#define FPS_MOVE_MULT_AIR ((float)2.5f)

#define FPS_RECOIL_CROSSHAIR_BASE_GAP ((int32_t)4)
#define FPS_RECOIL_CROSSHAIR_SCALE ((float)6.0f)
#define FPS_RECOIL_CROSSHAIR_MAX_GAP ((int32_t)28)

#define FPS_RECOIL_AK_STAGE_ONE ((uint32_t)5U)
#define FPS_RECOIL_AK_STAGE_TWO ((uint32_t)15U)
#define FPS_RECOIL_AK_BIAS_LOW ((float)0.3f)

#define FPS_RECOIL_P90_CYCLE ((uint32_t)4U)
#define FPS_RECOIL_P90_HALF_CYCLE ((uint32_t)2U)

#define FPS_RECOIL_GLOCK_FACTOR ((float)0.5f)
#define FPS_RECOIL_SHOTGUN_FACTOR ((float)0.2f)
#define FPS_RECOIL_YAW_LIMIT_FACTOR ((float)0.5f)

#define FPS_RECOIL_HASH_PRIME ((uint64_t)1099511628211ULL)
#define FPS_RECOIL_HASH_BASIS ((uint64_t)14695981039346656037ULL)
#define FPS_RECOIL_NORM_DIVISOR ((float)10000.0f)
#define FPS_RECOIL_MOD_STEPS ((uint64_t)10000ULL)

#endif
