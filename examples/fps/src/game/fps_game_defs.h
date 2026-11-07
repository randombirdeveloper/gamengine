#ifndef GAME_FPS_GAME_DEFS_H
#define GAME_FPS_GAME_DEFS_H

#include "game/fps_defs.h"

#define FPS_SCORE_KILL_NORMAL ((uint32_t)100U)
#define FPS_SCORE_KILL_BACKSTAB ((uint32_t)250U)
#define FPS_SCORE_KILL_TANK ((uint32_t)500U)
#define FPS_BACKSTAB_DOT_THRESHOLD ((float)0.35f)

#define FPS_SPAWN_OFFSET_X ((float)3.5f)
#define FPS_SPAWN_OFFSET_Z ((float)2.0f)
#define FPS_MONSTER_PATROL_RADIUS_DEFAULT ((float)6.0f)
#define FPS_MAX_RAY_DIST_DEFAULT ((float)1000.0f)
#define FPS_DEFAULT_SEED_FALLBACK ((uint64_t)1337ULL)

#endif
