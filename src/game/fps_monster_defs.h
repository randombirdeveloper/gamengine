#ifndef GAME_FPS_MONSTER_DEFS_H
#define GAME_FPS_MONSTER_DEFS_H

#include "game/fps_defs.h"

#define FPS_PATH_ZOMBIE "@assets://models/monster_zombie.obj"

#define FPS_MONSTER_ROLE_MISSION ((uint32_t)0U)
#define FPS_MONSTER_ROLE_TRAINING ((uint32_t)1U)
#define FPS_MONSTER_ROLE_COUNT ((uint32_t)2U)

#define FPS_ZOMBIE_HP ((uint32_t)120U)
#define FPS_ZOMBIE_SPEED ((float)3.2f)
#define FPS_ZOMBIE_DMG ((uint32_t)18U)
#define FPS_ZOMBIE_DETECT ((float)20.0f)
#define FPS_ZOMBIE_HEARING ((float)1.2f)

#define FPS_CRAWLER_HP ((uint32_t)75U)
#define FPS_CRAWLER_SPEED ((float)6.4f)
#define FPS_CRAWLER_DMG ((uint32_t)26U)
#define FPS_CRAWLER_DETECT ((float)26.0f)
#define FPS_CRAWLER_HEARING ((float)1.5f)

#define FPS_TANK_HP ((uint32_t)320U)
#define FPS_TANK_SPEED ((float)2.1f)
#define FPS_TANK_DMG ((uint32_t)40U)
#define FPS_TANK_DETECT ((float)16.0f)
#define FPS_TANK_HEARING ((float)0.9f)

#define FPS_GOLEM_HP ((uint32_t)420U)
#define FPS_GOLEM_SPEED ((float)2.3f)
#define FPS_GOLEM_DMG ((uint32_t)46U)
#define FPS_GOLEM_DETECT ((float)22.0f)
#define FPS_GOLEM_HEARING ((float)1.1f)

#define FPS_MUTANT_HP ((uint32_t)155U)
#define FPS_MUTANT_SPEED ((float)4.8f)
#define FPS_MUTANT_DMG ((uint32_t)28U)
#define FPS_MUTANT_DETECT ((float)25.0f)
#define FPS_MUTANT_HEARING ((float)1.4f)

#define FPS_BRUTE_HP ((uint32_t)250U)
#define FPS_BRUTE_SPEED ((float)2.9f)
#define FPS_BRUTE_DMG ((uint32_t)34U)
#define FPS_BRUTE_DETECT ((float)21.0f)
#define FPS_BRUTE_HEARING ((float)1.2f)

#define FPS_ATTACK_DIST_DEFAULT ((float)2.2f)
#define FPS_ATTACK_COOLDOWN_DEFAULT ((float)1.35f)
#define FPS_ALERT_DURATION ((float)2.5f)
#define FPS_GROWL_INTERVAL ((float)5.0f)
#define FPS_MONSTER_PATROL_TURN_DEG ((float)180.0f)

#endif
