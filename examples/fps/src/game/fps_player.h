#ifndef GAME_FPS_PLAYER_H
#define GAME_FPS_PLAYER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "math/vec3.h"

typedef struct FpsPlayer {
    Vec3 position;
    float yaw_degrees;
    float pitch_degrees;
    uint32_t stance;
    float current_eye_height;
    float target_eye_height;
    uint32_t camera_mode;
    uint32_t health;
    uint32_t max_health;
    uint32_t armor;
    uint32_t max_armor;
    uint32_t cash;
    float noise_radius;
    float step_timer;
    float velocity_y;
    float movement_speed_multiplier;
    bool is_sprinting;
    bool is_moving;
    bool is_grounded;
} FpsPlayer;

ENGINE_NODISCARD EngineResult fps_player_init(
    FpsPlayer *player,
    Vec3 spawn_position);

ENGINE_NODISCARD EngineResult fps_player_set_stance(
    FpsPlayer *player,
    uint32_t new_stance,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_player_toggle_camera_mode(
    FpsPlayer *player);

ENGINE_NODISCARD EngineResult fps_player_update_movement(
    FpsPlayer *player,
    float move_forward,
    float move_strafe,
    bool sprint_requested,
    bool jump_requested,
    float delta_time,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_player_update_look(
    FpsPlayer *player,
    float delta_yaw,
    float delta_pitch);

ENGINE_NODISCARD EngineResult fps_player_get_eye_position(
    const FpsPlayer *player,
    Vec3 *out_position);

ENGINE_NODISCARD EngineResult fps_player_get_camera_position(
    const FpsPlayer *player,
    Vec3 *out_position);

ENGINE_NODISCARD EngineResult fps_player_apply_damage(
    FpsPlayer *player,
    uint32_t raw_damage,
    uint32_t armor_defense,
    uint32_t *out_damage_taken);

#endif
