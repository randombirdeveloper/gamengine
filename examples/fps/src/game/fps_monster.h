#ifndef GAME_FPS_MONSTER_H
#define GAME_FPS_MONSTER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ai_perception.h"
#include "game/fps_defs.h"
#include "game/fps_monster_animation.h"
#include "game/fps_monster_navigation.h"
#include "game/fps_monster_visuals.h"
#include "math/vec3.h"

struct FpsHospital;

typedef struct FpsMonsterBlindness {
    float remaining_seconds;
    float total_seconds;
    uint32_t generation;
    bool is_blind;
} FpsMonsterBlindness;

typedef struct FpsMonster {
    uint32_t generation;
    uint32_t persistent_id;
    uint32_t monster_kind;
    uint32_t role;
    Vec3 position;
    float yaw_degrees;
    uint32_t health;
    uint32_t max_health;
    uint32_t damage;
    float move_speed;
    float detection_radius;
    float hearing_sensitivity;
    float attack_range;
    float attack_cooldown;
    float attack_timer;
    uint32_t ai_state;
    Vec3 patrol_origin;
    float patrol_radius;
    float state_timer;
    bool is_active;
    uint64_t last_hit_shot_id;
    uint32_t last_hit_attack_id;
    FpsMonsterBlindness blindness;
    FpsMonsterAnimController anim_ctrl;
    FpsMonsterNavPath nav_path;
    FpsAiPerceptionAgent perception;
} FpsMonster;

ENGINE_NODISCARD EngineResult fps_monster_init(
    FpsMonster *monster,
    uint32_t kind,
    Vec3 spawn_position,
    float patrol_radius);

ENGINE_NODISCARD EngineResult fps_monster_update_ai(
    FpsMonster *monster,
    Vec3 player_position,
    float player_noise_radius,
    float delta_time,
    uint32_t *out_audio_event,
    uint32_t *out_attack_damage);

ENGINE_NODISCARD EngineResult fps_monster_update_ai_visible(
    FpsMonster *monster, Vec3 player_position, float player_noise_radius, float delta_time,
    bool has_line_of_sight, uint32_t *out_audio_event, uint32_t *out_attack_damage);

ENGINE_NODISCARD EngineResult fps_monster_apply_damage(
    FpsMonster *monster,
    uint32_t damage,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_monster_apply_blindness(
    FpsMonster *monster,
    float duration_seconds);

ENGINE_NODISCARD EngineResult fps_monster_get_mesh_path(
    const FpsMonster *monster,
    const char **out_mesh_path);

#endif
