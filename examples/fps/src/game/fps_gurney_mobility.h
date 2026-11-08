#ifndef GAME_FPS_GURNEY_MOBILITY_H
#define GAME_FPS_GURNEY_MOBILITY_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_game_input_types.h"
#include "game/fps_gurney_geometry.h"
#include "math/vec3.h"

struct FpsGame;
struct FpsFeedbackWriter;

typedef struct FpsGurneyMobilityTuning {
    float grab_hold_seconds;
    float push_speed;
    float pull_speed;
    float fast_push_speed;
    float turn_degrees_per_second;
    float shove_speed;
    float rolling_deceleration;
    float wheel_sound_radius;
    float impact_sound_radius;
    float sound_seconds;
    float hide_eye_height;
    float grab_distance;
    float impact_distance;
    FpsGurneyGeometryTuning geometry;
} FpsGurneyMobilityTuning;

typedef struct FpsGurneyMobility {
    uint32_t mode;
    uint32_t target_index;
    uint32_t target_generation;
    uint32_t sound_kind;
    float hold_seconds;
    float sound_seconds;
    float sound_radius;
    float saved_eye_height;
    uint32_t saved_stance;
    Vec3 saved_player_position;
    Vec3 velocity;
    Vec3 sound_origin;
    bool interact_previous;
    bool fire_previous;
} FpsGurneyMobility;

ENGINE_NODISCARD EngineResult fps_gurney_mobility_init(
    FpsGurneyMobility *state);

ENGINE_NODISCARD EngineResult fps_gurney_mobility_step(
    FpsGurneyMobility *state,
    struct FpsGame *game,
    FpsGameInput *input,
    float delta_time,
    struct FpsFeedbackWriter *feedback);

bool fps_gurney_mobility_blocks_actions(
    const FpsGurneyMobility *state);

#endif
