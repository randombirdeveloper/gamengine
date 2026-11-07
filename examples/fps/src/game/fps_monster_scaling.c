#include "game/fps_monster_scaling.h"
#include <math.h>
#include "core/core_defs.h"

uint32_t fps_monster_scaling_scale_health(
    uint32_t base_hp,
    uint32_t progression_level)
{
    uint32_t lvl = progression_level > FPS_MONSTER_BUFF_MAX_LEVEL ? FPS_MONSTER_BUFF_MAX_LEVEL : progression_level;
    uint32_t bonus_pct = lvl * FPS_MONSTER_BUFF_HP_STEP_PERCENT;
    return (base_hp * (FPS_MONSTER_BUFF_BASE_PERCENT + bonus_pct)) / FPS_MONSTER_BUFF_BASE_PERCENT;
}

uint32_t fps_monster_scaling_scale_damage(
    uint32_t base_damage,
    uint32_t progression_level)
{
    uint32_t lvl = progression_level > FPS_MONSTER_BUFF_MAX_LEVEL ? FPS_MONSTER_BUFF_MAX_LEVEL : progression_level;
    uint32_t bonus_pct = lvl * FPS_MONSTER_BUFF_DMG_STEP_PERCENT;
    return (base_damage * (FPS_MONSTER_BUFF_BASE_PERCENT + bonus_pct)) / FPS_MONSTER_BUFF_BASE_PERCENT;
}

float fps_monster_scaling_scale_speed(
    float base_speed,
    uint32_t progression_level)
{
    uint32_t lvl = progression_level > FPS_MONSTER_BUFF_MAX_LEVEL ? FPS_MONSTER_BUFF_MAX_LEVEL : progression_level;
    float factor = FLOAT_ONE + ((float)(lvl * FPS_MONSTER_BUFF_SPEED_STEP_PERCENT) / FPS_MONSTER_BUFF_SPEED_DIVISOR);
    float scaled = base_speed * factor;
    return scaled > FPS_MONSTER_BUFF_MAX_SPEED_CAP ? FPS_MONSTER_BUFF_MAX_SPEED_CAP : scaled;
}
