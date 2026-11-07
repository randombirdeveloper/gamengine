#ifndef GAME_FPS_MONSTER_DEFS_H
#define GAME_FPS_MONSTER_DEFS_H

#include "game/fps_defs.h"

#define FPS_PATH_ZOMBIE "@assets://models/monster_zombie.obj"

#define FPS_MONSTER_ROLE_MISSION ((uint32_t)0U)
#define FPS_MONSTER_ROLE_TRAINING ((uint32_t)1U)
#define FPS_MONSTER_ROLE_COUNT ((uint32_t)2U)

#define FPS_ZOMBIE_HP ((uint32_t)160U)
#define FPS_ZOMBIE_SPEED ((float)4.2f)
#define FPS_ZOMBIE_DMG ((uint32_t)28U)
#define FPS_ZOMBIE_DETECT ((float)24.0f)
#define FPS_ZOMBIE_HEARING ((float)1.35f)

#define FPS_CRAWLER_HP ((uint32_t)100U)
#define FPS_CRAWLER_SPEED ((float)7.8f)
#define FPS_CRAWLER_DMG ((uint32_t)36U)
#define FPS_CRAWLER_DETECT ((float)28.0f)
#define FPS_CRAWLER_HEARING ((float)1.65f)

#define FPS_TANK_HP ((uint32_t)450U)
#define FPS_TANK_SPEED ((float)2.8f)
#define FPS_TANK_DMG ((uint32_t)55U)
#define FPS_TANK_DETECT ((float)20.0f)
#define FPS_TANK_HEARING ((float)1.1f)

#define FPS_GOLEM_HP ((uint32_t)580U)
#define FPS_GOLEM_SPEED ((float)3.0f)
#define FPS_GOLEM_DMG ((uint32_t)65U)
#define FPS_GOLEM_DETECT ((float)25.0f)
#define FPS_GOLEM_HEARING ((float)1.25f)

#define FPS_MUTANT_HP ((uint32_t)210U)
#define FPS_MUTANT_SPEED ((float)5.8f)
#define FPS_MUTANT_DMG ((uint32_t)40U)
#define FPS_MUTANT_DETECT ((float)27.0f)
#define FPS_MUTANT_HEARING ((float)1.5f)

#define FPS_BRUTE_HP ((uint32_t)340U)
#define FPS_BRUTE_SPEED ((float)3.6f)
#define FPS_BRUTE_DMG ((uint32_t)48U)
#define FPS_BRUTE_DETECT ((float)24.0f)
#define FPS_BRUTE_HEARING ((float)1.3f)

#define FPS_ATTACK_DIST_DEFAULT ((float)2.2f)
#define FPS_ATTACK_LEEWAY ((float)1.45f)
#define FPS_ATTACK_LUNGE_SPEED_FACTOR ((float)0.65f)
#define FPS_ATTACK_COOLDOWN_DEFAULT ((float)1.05f)
#define FPS_ALERT_DURATION ((float)2.5f)
#define FPS_GROWL_INTERVAL ((float)5.0f)
#define FPS_MONSTER_PATROL_TURN_DEG ((float)180.0f)
#define FPS_MONSTER_SMOKE_DETECT_MULT ((float)0.1f)
#define FPS_MONSTER_HIT_FLINCH_DURATION ((float)0.32f)
#define FPS_MONSTER_HIT_FLINCH_PITCH ((float)-8.5f)
#define FPS_MONSTER_HIT_FLINCH_YAW ((float)11.0f)
#define FPS_MONSTER_HIT_VIGNETTE_ALPHA ((float)0.72f)
#define FPS_MONSTER_HIT_CAMERA_KICK_PITCH ((float)4.5f)
#define FPS_WAVE_ESCORT_OFFSET ((float)2.2f)

#endif
